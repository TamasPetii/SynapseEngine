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

#include "ForwardPlusClusterWireframePass.h"
#include "Engine/ServiceLocator.h"
#include "Engine/Shader/ShaderManager.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Vk/Buffer/BufferUtils.h"
#include "Engine/Render/RenderNames.h"
#include "Engine/Vk/Image/ImageViewNames.h"
#include "Engine/Vk/Rendering/PushConstant.h"

#include <array>
#include <cstddef>

namespace Syn {

    #include "Engine/Shaders/Includes/PushConstants/WireframeClusterPC.glsl"

    ForwardPlusClusterWireframePass::ForwardPlusClusterWireframePass(ClusterPassDomain domain)
        : _domain(domain)
    {
    }

    ClusterPassDomain ForwardPlusClusterWireframePass::GetEffectiveDomain(const RenderContext& context) const {
        const auto& lighting = context.scene->GetSettings()->lighting;
        if (_domain == ClusterPassDomain::Transparent
            && ForwardPlusDrawGroup::UsesSeparatedTransparentClusters(lighting.forwardPlusTechnique))
        {
            return ClusterPassDomain::Transparent;
        }
        return ClusterPassDomain::Opaque;
    }

    bool ForwardPlusClusterWireframePass::ShouldExecute(const RenderContext& context) const {
        const auto& settings = context.scene->GetSettings();
        const auto& lighting = settings->lighting;
        const auto& debug = settings->debug;

        if (lighting.pipelineType != PipelineType::ForwardPlus) {
            return false;
        }

        const bool separated = ForwardPlusDrawGroup::UsesSeparatedTransparentClusters(lighting.forwardPlusTechnique);

        if (_domain == ClusterPassDomain::Transparent) {
            if (!debug.enableForwardPlusTransparentClusterWireframe) {
                return false;
            }
            return separated
                ? lighting.enableForwardPlusTransparentClustering
                : (lighting.enableForwardPlusOpaqueClustering || lighting.enableForwardPlusTransparentClustering);
        }

        if (!debug.enableForwardPlusOpaqueClusterWireframe) {
            return false;
        }
        return separated
            ? lighting.enableForwardPlusOpaqueClustering
            : (lighting.enableForwardPlusOpaqueClustering || lighting.enableForwardPlusTransparentClustering);
    }

    void ForwardPlusClusterWireframePass::Initialize() {
        auto shaderManager = ServiceLocator::Get<ShaderManager>();

        Vk::ShaderProgramConfig config;
        config.useDescriptorBuffers = false;

        _shaderProgramId = shaderManager->LoadProgramAsync(
            "ForwardPlusClusterWireframeProgram",
            {
                ShaderNames::WireframeClusterVert,
                ShaderNames::WireframeFrag
            },
            config
        );

        _graphicsState = {
            .raster = {
                .topology = VK_PRIMITIVE_TOPOLOGY_LINE_LIST,
                .cullMode = VK_CULL_MODE_NONE,
                .polygonMode = VK_POLYGON_MODE_LINE,
                .lineWidth = 1.0f
            },
            .depth = {
                .testEnable = VK_TRUE,
                .writeEnable = VK_FALSE,
                .compareOp = VK_COMPARE_OP_LESS
            },
            .colorAttachmentCount = 1
        };
    }

