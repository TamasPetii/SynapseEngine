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

#include "VisibilityOpaqueForwardPass.h"
#include "Engine/ServiceLocator.h"
#include "Engine/Shader/ShaderManager.h"
#include "Engine/Manager/DescriptorManager.h"
#include "Engine/Image/ImageManager.h"
#include "Engine/Image/SamplerNames.h"
#include "Engine/Render/RenderNames.h"
#include "Engine/Render/ComputeGroupSize.h"
#include "Engine/Vk/Image/ImageViewNames.h"
#include "Engine/Vk/Descriptor/PushDescriptorWriter.h"
#include "Engine/Vk/Descriptor/DescriptorUtils.h"
#include "Engine/Vk/Rendering/PushConstant.h"

namespace Syn {

    #include "Engine/Shaders/Includes/PushConstants/VisibilityOpaqueForwardPC.glsl"

    bool VisibilityOpaqueForwardPass::ShouldExecute(const RenderContext& context) const {
        const auto* settings = context.scene->GetSettings();
        return settings->lighting.pipelineType == PipelineType::ForwardPlus
            && settings->lighting.forwardPlusOpaqueShadingMode == ForwardPlusOpaqueShadingMode::VisibilityBuffer
            && !settings->debug.enableDebugVisibility;
    }

    void VisibilityOpaqueForwardPass::Initialize() {
        auto shaderManager = ServiceLocator::Get<ShaderManager>();
        auto descriptorManager = ServiceLocator::Get<DescriptorManager>();

        auto loadVariant = [&](size_t idx, const char* name, std::vector<std::string> defines) {
            Vk::ShaderProgramConfig config;
            config.useDescriptorBuffers = true;
            config.defines = std::move(defines);
            config.layoutOverride = [descriptorManager](uint32_t setIndex) {
                if (setIndex == 0) {
                    return descriptorManager->GetBindlessLayout();
                }
                return VkDescriptorSetLayout{};
            };

            _shaderProgramIds[idx] = shaderManager->LoadProgramAsync(name, {
                ShaderNames::OpaqueForwardVisibilityComp
            }, config);
        };

        loadVariant(0, "VisibilityOpaqueForwardProgram_Log", {});
        loadVariant(1, "VisibilityOpaqueForwardProgram_Linear", { ShaderDefines::UseClusterLinearSlicing });
    }

    void VisibilityOpaqueForwardPass::PrepareFrame(const RenderContext& context) {
        size_t variantIdx = (context.scene->GetSettings()->lighting.clusterSlicingMode == ClusterSlicingMode::Linear) ? 1u : 0u;
        if (!_shaderPrograms[variantIdx] && _shaderProgramIds[variantIdx] != UINT32_MAX) {
            _shaderPrograms[variantIdx] = ServiceLocator::Get<ShaderManager>()->GetResource(_shaderProgramIds[variantIdx]).get();
        }
        _shaderProgram = _shaderPrograms[variantIdx];

        auto group = context.renderTargetManager->GetGroup(RenderTargetGroupNames::Main, context.frameIndex);

        if (auto entityImg = group->GetImage(RenderTargetNames::EntityIndex)) {
            if (entityImg->GetLayout() != VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL) {
                _imageTransitions.push_back({
                    .image = entityImg,
                    .newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                    .dstStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                    .dstAccess = VK_ACCESS_2_SHADER_READ_BIT,
                    .discardContent = false
                });
            }
        }

        if (auto visibilityImg = group->GetImage(RenderTargetNames::Visibility)) {
            if (visibilityImg->GetLayout() != VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL) {
                _imageTransitions.push_back({
                    .image = visibilityImg,
                    .newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                    .dstStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                    .dstAccess = VK_ACCESS_2_SHADER_READ_BIT,
                    .discardContent = false
                });
            }
        }

        if (auto ssaoImg = group->GetImage(RenderTargetNames::SsaoAo)) {
            if (ssaoImg->GetLayout() != VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL) {
                _imageTransitions.push_back({
                    .image = ssaoImg,
                    .newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                    .dstStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                    .dstAccess = VK_ACCESS_2_SHADER_READ_BIT,
                    .discardContent = false
                });
            }
        }

        if (auto mainImg = group->GetImage(RenderTargetNames::Main)) {
            if (mainImg->GetLayout() != VK_IMAGE_LAYOUT_GENERAL) {
                _imageTransitions.push_back({
                    .image = mainImg,
                    .newLayout = VK_IMAGE_LAYOUT_GENERAL,
                    .dstStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                    .dstAccess = VK_ACCESS_2_SHADER_WRITE_BIT,
                    .discardContent = false
                });
            }
        }
    }

