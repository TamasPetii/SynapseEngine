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

#include "SsaoBlurPass.h"
#include "Engine/ServiceLocator.h"
#include "Engine/Shader/ShaderManager.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Render/RenderNames.h"
#include "Engine/Vk/Descriptor/PushDescriptorWriter.h"
#include "Engine/Image/ImageManager.h"
#include "Engine/Image/SamplerNames.h"
#include "Engine/Vk/Image/ImageUtils.h"
#include "Engine/Render/ComputeGroupSize.h"
#include "Engine/Vk/Image/ImageViewNames.h"
#include "Engine/Vk/Rendering/PushConstant.h"

namespace Syn {

    #include "Engine/Shaders/Includes/PushConstants/SsaoBlurPC.glsl"

    bool SsaoBlurPass::ShouldExecute(const RenderContext& context) const {
        auto settings = context.scene->GetSettings();
        return settings->postProcess.enableSsao;
    }

    void SsaoBlurPass::Initialize() {
        auto shaderManager = ServiceLocator::Get<ShaderManager>();

        _shaderProgramId = shaderManager->LoadProgramAsync("SsaoBlurProgram", {
            ShaderNames::SsaoBlurComp
        });
    }

    void SsaoBlurPass::PrepareFrame(const RenderContext& context) {
        auto currGroup = context.renderTargetManager->GetGroup(RenderTargetGroupNames::Main, context.frameIndex);

        auto ssaoAo = currGroup->GetImage(RenderTargetNames::SsaoAo);
        auto ssaoAoInt = currGroup->GetImage(RenderTargetNames::SsaoAoIntermediate);

        // Horizontal: SsaoAo -> SsaoAoIntermediate
        // Vertical:   SsaoAoIntermediate -> SsaoAo
        auto* srcImg = (_axis == SsaoBlurAxis::Horizontal) ? ssaoAo : ssaoAoInt;
        auto* dstImg = (_axis == SsaoBlurAxis::Horizontal) ? ssaoAoInt : ssaoAo;

        _imageTransitions.push_back({
            srcImg,
            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
            VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
            VK_ACCESS_2_SHADER_READ_BIT,
            false
        });

        _imageTransitions.push_back({
            dstImg,
            VK_IMAGE_LAYOUT_GENERAL,
            VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
            VK_ACCESS_2_SHADER_WRITE_BIT,
            false
        });
    }

    void SsaoBlurPass::PushConstants(const RenderContext& context) {
        auto settings = context.scene->GetSettings();

        Vk::PushConstant<SsaoBlurPC> pc{};
        pc->frameGlobalContextBufferAddr = context.scene->GetSceneDrawData()->frameContextBuffer.GetAddress(context.frameIndex);
        pc->blurDirection = (_axis == SsaoBlurAxis::Horizontal) ? glm::vec2(1.0f, 0.0f) : glm::vec2(0.0f, 1.0f);
        pc->depthSharpness = settings->postProcess.depthSharpness;
        pc.Push(context.cmd, _shaderProgram->GetLayout());
    }

    void SsaoBlurPass::BindDescriptors(const RenderContext& context) {
        auto rtGroup = context.renderTargetManager->GetGroup(RenderTargetGroupNames::Main, context.frameIndex);
        auto imageManager = ServiceLocator::Get<ImageManager>();

        auto opaqueDepth = rtGroup->GetImage(RenderTargetNames::OpaqueDepth);
        auto ssaoAo = rtGroup->GetImage(RenderTargetNames::SsaoAo);
        auto ssaoAoInt = rtGroup->GetImage(RenderTargetNames::SsaoAoIntermediate);
        auto linearSampler = imageManager->GetSampler(SamplerNames::LinearClampEdge);
        auto nearestSampler = imageManager->GetSampler(SamplerNames::NearestClampEdge);

        auto* srcImg = (_axis == SsaoBlurAxis::Horizontal) ? ssaoAo : ssaoAoInt;
        auto* dstImg = (_axis == SsaoBlurAxis::Horizontal) ? ssaoAoInt : ssaoAo;

        Vk::PushDescriptorWriter pushWriter;

        pushWriter.AddCombinedImageSampler(
            0,
            srcImg->GetView(Vk::ImageViewNames::Default),
            linearSampler->Handle(),
            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
        );

        pushWriter.AddCombinedImageSampler(
            1,
            opaqueDepth->GetView(Vk::ImageViewNames::Default),
            nearestSampler->Handle(),
            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
        );

        pushWriter.AddStorageImage(
            2,
            dstImg->GetView(Vk::ImageViewNames::Default),
            VK_IMAGE_LAYOUT_GENERAL
        );

        pushWriter.Push(context.cmd, _shaderProgram->GetLayout(), 2, VK_PIPELINE_BIND_POINT_COMPUTE);
    }

    void SsaoBlurPass::Dispatch(const RenderContext& context) {
        auto rtGroup = context.renderTargetManager->GetGroup(RenderTargetGroupNames::Main, context.frameIndex);
        auto ssaoAo = rtGroup->GetImage(RenderTargetNames::SsaoAo);

        uint32_t width = rtGroup->GetWidth();
        uint32_t height = rtGroup->GetHeight();
        uint32_t groupCountX = ComputeGroupSize::CalculateDispatchCount(width, ComputeGroupSize::Image8D);
        uint32_t groupCountY = ComputeGroupSize::CalculateDispatchCount(height, ComputeGroupSize::Image8D);

        vkCmdDispatch(context.cmd, groupCountX, groupCountY, 1);

        if (_axis == SsaoBlurAxis::Vertical) {
            ssaoAo->TransitionLayout(
                context.cmd,
                VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
                VK_ACCESS_2_SHADER_READ_BIT
            );
        }
    }
}