    void ForwardPlusClusterWireframePass::PrepareFrame(const RenderContext& context) {
        auto group = context.renderTargetManager->GetGroup(RenderTargetGroupNames::Main, context.frameIndex);
        VkExtent2D extent = { group->GetWidth(), group->GetHeight() };

        _graphicsState.renderArea = extent;

        _colorAttachments.push_back(
            Vk::RenderUtils::CreateAttachment({
                .imageView = group->GetImage(RenderTargetNames::Main)->GetView(Vk::ImageViewNames::Default),
                .layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                .loadOp = VK_ATTACHMENT_LOAD_OP_LOAD,
                .storeOp = VK_ATTACHMENT_STORE_OP_STORE
                })
        );

        _depthAttachment = Vk::RenderUtils::CreateAttachment({
            .imageView = group->GetImage(RenderTargetNames::OpaqueDepth)->GetView(Vk::ImageViewNames::Default),
            .layout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
            .loadOp = VK_ATTACHMENT_LOAD_OP_LOAD,
            .storeOp = VK_ATTACHMENT_STORE_OP_STORE
            });

        _renderInfo = Vk::RenderingInfoConfig{
            .renderArea = extent,
            .colorAttachments = _colorAttachments,
            .depthAttachment = &_depthAttachment.value(),
            .layerCount = 1
        };

        auto scene = context.scene;
        auto drawData = scene->GetSceneDrawData();
        auto& fp = drawData->ForwardPlus;
        uint32_t fIdx = context.frameIndex;

        ClusterPassDomain effectiveDomain = GetEffectiveDomain(context);
        VkBuffer cmdBuffer = fp.GetClusterWireframeCmdBuffer(_domain).GetHandle(fIdx);
        VkBuffer clusterCountBuffer = fp.GetClusterCountBuffer(effectiveDomain).GetHandle(fIdx);
        VkBuffer clusterListBuffer = fp.GetClusterListBuffer(effectiveDomain).GetHandle(fIdx);

        // Reset indirect command: 24 LINE_LIST vertices (12 edges) per cluster, instanceCount patched from GPU clusterCountBuffer
        VkDrawIndirectCommand cmdTemplate{};
        cmdTemplate.vertexCount = 24;
        cmdTemplate.instanceCount = 0;
        cmdTemplate.firstVertex = 0;
        cmdTemplate.firstInstance = 0;

        Vk::BufferUtils::UpdateBuffer(context.cmd, {
            .buffer = cmdBuffer,
            .offset = 0,
            .size = sizeof(VkDrawIndirectCommand),
            .pData = &cmdTemplate
        });

        if (clusterCountBuffer != VK_NULL_HANDLE && clusterListBuffer != VK_NULL_HANDLE) {
            std::array<Vk::BufferBarrierInfo, 3> preCopyBarriers = {{
                {
                    .buffer = cmdBuffer,
                    .srcStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT,
                    .srcAccess = VK_ACCESS_2_TRANSFER_WRITE_BIT,
                    .dstStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT,
                    .dstAccess = VK_ACCESS_2_TRANSFER_WRITE_BIT
                },
                {
                    .buffer = clusterCountBuffer,
                    .srcStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                    .srcAccess = VK_ACCESS_2_SHADER_WRITE_BIT,
                    .dstStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT,
                    .dstAccess = VK_ACCESS_2_TRANSFER_READ_BIT
                },
                {
                    .buffer = clusterListBuffer,
                    .srcStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                    .srcAccess = VK_ACCESS_2_SHADER_WRITE_BIT,
                    .dstStage = VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT,
                    .dstAccess = VK_ACCESS_2_SHADER_READ_BIT
                }
            }};
            Vk::BufferUtils::InsertBatchedBarriers(context.cmd, preCopyBarriers);

            Vk::BufferCopyInfo copyRegion{};
            copyRegion.srcBuffer = clusterCountBuffer;
            copyRegion.dstBuffer = cmdBuffer;
            copyRegion.srcOffset = 0;
            copyRegion.dstOffset = offsetof(VkDrawIndirectCommand, instanceCount);
            copyRegion.size = sizeof(uint32_t);
            Vk::BufferUtils::CopyBuffer(context.cmd, copyRegion);
        }

        Vk::BufferBarrierInfo postCopyBarrier{};
        postCopyBarrier.buffer = cmdBuffer;
        postCopyBarrier.srcStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
        postCopyBarrier.srcAccess = VK_ACCESS_2_TRANSFER_WRITE_BIT;
        postCopyBarrier.dstStage = VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT;
        postCopyBarrier.dstAccess = VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT;
        Vk::BufferUtils::InsertBarrier(context.cmd, postCopyBarrier);
    }

    void ForwardPlusClusterWireframePass::PushConstants(const RenderContext& context) {
        auto scene = context.scene;
        auto drawData = scene->GetSceneDrawData();
        auto& fp = drawData->ForwardPlus;
        uint32_t fIdx = context.frameIndex;

        ClusterPassDomain effectiveDomain = GetEffectiveDomain(context);

        Vk::PushConstant<WireframeClusterPC> pc{};
        pc->frameGlobalContextBufferAddr = drawData->frameContextBuffer.GetAddress(fIdx);
        pc->clusterListBufferAddr = fp.GetClusterListBuffer(effectiveDomain).GetAddress(fIdx);
        pc->color = (_domain == ClusterPassDomain::Transparent)
            ? glm::vec4(1.0f, 0.35f, 0.75f, 1.0f)
            : glm::vec4(1.0f, 1.0f, 1.0f, 1.0f);
        pc.Push(context.cmd, _shaderProgram->GetLayout());
    }

    void ForwardPlusClusterWireframePass::Draw(const RenderContext& context) {
        auto scene = context.scene;
        auto drawData = scene->GetSceneDrawData();
        uint32_t fIdx = context.frameIndex;

        VkBuffer indirectBuffer = drawData->ForwardPlus.GetClusterWireframeCmdBuffer(_domain).GetHandle(fIdx);
        if (indirectBuffer == VK_NULL_HANDLE) {
            return;
        }

        vkCmdDrawIndirect(
            context.cmd,
            indirectBuffer,
            0,
            1,
            sizeof(VkDrawIndirectCommand)
        );
    }
}
