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

#include "SelectionOutlinePass.h"
#include "Engine/ServiceLocator.h"
#include "Engine/Shader/ShaderManager.h"
#include "Engine/Image/ImageManager.h"
#include "Engine/Image/SamplerNames.h"
#include "Engine/Vk/Descriptor/PushDescriptorWriter.h"
#include "Engine/Vk/Rendering/PushConstant.h"
#include "Engine/Scene/BufferNames.h"
#include "Engine/Vk/Image/ImageViewNames.h"

namespace Syn
{
    #include "Engine/Shaders/Includes/PushConstants/SelectionOutlinePC.glsl"

    bool SelectionOutlinePass::ShouldExecute(const RenderContext& context) const {
        return context.scene->GetSettings()->debug.enableSelectedOutline 
            && context.scene->GetSelectedEntity() != NULL_ENTITY;
    }

    void SelectionOutlinePass::Initialize()
    {
        auto imageManager = ServiceLocator::Get<ImageManager>();
        auto shaderManager = ServiceLocator::Get<ShaderManager>();
        Vk::ShaderProgramConfig config;
        config.useDescriptorBuffers = false;

        _shaderProgramId = shaderManager->LoadProgramAsync("SelectionOutlineProgram", {
            ShaderNames::FullscreenVert,
            ShaderNames::SelectionOutlineFrag
            }, config);

        _graphicsState = {
            .raster = {
                .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
                .cullMode = VK_CULL_MODE_NONE,
                .polygonMode = VK_POLYGON_MODE_FILL,
            },
            .depth = {
                .testEnable = VK_FALSE,
                .writeEnable = VK_FALSE,
            },
            .blendStates = {
                {
                    .enable = VK_TRUE,
                    .srcColorFactor = VK_BLEND_FACTOR_SRC_ALPHA,
                    .dstColorFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
                    .colorBlendOp = VK_BLEND_OP_ADD,
                    .srcAlphaFactor = VK_BLEND_FACTOR_ONE,
                    .dstAlphaFactor = VK_BLEND_FACTOR_ZERO,
                    .alphaBlendOp = VK_BLEND_OP_ADD
                }
            },
            .colorAttachmentCount = 1
        };
    }

    void SelectionOutlinePass::PrepareFrame(const RenderContext& context)
    {
        auto group = context.renderTargetManager->GetGroup(RenderTargetGroupNames::Main, context.frameIndex);
        _graphicsState.renderArea = VkExtent2D{ group->GetWidth(), group->GetHeight() };

        auto mainImage = group->GetImage(RenderTargetNames::Main);
        auto entityImage = group->GetImage(RenderTargetNames::EntityIndex);
        auto visibilityImage = group->GetImage(RenderTargetNames::Visibility);
        auto depthImage = group->GetImage(RenderTargetNames::DepthPyramid);

        _imageTransitions.push_back({
            .image = mainImage,
            .newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
            .dstStage = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
            .dstAccess = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
            .discardContent = false
            });

        _imageTransitions.push_back({
            .image = entityImage,
            .newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
            .dstStage = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
            .dstAccess = VK_ACCESS_2_SHADER_READ_BIT,
            .discardContent = false
            });

        _imageTransitions.push_back({
            .image = visibilityImage,
            .newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
            .dstStage = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
            .dstAccess = VK_ACCESS_2_SHADER_READ_BIT,
            .discardContent = false
            });

        _imageTransitions.push_back({
            .image = depthImage,
            .newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
            .dstStage = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
            .dstAccess = VK_ACCESS_2_SHADER_READ_BIT,
            .discardContent = false
            });

        _colorAttachments.push_back(Vk::RenderUtils::CreateAttachment({
            .imageView = mainImage->GetView(Vk::ImageViewNames::Default),
            .layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
            .loadOp = VK_ATTACHMENT_LOAD_OP_LOAD,
            .storeOp = VK_ATTACHMENT_STORE_OP_STORE
            }));

        _renderInfo = Vk::RenderingInfoConfig{
            .renderArea = _graphicsState.renderArea.value(),
            .colorAttachments = _colorAttachments,
            .layerCount = 1
        };
    }

    void SelectionOutlinePass::PushConstants(const RenderContext& context)
    {
        auto scene = context.scene;
        auto settings = scene->GetSettings();

        Vk::PushConstant<SelectionOutlinePC> pc;
        pc->frameGlobalContextBufferAddr = scene->GetSceneDrawData()->frameContextBuffer.GetAddress(context.frameIndex);
        pc->outlinePrimaryColor = settings->debug.outlinePrimaryColor;
        pc->outlineSecondaryColor = settings->debug.outlineSecondaryColor;
        pc->outlineThickness = settings->debug.outlineThickness;
        pc->enableSelectedOutline = settings->debug.enableSelectedOutline ? 1 : 0;
        pc->enableSelectedHierarchyOutline = settings->debug.enableSelectedHierarchyOutline ? 1 : 0;
        pc->selectedEntityId = scene->GetSelectedEntity();
        pc->selectedMeshIndex = scene->GetSelectedMeshIndex();
        pc.Push(context.cmd, _shaderProgram->GetLayout());
    }

    void SelectionOutlinePass::BindDescriptors(const RenderContext& context)
    {
        auto imageManager = ServiceLocator::Get<ImageManager>();
 
        auto rtGroup = context.renderTargetManager->GetGroup(RenderTargetGroupNames::Main, context.frameIndex);
        auto entityTexture = rtGroup->GetImage(RenderTargetNames::EntityIndex);
        auto visibilityTexture = rtGroup->GetImage(RenderTargetNames::Visibility);
        auto depthTexture = rtGroup->GetImage(RenderTargetNames::DepthPyramid);
        auto nearestSampler = imageManager->GetSampler(SamplerNames::NearestClampEdge);

        Vk::PushDescriptorWriter pushWriter;

        pushWriter.AddCombinedImageSampler(
            0,
            entityTexture->GetView(Vk::ImageViewNames::Default),
            nearestSampler->Handle(),
            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
        );

        pushWriter.AddCombinedImageSampler(
            1,
            depthTexture->GetView(RenderTargetViewNames::DepthTransparentMin),
            nearestSampler->Handle(),
            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
        );

        pushWriter.AddCombinedImageSampler(
            2,
            visibilityTexture->GetView(Vk::ImageViewNames::Default),
            nearestSampler->Handle(),
            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
        );

        pushWriter.Push(context.cmd, _shaderProgram->GetLayout(), 2, VK_PIPELINE_BIND_POINT_GRAPHICS);
    }

    void SelectionOutlinePass::Draw(const RenderContext& context)
    {
        vkCmdDraw(context.cmd, 3, 1, 0, 0);
    }
}