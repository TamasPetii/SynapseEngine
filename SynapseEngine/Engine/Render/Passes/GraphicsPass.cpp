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

#include "GraphicsPass.h"
#include "Engine/ServiceLocator.h"
#include "Engine/Shader/ShaderManager.h"
#include "Engine/Render/RenderNames.h"
#include "Engine/Vk/Image/ImageViewNames.h"

namespace Syn {
    void GraphicsPass::Execute(const RenderContext& context)
    {
        if (!_shaderProgram && _shaderProgramId != UINT32_MAX)
            _shaderProgram = ServiceLocator::Get<ShaderManager>()->GetResource(_shaderProgramId).get();

        _colorAttachments.clear();
        _imageTransitions.clear();

        PrepareFrame(context);

        for (const auto& transition : _imageTransitions) {
            transition.image->TransitionLayout(
                context.cmd,
                transition.newLayout,
                transition.dstStage,
                transition.dstAccess,
                transition.discardContent
            );
        }

        if (_useDynamicRendering && _renderInfo.has_value()) {
            Vk::RenderUtils::BeginRendering(context.cmd, _renderInfo.value());
        }

        if (_shaderProgram) {
            Vk::GraphicsPipelineConfig effectiveState = _graphicsState;
            // When Reverse-Z is active, automatically invert depth compareOp (LESS <-> GREATER,
            // LESS_OR_EQUAL <-> GREATER_OR_EQUAL; EQUAL/ALWAYS unchanged) for passes rendering
            // against Main scene depth attachments (Shadow & Preview depth buffers stay Standard-Z).
            if (effectiveState.depth.testEnable
                && _renderInfo.has_value()
                && _renderInfo->depthAttachment != nullptr
                && context.scene
                && context.scene->GetSettings()->lighting.enableReverseZ
                && context.renderTargetManager)
            {
                if (auto mainGroup = context.renderTargetManager->GetGroup(RenderTargetGroupNames::Main, context.frameIndex)) {
                    VkImageView activeDepthView = _renderInfo->depthAttachment->imageView;
                    auto matchesMainDepth = [&](const std::string& targetName) -> bool {
                        auto img = mainGroup->GetImage(targetName);
                        return img && img->GetView(Vk::ImageViewNames::Default) == activeDepthView;
                    };

                    if (matchesMainDepth(RenderTargetNames::OpaqueDepth)
                        || matchesMainDepth(RenderTargetNames::OpaqueDepthMSAA)
                        || matchesMainDepth(RenderTargetNames::TransparentDepth))
                    {
                        effectiveState.depth.compareOp = Vk::RenderUtils::FlipDepthCompareOp(effectiveState.depth.compareOp);
                    }
                }
            }

            Vk::RenderUtils::SetGraphicsState(context.cmd, effectiveState);
            _shaderProgram->Bind(context.cmd);

            BindDescriptors(context);
            PushConstants(context);
            Draw(context);
        }

        if (_useDynamicRendering && _renderInfo.has_value()) {
            Vk::RenderUtils::EndRendering(context.cmd);
        }
    }
}