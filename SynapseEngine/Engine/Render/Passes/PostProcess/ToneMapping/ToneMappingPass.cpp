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

#include "ToneMappingPass.h"
#include "Engine/ServiceLocator.h"
#include "Engine/Shader/ShaderManager.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Render/RenderNames.h"
#include "Engine/Vk/Image/ImageViewNames.h"
#include "Engine/Vk/Descriptor/PushDescriptorWriter.h"
#include "Engine/Render/ComputeGroupSize.h"
#include "Engine/Vk/Rendering/PushConstant.h"

namespace Syn {

    #include "Engine/Shaders/Includes/PushConstants/ToneMappingPC.glsl"

    bool ToneMappingPass::ShouldExecute(const RenderContext& context) const {
        const auto* settings = context.scene->GetSettings();
        return settings->postProcess.enableToneMapping
            && !settings->debug.enableDebugVisibility;
    }

    void ToneMappingPass::Initialize() {
        auto shaderManager = ServiceLocator::Get<ShaderManager>();
        _shaderProgramId = shaderManager->LoadProgramAsync("ToneMappingProgram", {
            ShaderNames::ToneMapping
        });
    }

    void ToneMappingPass::PrepareFrame(const RenderContext& context) {
        auto rt = context.renderTargetManager->GetGroup(RenderTargetGroupNames::Main, context.frameIndex);
        auto main = rt->GetImage(RenderTargetNames::Main);

        _imageTransitions.push_back({
            main,
            VK_IMAGE_LAYOUT_GENERAL,
            VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
            VK_ACCESS_2_SHADER_READ_BIT | VK_ACCESS_2_SHADER_WRITE_BIT,
            false
        });
    }

    void ToneMappingPass::BindDescriptors(const RenderContext& context) {
        auto rt = context.renderTargetManager->GetGroup(RenderTargetGroupNames::Main, context.frameIndex);
        auto main = rt->GetImage(RenderTargetNames::Main);

        Vk::PushDescriptorWriter writer;
        writer.AddStorageImage(
            0,
            main->GetView(Vk::ImageViewNames::Default),
            VK_IMAGE_LAYOUT_GENERAL
        );
        writer.Push(context.cmd, _shaderProgram->GetLayout(), 2, VK_PIPELINE_BIND_POINT_COMPUTE);
    }

    void ToneMappingPass::PushConstants(const RenderContext& context) {
        const auto& post = context.scene->GetSettings()->postProcess;

        Vk::PushConstant<ToneMappingPC> pc{};
        pc->algorithm = static_cast<uint32_t>(post.toneMappingAlgorithm);
        pc->exposure = post.exposure;
        pc->gamma = post.gamma;
        pc.Push(context.cmd, _shaderProgram->GetLayout());
    }

    void ToneMappingPass::Dispatch(const RenderContext& context) {
        auto rt = context.renderTargetManager->GetGroup(RenderTargetGroupNames::Main, context.frameIndex);

        uint32_t width = rt->GetWidth();
        uint32_t height = rt->GetHeight();

        uint32_t groupCountX = ComputeGroupSize::CalculateDispatchCount(width, ComputeGroupSize::Image8D);
        uint32_t groupCountY = ComputeGroupSize::CalculateDispatchCount(height, ComputeGroupSize::Image8D);

        vkCmdDispatch(context.cmd, groupCountX, groupCountY, 1);
    }
}
