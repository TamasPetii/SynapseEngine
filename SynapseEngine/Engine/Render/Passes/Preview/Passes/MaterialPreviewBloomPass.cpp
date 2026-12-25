// Copyright (C) 2026 Tamás Péter
// This file is part of SynapseEngine.
//
// SynapseEngine is free software: you can redistribute it and/or modify
// it under the terms of the GNU Affero General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// SynapseEngine is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
// GNU Affero General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License
// along with SynapseEngine. If not, see <https://www.gnu.org/licenses/>.

#include "MaterialPreviewBloomPass.h"
#include "Engine/ServiceLocator.h"
#include "Engine/Shader/ShaderManager.h"
#include "Engine/Manager/PreviewManager.h"
#include "Engine/Image/ImageManager.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Vk/Image/ImageUtils.h"
#include "Engine/Render/ComputeGroupSize.h"
#include "Engine/Vk/Rendering/PushConstant.h"
#include "Engine/Image/SamplerNames.h"
#include "Engine/Vk/Image/ImageViewNames.h"
#include <algorithm>

#include "Engine/Shaders/Includes/PushConstants/BloomPrefilterPC.glsl"
#include "Engine/Shaders/Includes/PushConstants/BloomDownSamplePC.glsl"
#include "Engine/Shaders/Includes/PushConstants/BloomUpSamplePC.glsl"
#include "Engine/Shaders/Includes/PushConstants/BloomCompositePC.glsl"
#include "Engine/Shaders/Includes/PushConstants/ToneMappingPC.glsl"

namespace Syn {

    bool MaterialPreviewBloomPass::ShouldExecute(const RenderContext& context) const {
        const auto* settings = context.scene->GetSettings();
        return (settings->postProcess.enableBloom || settings->postProcess.enableToneMapping)
            && !settings->debug.enableDebugVisibility;
    }

    void MaterialPreviewBloomPass::Initialize() {
        auto sm = ServiceLocator::Get<ShaderManager>();
        _prefilterProgramId = sm->LoadProgramAsync("PrevBloomPrefilter", { ShaderNames::BloomPrefilter });
        _downsampleProgramId = sm->LoadProgramAsync("PrevBloomDown", { ShaderNames::BloomDownsample });
        _upsampleProgramId = sm->LoadProgramAsync("PrevBloomUp", { ShaderNames::BloomUpsample });
        _compositeProgramId = sm->LoadProgramAsync("PrevBloomComp", { ShaderNames::BloomComposite });
        _toneMappingProgramId = sm->LoadProgramAsync("PrevToneMapping", { ShaderNames::ToneMapping });
    }