    void VisibilityOpaqueForwardPass::BindDescriptors(const RenderContext& context) {
        auto imageManager = ServiceLocator::Get<ImageManager>();
        auto drawData = context.scene->GetSceneDrawData();

        uint32_t fIdx = context.frameIndex;
        auto rtGroup = context.renderTargetManager->GetGroup(RenderTargetGroupNames::Main, fIdx);

        auto entityTexture = rtGroup->GetImage(RenderTargetNames::EntityIndex);
        auto visibilityTexture = rtGroup->GetImage(RenderTargetNames::Visibility);
        auto mainImage = rtGroup->GetImage(RenderTargetNames::Main);
        auto ssaoTexture = rtGroup->GetImage(RenderTargetNames::SsaoAo);

        auto nearestSampler = imageManager->GetSampler(SamplerNames::NearestClampEdge);
        auto linearSampler = imageManager->GetSampler(SamplerNames::LinearClampEdge);
        auto shadowSampler = imageManager->GetSampler(SamplerNames::ShadowSampler);

        auto dirShadowAtlas = drawData->DirectionLightShadow.shadowAtlas[fIdx].get();
        auto pointShadowAtlas = drawData->PointLightShadow.shadowAtlas[fIdx].get();
        auto spotShadowAtlas = drawData->SpotLightShadow.shadowAtlas[fIdx].get();

        auto dirColorAtlas = drawData->DirectionLightShadow.shadowColorAtlas[fIdx].get();
        auto pointColorAtlas = drawData->PointLightShadow.shadowColorAtlas[fIdx].get();
        auto spotColorAtlas = drawData->SpotLightShadow.shadowColorAtlas[fIdx].get();

        auto staticDirShadowAtlas = drawData->DirectionLightShadow.staticShadowAtlas[fIdx].get();
        auto staticDirColorAtlas = drawData->DirectionLightShadow.staticShadowColorAtlas[fIdx].get();

        Vk::PushDescriptorWriter pushWriter;

        pushWriter.AddCombinedImageSampler(0, entityTexture->GetView(Vk::ImageViewNames::Default), nearestSampler->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        pushWriter.AddCombinedImageSampler(1, visibilityTexture->GetView(Vk::ImageViewNames::Default), nearestSampler->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        pushWriter.AddStorageImage(2, mainImage->GetView(Vk::ImageViewNames::Default), VK_IMAGE_LAYOUT_GENERAL);
        pushWriter.AddCombinedImageSampler(3, ssaoTexture->GetView(Vk::ImageViewNames::Default), linearSampler->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

        pushWriter.AddCombinedImageSampler(4, dirShadowAtlas->GetView(Vk::ImageViewNames::Default), shadowSampler->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        pushWriter.AddCombinedImageSampler(5, pointShadowAtlas->GetView(Vk::ImageViewNames::Default), shadowSampler->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        pushWriter.AddCombinedImageSampler(6, spotShadowAtlas->GetView(Vk::ImageViewNames::Default), shadowSampler->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

        pushWriter.AddCombinedImageSampler(7, dirColorAtlas->GetView(Vk::ImageViewNames::Default), nearestSampler->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        pushWriter.AddCombinedImageSampler(8, pointColorAtlas->GetView(Vk::ImageViewNames::Default), nearestSampler->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        pushWriter.AddCombinedImageSampler(9, spotColorAtlas->GetView(Vk::ImageViewNames::Default), nearestSampler->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

        pushWriter.AddCombinedImageSampler(10, staticDirShadowAtlas->GetView(Vk::ImageViewNames::Default), shadowSampler->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        pushWriter.AddCombinedImageSampler(11, staticDirColorAtlas->GetView(Vk::ImageViewNames::Default), nearestSampler->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

        pushWriter.Push(context.cmd, _shaderProgram->GetLayout(), 2, VK_PIPELINE_BIND_POINT_COMPUTE);

        auto descriptorManager = ServiceLocator::Get<DescriptorManager>();
        std::vector<std::pair<uint32_t, Vk::DescriptorBuffer*>> buffersToBind;
        if (auto descBuffer = descriptorManager->GetBindlessBuffer()) {
            buffersToBind.push_back({ 0, descBuffer });
        }

        Vk::DescriptorUtils::BindMultipleBuffer(context.cmd, _shaderProgram->GetLayout(), VK_PIPELINE_BIND_POINT_COMPUTE, buffersToBind);
    }

    void VisibilityOpaqueForwardPass::PushConstants(const RenderContext& context) {
        Vk::PushConstant<VisibilityOpaqueForwardPC> pc{};
        pc->frameGlobalContextBufferAddr = context.scene->GetSceneDrawData()->frameContextBuffer.GetAddress(context.frameIndex);
        pc.Push(context.cmd, _shaderProgram->GetLayout());
    }

    void VisibilityOpaqueForwardPass::Dispatch(const RenderContext& context) {
        auto rtGroup = context.renderTargetManager->GetGroup(RenderTargetGroupNames::Main, context.frameIndex);
        uint32_t width = rtGroup->GetWidth();
        uint32_t height = rtGroup->GetHeight();

        uint32_t groupCountX = ComputeGroupSize::CalculateDispatchCount(width, ComputeGroupSize::Image8D);
        uint32_t groupCountY = ComputeGroupSize::CalculateDispatchCount(height, ComputeGroupSize::Image8D);

        vkCmdDispatch(context.cmd, groupCountX, groupCountY, 1);
    }
}
