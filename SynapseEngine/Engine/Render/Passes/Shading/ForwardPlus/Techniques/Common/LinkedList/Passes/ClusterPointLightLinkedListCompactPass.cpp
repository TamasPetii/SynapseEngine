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

#include "ClusterPointLightLinkedListCompactPass.h"
#include "Engine/ServiceLocator.h"
#include "Engine/Shader/ShaderManager.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Vk/Buffer/BufferUtils.h"
#include "Engine/Vk/Rendering/PushConstant.h"
#include <array>

namespace Syn {
    #include "Engine/Shaders/Includes/PushConstants/ClusterLinkedListPC.glsl"

    void ClusterPointLightLinkedListCompactPass::Initialize() {
        auto shaderManager = ServiceLocator::Get<ShaderManager>();
        Vk::ShaderProgramConfig config;
        config.useDescriptorBuffers = false;

        _shaderProgramId = shaderManager->LoadProgramAsync("ClusterPointLightLinkedListCompactProgram", {
            ShaderNames::ClusterPointLightLinkedListCompact
            }, config);
    }

    void ClusterPointLightLinkedListCompactPass::PushConstants(const RenderContext& context) {
        auto drawData = context.scene->GetSceneDrawData();
        uint32_t fIdx = context.frameIndex;

        Vk::PushConstant<ClusterLinkedListPC> pc;
        pc->frameGlobalContextBufferAddr = drawData->frameContextBuffer.GetAddress(fIdx);
        pc->dispatchArgsBufferAddr = drawData->ForwardPlus.dispatchArgsBuffer.GetAddress(fIdx);
        pc->clusterCountBufferAddr = drawData->ForwardPlus.GetClusterCountBuffer(_domain).GetAddress(fIdx);
        pc->clusterListBufferAddr = drawData->ForwardPlus.GetClusterListBuffer(_domain).GetAddress(fIdx);
        pc->lightIndexListBufferAddr = drawData->ForwardPlus.GetPointLightIndexBuffer(_domain).GetAddress(fIdx);
        pc->headBufferAddr = drawData->ForwardPlus.pointLinkedListHeadBuffer.GetAddress(fIdx);
        pc->nodeBufferAddr = drawData->ForwardPlus.pointLinkedListNodeBuffer.GetAddress(fIdx);
        pc->counterBufferAddr = drawData->ForwardPlus.pointLinkedListCounterBuffer.GetAddress(fIdx);
        pc->maxNodeCapacity = static_cast<uint32_t>(drawData->ForwardPlus.pointLinkedListNodeBuffer.GetElementCount(fIdx));
        pc->maxLightIndexCapacity = static_cast<uint32_t>(drawData->ForwardPlus.GetPointLightIndexBuffer(_domain).GetElementCount(fIdx));
        pc.Push(context.cmd, _shaderProgram->GetLayout());
    }

    void ClusterPointLightLinkedListCompactPass::Dispatch(const RenderContext& context) {
        auto drawData = context.scene->GetSceneDrawData();
        uint32_t fIdx = context.frameIndex;

        std::array<Vk::BufferBarrierInfo, 3> barriers{};

        barriers[0].buffer = drawData->ForwardPlus.pointLinkedListHeadBuffer.GetHandle(fIdx);
        barriers[0].srcStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        barriers[0].srcAccess = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
        barriers[0].dstStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        barriers[0].dstAccess = VK_ACCESS_2_SHADER_STORAGE_READ_BIT;

        barriers[1].buffer = drawData->ForwardPlus.pointLinkedListNodeBuffer.GetHandle(fIdx);
        barriers[1].srcStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        barriers[1].srcAccess = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
        barriers[1].dstStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        barriers[1].dstAccess = VK_ACCESS_2_SHADER_STORAGE_READ_BIT;

        barriers[2].buffer = drawData->ForwardPlus.GetClusterListBuffer(_domain).GetHandle(fIdx);
        barriers[2].srcStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        barriers[2].srcAccess = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
        barriers[2].dstStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        barriers[2].dstAccess = VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;

        Vk::BufferUtils::InsertBatchedBarriers(context.cmd, barriers);

        VkBuffer indirectBuffer = drawData->ForwardPlus.dispatchArgsBuffer.GetHandle(fIdx);
        vkCmdDispatchIndirect(context.cmd, indirectBuffer, offsetof(ForwardPlusDispatchArgs, pointLinkedListCompact));
    }
}
