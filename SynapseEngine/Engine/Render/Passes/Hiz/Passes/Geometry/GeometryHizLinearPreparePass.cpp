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

#include "GeometryHizLinearPreparePass.h"
#include "Engine/ServiceLocator.h"
#include "Engine/Shader/ShaderManager.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Render/RenderNames.h"
#include "Engine/Scene/BufferNames.h"
#include "Engine/Vk/Descriptor/PushDescriptorWriter.h"
#include "Engine/Vk/Image/ImageViewNames.h"
#include "Engine/Image/ImageManager.h"
#include "Engine/Image/SamplerNames.h"
#include "Engine/Vk/Image/ImageUtils.h" 
#include "Engine/Render/ComputeGroupSize.h"
#include <glm/glm.hpp>
#include "Engine/Vk/Rendering/PushConstant.h"

namespace Syn {
    
    #include "Engine/Shaders/Includes/PushConstants/HizLinearizeDepthPC.glsl"

    bool GeometryHizLinearPreparePass::ShouldExecute(const RenderContext& context) const
    {
        auto settings = context.scene->GetSettings();
        return !settings->debug.useDebugCamera;
    }

    void GeometryHizLinearPreparePass::Initialize() {
        auto shaderManager = ServiceLocator::Get<ShaderManager>();
        _shaderProgramIds[0] = shaderManager->LoadProgramAsync("HizLinearizeDepthProgram", {
            ShaderNames::HizLinearizeDepth
            });
        _shaderProgramIds[1] = shaderManager->LoadProgramAsync("HizLinearizeOpaqueOnlyDepthProgram", {
            ShaderNames::HizLinearizeSingleDepth
            });
    }

    void GeometryHizLinearPreparePass::PrepareFrame(const RenderContext& context) {
        auto scene = context.scene;
        const auto& lighting = scene->GetSettings()->lighting;

        _useOpaqueOnly = (lighting.pipelineType == PipelineType::ForwardPlus
            && lighting.forwardPlusTechnique == ForwardPlusTechnique::DHBAC);

        size_t idx = _useOpaqueOnly ? 1u : 0u;
        if (!_shaderPrograms[idx] && _shaderProgramIds[idx] != UINT32_MAX) {
            _shaderPrograms[idx] = ServiceLocator::Get<ShaderManager>()->GetResource(_shaderProgramIds[idx]).get();
        }
        _shaderProgram = _shaderPrograms[idx];

        auto currGroup = context.renderTargetManager->GetGroup(RenderTargetGroupNames::Main, context.frameIndex);

        auto depthOpaque = currGroup->GetImage(RenderTargetNames::OpaqueDepth);
        auto depthPyramid = currGroup->GetImage(RenderTargetNames::DepthPyramid);

        _imageTransitions.push_back({
            depthOpaque,
            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
            VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
            VK_ACCESS_SHADER_READ_BIT,
            false
            });

        if (!_useOpaqueOnly) {
            auto depthOpaqueTransparent = currGroup->GetImage(RenderTargetNames::TransparentDepth);
            _imageTransitions.push_back({
                depthOpaqueTransparent,
                VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                VK_ACCESS_SHADER_READ_BIT,
                false
                });
        }

        _imageTransitions.push_back({
            depthPyramid,
            VK_IMAGE_LAYOUT_GENERAL,
            VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
            VK_ACCESS_SHADER_WRITE_BIT,
            true
            });
    }

    void GeometryHizLinearPreparePass::BindDescriptors(const RenderContext& context) {
        auto imageManager = ServiceLocator::Get<ImageManager>();

        auto currGroup = context.renderTargetManager->GetGroup(RenderTargetGroupNames::Main, context.frameIndex);

        auto depthOpaque = currGroup->GetImage(RenderTargetNames::OpaqueDepth);
        auto depthPyramid = currGroup->GetImage(RenderTargetNames::DepthPyramid);
        auto sampler = imageManager->GetSampler(SamplerNames::NearestClampEdge);

        std::string mip0ViewName = std::string(Vk::ImageViewNames::Default) +
                                   std::string(Vk::ImageViewNames::Mip) +
                                   "0";

        Vk::PushDescriptorWriter pushWriter;

        pushWriter.AddCombinedImageSampler(
            0,
            depthOpaque->GetView(Vk::ImageViewNames::Default),
            sampler->Handle(),
            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
        );

        if (_useOpaqueOnly) {
            pushWriter.AddStorageImage(
                1,
                depthPyramid->GetView(mip0ViewName),
                VK_IMAGE_LAYOUT_GENERAL
            );
        } else {
            auto depthOpaqueTransparent = currGroup->GetImage(RenderTargetNames::TransparentDepth);
            pushWriter.AddCombinedImageSampler(
                1,
                depthOpaqueTransparent->GetView(Vk::ImageViewNames::Default),
                sampler->Handle(),
                VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
            );

            pushWriter.AddStorageImage(
                2,
                depthPyramid->GetView(mip0ViewName),
                VK_IMAGE_LAYOUT_GENERAL
            );
        }

        pushWriter.Push(context.cmd, _shaderProgram->GetLayout(), 2, VK_PIPELINE_BIND_POINT_COMPUTE);
    }

    void GeometryHizLinearPreparePass::PushConstants(const RenderContext& context) {
        auto scene = context.scene;

        uint32_t fIdx = context.frameIndex;
        auto compManager = scene->GetComponentBufferManager();
        auto rtGroup = context.renderTargetManager->GetGroup(RenderTargetGroupNames::Main, fIdx);

        Vk::PushConstant<HizLinearizeDepthPC> pc;
		pc->frameGlobalContextBufferAddr = scene->GetSceneDrawData()->frameContextBuffer.GetAddress(fIdx);
        pc->outImageSize = glm::vec2(rtGroup->GetWidth(), rtGroup->GetHeight());    
        pc.Push(context.cmd, _shaderProgram->GetLayout());
    }

    void GeometryHizLinearPreparePass::Dispatch(const RenderContext& context) {
        auto rtGroup = context.renderTargetManager->GetGroup(RenderTargetGroupNames::Main, context.frameIndex);

        uint32_t width = rtGroup->GetWidth();
        uint32_t height = rtGroup->GetHeight();

        uint32_t groupCountX = ComputeGroupSize::CalculateDispatchCount(width, ComputeGroupSize::Image16D);
        uint32_t groupCountY = ComputeGroupSize::CalculateDispatchCount(height, ComputeGroupSize::Image16D);

        vkCmdDispatch(context.cmd, groupCountX, groupCountY, 1);

        auto depthPyramid = rtGroup->GetImage(RenderTargetNames::DepthPyramid);

        depthPyramid->TransitionLayout(
            context.cmd,
            VK_IMAGE_LAYOUT_GENERAL,
            VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
            VK_ACCESS_2_SHADER_READ_BIT
        );
    }
}