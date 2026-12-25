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

#include "BillboardPassBase.h"
#include "Engine/ServiceLocator.h"
#include "Engine/Shader/ShaderManager.h"
#include "Engine/Image/ImageManager.h"
#include "Engine/Image/SamplerNames.h"
#include "Engine/Render/RenderNames.h"
#include "Engine/Vk/Image/ImageViewNames.h"
#include "Engine/Vk/Descriptor/PushDescriptorWriter.h"
#include "Engine/Utils/PathUtils.h"

namespace Syn {

    std::string BillboardPassBase::MakePassName(const char* baseName) const {
        return std::string(baseName) + (_mode == BillboardPassMode::Color ? "_Color" : "_Entity");
    }

    void BillboardPassBase::InitializeBillboard(const std::string& baseProgramName, const std::string& iconRelPath) {
        auto shaderManager = ServiceLocator::Get<ShaderManager>();

        Vk::ShaderProgramConfig config;
        config.useDescriptorBuffers = false;
        if (_mode == BillboardPassMode::Entity) {
            config.defines = { ShaderDefines::BillboardEntityOnly };
        }

        std::string programName = baseProgramName + (_mode == BillboardPassMode::Color ? "_Color" : "_Entity");

        _shaderProgramId = shaderManager->LoadProgramAsync(
            programName,
            {
                ShaderNames::BillboardVert,
                ShaderNames::BillboardFrag
            },
            config
        );

        Vk::BlendState blendState = (_mode == BillboardPassMode::Color)
            ? Vk::BlendState{
                .enable = VK_TRUE,
                .srcColorFactor = VK_BLEND_FACTOR_SRC_ALPHA,
                .dstColorFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
                .colorBlendOp = VK_BLEND_OP_ADD,
                .srcAlphaFactor = VK_BLEND_FACTOR_ONE,
                .dstAlphaFactor = VK_BLEND_FACTOR_ZERO,
                .alphaBlendOp = VK_BLEND_OP_ADD
            }
            : Vk::BlendState{
                .enable = VK_FALSE
            };

        _graphicsState = {
            .raster = {
                .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
                .cullMode = VK_CULL_MODE_NONE,
                .polygonMode = VK_POLYGON_MODE_FILL
            },
            .depth = {
                .testEnable = VK_TRUE,
                .writeEnable = VK_TRUE,
                .compareOp = VK_COMPARE_OP_LESS
            },
            .blendStates = { blendState },
            .colorAttachmentCount = 1
        };

        _iconTexture = ServiceLocator::Get<ImageManager>()->LoadImageSync(PathUtils::GetAbsolutePathString(iconRelPath));
    }

    void BillboardPassBase::PrepareBillboardFrame(const RenderContext& context) {
        auto group = context.renderTargetManager->GetGroup(RenderTargetGroupNames::Main, context.frameIndex);
        VkExtent2D extent = { group->GetWidth(), group->GetHeight() };
        _graphicsState.renderArea = extent;

        if (_mode == BillboardPassMode::Color) {
            // Color pass tests against OpaqueDepth so billboards behind transparent surfaces
            // remain visible through glass (WBOIT blends transparents over Main afterwards).
            _graphicsState.depth.writeEnable = VK_TRUE;
            _graphicsState.depth.compareOp = VK_COMPARE_OP_LESS;

            _colorAttachments.push_back(Vk::RenderUtils::CreateAttachment({
                .imageView = group->GetImage(RenderTargetNames::Main)->GetView(Vk::ImageViewNames::Default),
                .layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                .loadOp = VK_ATTACHMENT_LOAD_OP_LOAD,
                .storeOp = VK_ATTACHMENT_STORE_OP_STORE
            }));

            _depthAttachment = Vk::RenderUtils::CreateAttachment({
                .imageView = group->GetImage(RenderTargetNames::OpaqueDepth)->GetView(Vk::ImageViewNames::Default),
                .layout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
                .loadOp = VK_ATTACHMENT_LOAD_OP_LOAD,
                .storeOp = VK_ATTACHMENT_STORE_OP_STORE
            });
        } else {
            // Entity picking pass:
            // - When enableTransparentPicking is ON, test & write against TransparentDepth so
            //   transparent surfaces in front of a billboard win picking, while billboards in front
            //   of transparent surfaces still overwrite EntityIndex cleanly.
            // - When enableTransparentPicking is OFF, match the exact frontmost billboard depth
            //   just written into OpaqueDepth (EQUAL works identically in Standard-Z & Reverse-Z).
            const bool transparentPicking = context.scene->GetSettings()->debug.enableTransparentPicking;

            _colorAttachments.push_back(Vk::RenderUtils::CreateAttachment({
                .imageView = group->GetImage(RenderTargetNames::EntityIndex)->GetView(Vk::ImageViewNames::Default),
                .layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                .loadOp = VK_ATTACHMENT_LOAD_OP_LOAD,
                .storeOp = VK_ATTACHMENT_STORE_OP_STORE
            }));

            if (transparentPicking) {
                _graphicsState.depth.writeEnable = VK_TRUE;
                _graphicsState.depth.compareOp = VK_COMPARE_OP_LESS;

                _depthAttachment = Vk::RenderUtils::CreateAttachment({
                    .imageView = group->GetImage(RenderTargetNames::TransparentDepth)->GetView(Vk::ImageViewNames::Default),
                    .layout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
                    .loadOp = VK_ATTACHMENT_LOAD_OP_LOAD,
                    .storeOp = VK_ATTACHMENT_STORE_OP_STORE
                });
            } else {
                _graphicsState.depth.writeEnable = VK_FALSE;
                _graphicsState.depth.compareOp = VK_COMPARE_OP_EQUAL;

                _depthAttachment = Vk::RenderUtils::CreateAttachment({
                    .imageView = group->GetImage(RenderTargetNames::OpaqueDepth)->GetView(Vk::ImageViewNames::Default),
                    .layout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
                    .loadOp = VK_ATTACHMENT_LOAD_OP_LOAD,
                    .storeOp = VK_ATTACHMENT_STORE_OP_STORE
                });
            }
        }

        _renderInfo = Vk::RenderingInfoConfig{
            .renderArea = extent,
            .colorAttachments = _colorAttachments,
            .depthAttachment = &_depthAttachment.value(),
            .layerCount = 1
        };
    }

    void BillboardPassBase::BindDescriptors(const RenderContext& context) {
        auto imageManager = ServiceLocator::Get<ImageManager>();
        auto texture = imageManager->GetResource(_iconTexture);
        auto sampler = imageManager->GetSampler(SamplerNames::LinearClampEdge)->Handle();

        Vk::PushDescriptorWriter pushWriter;
        pushWriter.AddCombinedImageSampler(
            0,
            texture->image->GetView(Vk::ImageViewNames::Default),
            sampler,
            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
        );

        pushWriter.Push(context.cmd, _shaderProgram->GetLayout(), 2, VK_PIPELINE_BIND_POINT_GRAPHICS);
    }
}