    void MaterialPreviewBloomPass::Execute(const RenderContext& context) {

        auto sm = ServiceLocator::Get<ShaderManager>();

        if (!_prefilterProgram && _prefilterProgramId != UINT32_MAX) {
            _prefilterProgram = sm->GetResource(_prefilterProgramId).get();
        }

        if (!_downsampleProgram && _downsampleProgramId != UINT32_MAX) {
            _downsampleProgram = sm->GetResource(_downsampleProgramId).get();
        }

        if (!_upsampleProgram && _upsampleProgramId != UINT32_MAX) {
            _upsampleProgram = sm->GetResource(_upsampleProgramId).get();
        }

        if (!_compositeProgram && _compositeProgramId != UINT32_MAX) {
            _compositeProgram = sm->GetResource(_compositeProgramId).get();
        }

        if (!_toneMappingProgram && _toneMappingProgramId != UINT32_MAX) {
            _toneMappingProgram = sm->GetResource(_toneMappingProgramId).get();
        }

        if (!_prefilterProgram || !_downsampleProgram || !_upsampleProgram || !_compositeProgram || !_toneMappingProgram)
            return;

        auto pm = ServiceLocator::Get<PreviewManager>();

        std::vector<uint32_t> dirtyMaterials = pm->GetDirtyResources(PreviewResourceType::Material);
        if (dirtyMaterials.empty()) return;

        auto atlas = pm->GetAtlasImage();
        auto scratchColor = pm->GetScratchColorImage();
        auto scratchBloom = pm->GetScratchBloomImage();

        for (uint32_t matId : dirtyMaterials) {

            VkViewport vp; VkRect2D scissor;
            pm->GetViewportAndScissor(PreviewResourceType::Material, matId, vp, scissor);

            // Copy Atlas Region to Scratch Color Texture
            Vk::ImageBarrierInfo atlasToSrc{};
            atlasToSrc.image = atlas->Handle();
            atlasToSrc.srcStage = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
            atlasToSrc.srcAccess = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
            atlasToSrc.dstStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
            atlasToSrc.dstAccess = VK_ACCESS_2_TRANSFER_READ_BIT;
            atlasToSrc.oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
            atlasToSrc.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
            atlasToSrc.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            atlasToSrc.baseMipLevel = 0;
            atlasToSrc.levelCount = 1;
            atlasToSrc.baseArrayLayer = 0;
            atlasToSrc.layerCount = 1;
            Vk::ImageUtils::InsertBarrier(context.cmd, atlasToSrc);

            Vk::ImageBarrierInfo scratchToDst{};
            scratchToDst.image = scratchColor->Handle();
            scratchToDst.srcStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
            scratchToDst.srcAccess = VK_ACCESS_2_SHADER_READ_BIT | VK_ACCESS_2_SHADER_WRITE_BIT;
            scratchToDst.dstStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
            scratchToDst.dstAccess = VK_ACCESS_2_TRANSFER_WRITE_BIT;
            scratchToDst.oldLayout = VK_IMAGE_LAYOUT_GENERAL;
            scratchToDst.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
            scratchToDst.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            scratchToDst.baseMipLevel = 0;
            scratchToDst.levelCount = 1;
            scratchToDst.baseArrayLayer = 0;
            scratchToDst.layerCount = 1;
            Vk::ImageUtils::InsertBarrier(context.cmd, scratchToDst);

            VkImageCopy copyRegion{};
            copyRegion.srcSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
            copyRegion.srcOffset = { scissor.offset.x, scissor.offset.y, 0 };
            copyRegion.dstSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
            copyRegion.dstOffset = { 0, 0, 0 };
            copyRegion.extent = { (uint32_t)scissor.extent.width, (uint32_t)scissor.extent.height, 1 };
            vkCmdCopyImage(context.cmd, atlas->Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, scratchColor->Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &copyRegion);

            const bool enableBloom = context.scene->GetSettings()->postProcess.enableBloom;
            const bool enableToneMapping = context.scene->GetSettings()->postProcess.enableToneMapping;

            if (enableBloom) {
                // Bloom Prefilter
                Vk::ImageBarrierInfo scratchToRead{};
                scratchToRead.image = scratchColor->Handle();
                scratchToRead.srcStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
                scratchToRead.srcAccess = VK_ACCESS_2_TRANSFER_WRITE_BIT;
                scratchToRead.dstStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
                scratchToRead.dstAccess = VK_ACCESS_2_SHADER_READ_BIT;
                scratchToRead.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
                scratchToRead.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
                scratchToRead.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
                scratchToRead.baseMipLevel = 0;
                scratchToRead.levelCount = 1;
                scratchToRead.baseArrayLayer = 0;
                scratchToRead.layerCount = 1;
                Vk::ImageUtils::InsertBarrier(context.cmd, scratchToRead);

                Vk::ImageBarrierInfo bloomSync{};
                bloomSync.image = scratchBloom->Handle();
                bloomSync.srcStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
                bloomSync.srcAccess = VK_ACCESS_2_SHADER_READ_BIT | VK_ACCESS_2_SHADER_WRITE_BIT;
                bloomSync.dstStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
                bloomSync.dstAccess = VK_ACCESS_2_SHADER_WRITE_BIT;
                bloomSync.oldLayout = VK_IMAGE_LAYOUT_GENERAL;
                bloomSync.newLayout = VK_IMAGE_LAYOUT_GENERAL;
                bloomSync.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
                bloomSync.baseMipLevel = 0;
                bloomSync.levelCount = 1;
                bloomSync.baseArrayLayer = 0;
                bloomSync.layerCount = 1;
                Vk::ImageUtils::InsertBarrier(context.cmd, bloomSync);

                DispatchPrefilter(context, scratchColor, scratchBloom);

                // Bloom down and up sample simulation
                DispatchDownsample(context, scratchBloom);
                DispatchUpsample(context, scratchBloom);

                // Bloom scratch composite pass (linear HDR)
                Vk::ImageBarrierInfo scratchToGen{};
                scratchToGen.image = scratchColor->Handle();
                scratchToGen.srcStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
                scratchToGen.srcAccess = VK_ACCESS_2_SHADER_READ_BIT;
                scratchToGen.dstStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
                scratchToGen.dstAccess = VK_ACCESS_2_SHADER_READ_BIT | VK_ACCESS_2_SHADER_WRITE_BIT;
                scratchToGen.oldLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
                scratchToGen.newLayout = VK_IMAGE_LAYOUT_GENERAL;
                scratchToGen.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
                scratchToGen.baseMipLevel = 0;
                scratchToGen.levelCount = 1;
                scratchToGen.baseArrayLayer = 0;
                scratchToGen.layerCount = 1;
                Vk::ImageUtils::InsertBarrier(context.cmd, scratchToGen);

                DispatchComposite(context, scratchColor, scratchBloom);

                if (enableToneMapping) {
                    Vk::ImageBarrierInfo bloomToTone{};
                    bloomToTone.image = scratchColor->Handle();
                    bloomToTone.srcStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
                    bloomToTone.srcAccess = VK_ACCESS_2_SHADER_WRITE_BIT;
                    bloomToTone.dstStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
                    bloomToTone.dstAccess = VK_ACCESS_2_SHADER_READ_BIT | VK_ACCESS_2_SHADER_WRITE_BIT;
                    bloomToTone.oldLayout = VK_IMAGE_LAYOUT_GENERAL;
                    bloomToTone.newLayout = VK_IMAGE_LAYOUT_GENERAL;
                    bloomToTone.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
                    bloomToTone.baseMipLevel = 0;
                    bloomToTone.levelCount = 1;
                    bloomToTone.baseArrayLayer = 0;
                    bloomToTone.layerCount = 1;
                    Vk::ImageUtils::InsertBarrier(context.cmd, bloomToTone);
                }
            } else {
                Vk::ImageBarrierInfo scratchToGen{};
                scratchToGen.image = scratchColor->Handle();
                scratchToGen.srcStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
                scratchToGen.srcAccess = VK_ACCESS_2_TRANSFER_WRITE_BIT;
                scratchToGen.dstStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
                scratchToGen.dstAccess = VK_ACCESS_2_SHADER_READ_BIT | VK_ACCESS_2_SHADER_WRITE_BIT;
                scratchToGen.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
                scratchToGen.newLayout = VK_IMAGE_LAYOUT_GENERAL;
                scratchToGen.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
                scratchToGen.baseMipLevel = 0;
                scratchToGen.levelCount = 1;
                scratchToGen.baseArrayLayer = 0;
                scratchToGen.layerCount = 1;
                Vk::ImageUtils::InsertBarrier(context.cmd, scratchToGen);
            }

            if (enableToneMapping) {
                DispatchToneMapping(context, scratchColor);
            }

            // Copy Scratch to Atlas Region
            Vk::ImageBarrierInfo scratchToSrc{};
            scratchToSrc.image = scratchColor->Handle();
            scratchToSrc.srcStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
            scratchToSrc.srcAccess = VK_ACCESS_2_SHADER_WRITE_BIT;
            scratchToSrc.dstStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
            scratchToSrc.dstAccess = VK_ACCESS_2_TRANSFER_READ_BIT;
            scratchToSrc.oldLayout = VK_IMAGE_LAYOUT_GENERAL;
            scratchToSrc.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
            scratchToSrc.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            scratchToSrc.baseMipLevel = 0;
            scratchToSrc.levelCount = 1;
            scratchToSrc.baseArrayLayer = 0;
            scratchToSrc.layerCount = 1;
            Vk::ImageUtils::InsertBarrier(context.cmd, scratchToSrc);

            Vk::ImageBarrierInfo atlasToDst{};
            atlasToDst.image = atlas->Handle();
            atlasToDst.srcStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
            atlasToDst.srcAccess = VK_ACCESS_2_TRANSFER_READ_BIT;
            atlasToDst.dstStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
            atlasToDst.dstAccess = VK_ACCESS_2_TRANSFER_WRITE_BIT;
            atlasToDst.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
            atlasToDst.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
            atlasToDst.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            atlasToDst.baseMipLevel = 0;
            atlasToDst.levelCount = 1;
            atlasToDst.baseArrayLayer = 0;
            atlasToDst.layerCount = 1;
            Vk::ImageUtils::InsertBarrier(context.cmd, atlasToDst);

            VkImageCopy copyBackRegion{};
            copyBackRegion.srcSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
            copyBackRegion.srcOffset = { 0, 0, 0 };
            copyBackRegion.dstSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
            copyBackRegion.dstOffset = { scissor.offset.x, scissor.offset.y, 0 };
            copyBackRegion.extent = { (uint32_t)scissor.extent.width, (uint32_t)scissor.extent.height, 1 };
            vkCmdCopyImage(context.cmd, scratchColor->Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, atlas->Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &copyBackRegion);

            // Post transition to prepare for rendering or iteration
            Vk::ImageBarrierInfo atlasToColor{};
            atlasToColor.image = atlas->Handle();
            atlasToColor.srcStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
            atlasToColor.srcAccess = VK_ACCESS_2_TRANSFER_WRITE_BIT;
            atlasToColor.dstStage = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
            atlasToColor.dstAccess = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
            atlasToColor.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
            atlasToColor.newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
            atlasToColor.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            atlasToColor.baseMipLevel = 0;
            atlasToColor.levelCount = 1;
            atlasToColor.baseArrayLayer = 0;
            atlasToColor.layerCount = 1;
            Vk::ImageUtils::InsertBarrier(context.cmd, atlasToColor);

            // Scratch Color vissza Generalra a következő iterációnak
            Vk::ImageBarrierInfo scratchBackToGen{};
            scratchBackToGen.image = scratchColor->Handle();
            scratchBackToGen.srcStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
            scratchBackToGen.srcAccess = VK_ACCESS_2_TRANSFER_READ_BIT;
            scratchBackToGen.dstStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
            scratchBackToGen.dstAccess = VK_ACCESS_2_SHADER_READ_BIT | VK_ACCESS_2_SHADER_WRITE_BIT;
            scratchBackToGen.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
            scratchBackToGen.newLayout = VK_IMAGE_LAYOUT_GENERAL;
            scratchBackToGen.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            scratchBackToGen.baseMipLevel = 0;
            scratchBackToGen.levelCount = 1;
            scratchBackToGen.baseArrayLayer = 0;
            scratchBackToGen.layerCount = 1;
            Vk::ImageUtils::InsertBarrier(context.cmd, scratchBackToGen);

            pm->MarkCompleted(PreviewResourceType::Material, matId);
        }
    }

