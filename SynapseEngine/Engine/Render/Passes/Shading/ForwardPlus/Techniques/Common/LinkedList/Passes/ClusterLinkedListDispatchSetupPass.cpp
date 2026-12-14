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

#include "ClusterLinkedListDispatchSetupPass.h"
#include "Engine/ServiceLocator.h"
#include "Engine/Shader/ShaderManager.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Vk/Buffer/BufferUtils.h"
#include "Engine/Vk/Rendering/PushConstant.h"
#include <array>

namespace Syn {
    #include "Engine/Shaders/Includes/PushConstants/ClusterDispatchSetupPC.glsl"

    void ClusterLinkedListDispatchSetupPass::Initialize() {
        auto shaderManager = ServiceLocator::Get<ShaderManager>();
        Vk::ShaderProgramConfig config;
        config.useDescriptorBuffers = false;

        _shaderProgramId = shaderManager->LoadProgramAsync("ClusterLinkedListDispatchSetupProgram", {
            ShaderNames::ClusterLinkedListDispatchSetup
            }, config);
    }

    void ClusterLinkedListDispatchSetupPass::PushConstants(const RenderContext& context) {
        auto drawData = context.scene->GetSceneDrawData();
        uint32_t fIdx = context.frameIndex;
        auto& fp = drawData->ForwardPlus;

        Vk::PushConstant<ClusterDispatchSetupPC> pc;
        pc->frameGlobalContextBufferAddr = drawData->frameContextBuffer.GetAddress(fIdx);
        pc->dispatchArgsBufferAddr = fp.dispatchArgsBuffer.GetAddress(fIdx);
        pc->clusterCountBufferAddr = fp.GetClusterCountBuffer(_domain).GetAddress(fIdx);
        pc->maxPointLightIndices = static_cast<uint32_t>(fp.GetPointLightIndexBuffer(_domain).GetElementCount(fIdx));
        pc->maxSpotLightIndices = static_cast<uint32_t>(fp.GetSpotLightIndexBuffer(_domain).GetElementCount(fIdx));
        pc.Push(context.cmd, _shaderProgram->GetLayout());
    }

    void ClusterLinkedListDispatchSetupPass::Dispatch(const RenderContext& context) {
        auto drawData = context.scene->GetSceneDrawData();
        uint32_t fIdx = context.frameIndex;
        auto& fp = drawData->ForwardPlus;

        if (_domain == ClusterPassDomain::Transparent) {
            Vk::GlobalBarrierInfo reuseBarrier{};
            reuseBarrier.srcStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT;
            reuseBarrier.srcAccess = VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT | VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT;
            reuseBarrier.dstStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
            reuseBarrier.dstAccess = VK_ACCESS_2_TRANSFER_WRITE_BIT | VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
            Vk::BufferUtils::InsertGlobalBarrier(context.cmd, reuseBarrier);
        }

        const uint32_t zeros[2] = { 0u, 0u };

        Vk::BufferUpdateInfo pCounterReset{};
        pCounterReset.buffer = fp.pointLinkedListCounterBuffer.GetHandle(fIdx);
        pCounterReset.offset = 0;
        pCounterReset.size = sizeof(zeros);
        pCounterReset.pData = zeros;
        Vk::BufferUtils::UpdateBuffer(context.cmd, pCounterReset);

        Vk::BufferUpdateInfo sCounterReset{};
        sCounterReset.buffer = fp.spotLinkedListCounterBuffer.GetHandle(fIdx);
        sCounterReset.offset = 0;
        sCounterReset.size = sizeof(zeros);
        sCounterReset.pData = zeros;
        Vk::BufferUtils::UpdateBuffer(context.cmd, sCounterReset);

        Vk::BufferFillInfo pHeadReset{};
        pHeadReset.buffer = fp.pointLinkedListHeadBuffer.GetHandle(fIdx);
        pHeadReset.offset = 0;
        pHeadReset.size = VK_WHOLE_SIZE;
        pHeadReset.data = 0xFFFFFFFFu;
        Vk::BufferUtils::FillBuffer(context.cmd, pHeadReset);

        Vk::BufferFillInfo sHeadReset{};
        sHeadReset.buffer = fp.spotLinkedListHeadBuffer.GetHandle(fIdx);
        sHeadReset.offset = 0;
        sHeadReset.size = VK_WHOLE_SIZE;
        sHeadReset.data = 0xFFFFFFFFu;
        Vk::BufferUtils::FillBuffer(context.cmd, sHeadReset);

        std::array<Vk::BufferBarrierInfo, 5> preBarriers{};

        preBarriers[0].buffer = pCounterReset.buffer;
        preBarriers[0].srcStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
        preBarriers[0].srcAccess = VK_ACCESS_2_TRANSFER_WRITE_BIT;
        preBarriers[0].dstStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        preBarriers[0].dstAccess = VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;

        preBarriers[1].buffer = sCounterReset.buffer;
        preBarriers[1].srcStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
        preBarriers[1].srcAccess = VK_ACCESS_2_TRANSFER_WRITE_BIT;
        preBarriers[1].dstStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        preBarriers[1].dstAccess = VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;

        preBarriers[2].buffer = pHeadReset.buffer;
        preBarriers[2].srcStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
        preBarriers[2].srcAccess = VK_ACCESS_2_TRANSFER_WRITE_BIT;
        preBarriers[2].dstStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        preBarriers[2].dstAccess = VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;

        preBarriers[3].buffer = sHeadReset.buffer;
        preBarriers[3].srcStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
        preBarriers[3].srcAccess = VK_ACCESS_2_TRANSFER_WRITE_BIT;
        preBarriers[3].dstStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        preBarriers[3].dstAccess = VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;

        preBarriers[4].buffer = fp.GetClusterListBuffer(_domain).GetHandle(fIdx);
        preBarriers[4].srcStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        preBarriers[4].srcAccess = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
        preBarriers[4].dstStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        preBarriers[4].dstAccess = VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;

        Vk::BufferUtils::InsertBatchedBarriers(context.cmd, preBarriers);

        vkCmdDispatch(context.cmd, 1, 1, 1);

        Vk::BufferBarrierInfo barrier{};
        barrier.buffer = fp.dispatchArgsBuffer.GetHandle(fIdx);
        barrier.srcStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        barrier.srcAccess = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
        barrier.dstStage = VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT;
        barrier.dstAccess = VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT;
        Vk::BufferUtils::InsertBarrier(context.cmd, barrier);
    }
}