    void MaterialPreviewBloomPass::DispatchPrefilter(const RenderContext& context, Vk::Image* colorImage, Vk::Image* bloomImage) {
        _prefilterProgram->Bind(context.cmd);

        auto sampler = ServiceLocator::Get<ImageManager>()->GetSampler(SamplerNames::LinearClampEdge);

        Vk::PushDescriptorWriter writer;
        writer.AddCombinedImageSampler(0, colorImage->GetView(Vk::ImageViewNames::Default), sampler->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        writer.AddStorageImage(1, bloomImage->GetView(std::string(Vk::ImageViewNames::Default) + std::string(Vk::ImageViewNames::Mip) + "0"), VK_IMAGE_LAYOUT_GENERAL);
        writer.Push(context.cmd, _prefilterProgram->GetLayout(), 2, VK_PIPELINE_BIND_POINT_COMPUTE);

        Vk::PushConstant<BloomPrefilterPC> pc;
        pc->knee = context.scene->GetSettings()->postProcess.bloomKnee;
        pc->threshold = context.scene->GetSettings()->postProcess.bloomThreshold;
        pc->texelSize = 1.0f / glm::vec2(colorImage->GetExtent().width, colorImage->GetExtent().height);
        pc.Push(context.cmd, _prefilterProgram->GetLayout());

        uint32_t gx = ComputeGroupSize::CalculateDispatchCount(colorImage->GetExtent().width, ComputeGroupSize::Image8D);
        uint32_t gy = ComputeGroupSize::CalculateDispatchCount(colorImage->GetExtent().height, ComputeGroupSize::Image8D);
        vkCmdDispatch(context.cmd, gx, gy, 1);
    }

    void MaterialPreviewBloomPass::DispatchDownsample(const RenderContext& context, Vk::Image* bloomImage) {
        uint32_t mipLevels = bloomImage->GetConfig().mipLevels;
        if (mipLevels <= 1u) return;

        uint32_t maxMip = std::min(
            mipLevels - 1u,
            static_cast<uint32_t>(std::max(1, context.scene->GetSettings()->postProcess.bloomMaxMipLevels))
        );

        _downsampleProgram->Bind(context.cmd);

        auto sampler = ServiceLocator::Get<ImageManager>()->GetSampler(SamplerNames::LinearClampEdge);
        Vk::PushDescriptorWriter pushWriter;
        uint32_t baseWidth = bloomImage->GetExtent().width;
        uint32_t baseHeight = bloomImage->GetExtent().height;

        for (uint32_t i = 1; i <= maxMip; ++i) {
            uint32_t inW = std::max(1u, baseWidth >> (i - 1u));
            uint32_t inH = std::max(1u, baseHeight >> (i - 1u));
            uint32_t outW = std::max(1u, baseWidth >> i);
            uint32_t outH = std::max(1u, baseHeight >> i);

            std::string parentMip = std::string(Vk::ImageViewNames::Default) + std::string(Vk::ImageViewNames::Mip) + std::to_string(i - 1);
            std::string currentMip = std::string(Vk::ImageViewNames::Default) + std::string(Vk::ImageViewNames::Mip) + std::to_string(i);

            Vk::ImageBarrierInfo barrier{};
            barrier.image = bloomImage->Handle();
            barrier.srcStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
            barrier.srcAccess = VK_ACCESS_2_SHADER_READ_BIT | VK_ACCESS_2_SHADER_WRITE_BIT;
            barrier.dstStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
            barrier.dstAccess = VK_ACCESS_2_SHADER_WRITE_BIT;
            barrier.oldLayout = VK_IMAGE_LAYOUT_GENERAL;
            barrier.newLayout = VK_IMAGE_LAYOUT_GENERAL;
            barrier.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            barrier.baseMipLevel = i;
            barrier.levelCount = 1;
            barrier.baseArrayLayer = 0;
            barrier.layerCount = 1;
            Vk::ImageUtils::InsertBarrier(context.cmd, barrier);

            pushWriter.AddCombinedImageSampler(0, bloomImage->GetView(parentMip), sampler->Handle(), VK_IMAGE_LAYOUT_GENERAL);
            pushWriter.AddStorageImage(1, bloomImage->GetView(currentMip), VK_IMAGE_LAYOUT_GENERAL);
            pushWriter.Push(context.cmd, _downsampleProgram->GetLayout(), 2, VK_PIPELINE_BIND_POINT_COMPUTE);

            Vk::PushConstant<BloomDownSamplePC> pc{};
            pc->texelSize = 1.0f / glm::vec2(static_cast<float>(inW), static_cast<float>(inH));
            pc->isFirstMip = (i == 1u) ? 1u : 0u;
            pc.Push(context.cmd, _downsampleProgram->GetLayout());

            uint32_t groupCountX = ComputeGroupSize::CalculateDispatchCount(outW, ComputeGroupSize::Image8D);
            uint32_t groupCountY = ComputeGroupSize::CalculateDispatchCount(outH, ComputeGroupSize::Image8D);
            vkCmdDispatch(context.cmd, groupCountX, groupCountY, 1);

            Vk::ImageBarrierInfo readBarrier{};
            readBarrier.image = bloomImage->Handle();
            readBarrier.srcStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
            readBarrier.srcAccess = VK_ACCESS_2_SHADER_WRITE_BIT;
            readBarrier.dstStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
            readBarrier.dstAccess = VK_ACCESS_2_SHADER_READ_BIT;
            readBarrier.oldLayout = VK_IMAGE_LAYOUT_GENERAL;
            readBarrier.newLayout = VK_IMAGE_LAYOUT_GENERAL;
            readBarrier.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            readBarrier.baseMipLevel = i;
            readBarrier.levelCount = 1;
            readBarrier.baseArrayLayer = 0;
            readBarrier.layerCount = 1;
            Vk::ImageUtils::InsertBarrier(context.cmd, readBarrier);
        }
    }

    void MaterialPreviewBloomPass::DispatchUpsample(const RenderContext& context, Vk::Image* bloomImage) {
        uint32_t mipLevels = bloomImage->GetConfig().mipLevels;
        if (mipLevels <= 1u) return;

        const auto& post = context.scene->GetSettings()->postProcess;
        uint32_t maxMip = std::min(
            mipLevels - 1u,
            static_cast<uint32_t>(std::max(1, post.bloomMaxMipLevels))
        );

        _upsampleProgram->Bind(context.cmd);

        auto sampler = ServiceLocator::Get<ImageManager>()->GetSampler(SamplerNames::LinearClampEdge);
        Vk::PushDescriptorWriter pushWriter;
        uint32_t baseWidth = bloomImage->GetExtent().width;
        uint32_t baseHeight = bloomImage->GetExtent().height;

        for (uint32_t i = maxMip; i > 0u; --i) {
            uint32_t srcW = std::max(1u, baseWidth >> i);
            uint32_t srcH = std::max(1u, baseHeight >> i);
            uint32_t dstW = std::max(1u, baseWidth >> (i - 1u));
            uint32_t dstH = std::max(1u, baseHeight >> (i - 1u));

            std::string sourceMip = std::string(Vk::ImageViewNames::Default) + std::string(Vk::ImageViewNames::Mip) + std::to_string(i);
            std::string targetMip = std::string(Vk::ImageViewNames::Default) + std::string(Vk::ImageViewNames::Mip) + std::to_string(i - 1);

            pushWriter.AddCombinedImageSampler(0, bloomImage->GetView(sourceMip), sampler->Handle(), VK_IMAGE_LAYOUT_GENERAL);
            pushWriter.AddStorageImage(1, bloomImage->GetView(targetMip), VK_IMAGE_LAYOUT_GENERAL);
            pushWriter.Push(context.cmd, _upsampleProgram->GetLayout(), 2, VK_PIPELINE_BIND_POINT_COMPUTE);

            Vk::PushConstant<BloomUpSamplePC> pc{};
            pc->texelSize = 1.0f / glm::vec2(static_cast<float>(srcW), static_cast<float>(srcH));
            pc->filterRadius = post.bloomFilterRadius;
            pc->scatter = post.bloomScatter;
            pc.Push(context.cmd, _upsampleProgram->GetLayout());

            uint32_t groupCountX = ComputeGroupSize::CalculateDispatchCount(dstW, ComputeGroupSize::Image8D);
            uint32_t groupCountY = ComputeGroupSize::CalculateDispatchCount(dstH, ComputeGroupSize::Image8D);
            vkCmdDispatch(context.cmd, groupCountX, groupCountY, 1);

            Vk::ImageBarrierInfo barrier{};
            barrier.image = bloomImage->Handle();
            barrier.srcStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
            barrier.srcAccess = VK_ACCESS_2_SHADER_WRITE_BIT;
            barrier.dstStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
            barrier.dstAccess = VK_ACCESS_2_SHADER_READ_BIT;
            barrier.oldLayout = VK_IMAGE_LAYOUT_GENERAL;
            barrier.newLayout = VK_IMAGE_LAYOUT_GENERAL;
            barrier.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            barrier.baseMipLevel = i - 1;
            barrier.levelCount = 1;
            barrier.baseArrayLayer = 0;
            barrier.layerCount = 1;
            Vk::ImageUtils::InsertBarrier(context.cmd, barrier);
        }
    }

    void MaterialPreviewBloomPass::DispatchComposite(const RenderContext& context, Vk::Image* colorImage, Vk::Image* bloomImage) {
        _compositeProgram->Bind(context.cmd);

        auto sampler = ServiceLocator::Get<ImageManager>()->GetSampler(SamplerNames::LinearClampEdge);
        Vk::PushDescriptorWriter writer;
        writer.AddCombinedImageSampler(0, bloomImage->GetView(std::string(Vk::ImageViewNames::Default) + std::string(Vk::ImageViewNames::Mip) + "0"), sampler->Handle(), VK_IMAGE_LAYOUT_GENERAL);
        writer.AddStorageImage(1, colorImage->GetView(Vk::ImageViewNames::Default), VK_IMAGE_LAYOUT_GENERAL);
        writer.Push(context.cmd, _compositeProgram->GetLayout(), 2, VK_PIPELINE_BIND_POINT_COMPUTE);

        Vk::PushConstant<BloomCompositePC> pc{};
        pc->bloomStrength = context.scene->GetSettings()->postProcess.bloomStrength;
        pc.Push(context.cmd, _compositeProgram->GetLayout());

        uint32_t gx = ComputeGroupSize::CalculateDispatchCount(colorImage->GetExtent().width, ComputeGroupSize::Image8D);
        uint32_t gy = ComputeGroupSize::CalculateDispatchCount(colorImage->GetExtent().height, ComputeGroupSize::Image8D);
        vkCmdDispatch(context.cmd, gx, gy, 1);
    }

    void MaterialPreviewBloomPass::DispatchToneMapping(const RenderContext& context, Vk::Image* colorImage) {
        _toneMappingProgram->Bind(context.cmd);

        Vk::PushDescriptorWriter writer;
        writer.AddStorageImage(0, colorImage->GetView(Vk::ImageViewNames::Default), VK_IMAGE_LAYOUT_GENERAL);
        writer.Push(context.cmd, _toneMappingProgram->GetLayout(), 2, VK_PIPELINE_BIND_POINT_COMPUTE);

        const auto& post = context.scene->GetSettings()->postProcess;
        Vk::PushConstant<ToneMappingPC> pc{};
        pc->algorithm = static_cast<uint32_t>(post.toneMappingAlgorithm);
        pc->exposure = post.exposure;
        pc->gamma = post.gamma;
        pc.Push(context.cmd, _toneMappingProgram->GetLayout());

        uint32_t gx = ComputeGroupSize::CalculateDispatchCount(colorImage->GetExtent().width, ComputeGroupSize::Image8D);
        uint32_t gy = ComputeGroupSize::CalculateDispatchCount(colorImage->GetExtent().height, ComputeGroupSize::Image8D);
        vkCmdDispatch(context.cmd, gx, gy, 1);
    }
}