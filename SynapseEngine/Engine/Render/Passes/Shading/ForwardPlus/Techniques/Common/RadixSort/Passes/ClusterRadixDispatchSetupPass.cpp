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

#include "ClusterRadixDispatchSetupPass.h"
#include "Engine/ServiceLocator.h"
#include "Engine/Shader/ShaderManager.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Vk/Buffer/BufferUtils.h"
#include "Engine/Vk/Rendering/PushConstant.h"

namespace Syn {
    #include "Engine/Shaders/Includes/PushConstants/ClusterDispatchSetupPC.glsl"

    void ClusterRadixDispatchSetupPass::Initialize() {
        auto shaderManager = ServiceLocator::Get<ShaderManager>();
        Vk::ShaderProgramConfig config;
        config.useDescriptorBuffers = false;

        _shaderProgramId = shaderManager->LoadProgramAsync("ClusterRadixDispatchSetupProgram", {
            ShaderNames::ClusterRadixDispatchSetup
            }, config);
    }

    void ClusterRadixDispatchSetupPass::PushConstants(const RenderContext& context) {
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

    void ClusterRadixDispatchSetupPass::Dispatch(const RenderContext& context) {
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

        uint32_t zero = 0u;

        Vk::BufferUpdateInfo pReset{};
        pReset.buffer = fp.pointRadixPairCountBuffer.GetHandle(fIdx);
        pReset.offset = 0;
        pReset.size = sizeof(uint32_t);
        pReset.pData = &zero;
        Vk::BufferUtils::UpdateBuffer(context.cmd, pReset);

        Vk::BufferUpdateInfo sReset{};
        sReset.buffer = fp.spotRadixPairCountBuffer.GetHandle(fIdx);
        sReset.offset = 0;
        sReset.size = sizeof(uint32_t);
        sReset.pData = &zero;
        Vk::BufferUtils::UpdateBuffer(context.cmd, sReset);

        Vk::BufferBarrierInfo pCountBarrier{};
        pCountBarrier.buffer = pReset.buffer;
        pCountBarrier.srcStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
        pCountBarrier.srcAccess = VK_ACCESS_2_TRANSFER_WRITE_BIT;
        pCountBarrier.dstStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        pCountBarrier.dstAccess = VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
        Vk::BufferUtils::InsertBarrier(context.cmd, pCountBarrier);

        Vk::BufferBarrierInfo sCountBarrier{};
        sCountBarrier.buffer = sReset.buffer;
        sCountBarrier.srcStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
        sCountBarrier.srcAccess = VK_ACCESS_2_TRANSFER_WRITE_BIT;
        sCountBarrier.dstStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        sCountBarrier.dstAccess = VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
        Vk::BufferUtils::InsertBarrier(context.cmd, sCountBarrier);

        Vk::BufferBarrierInfo clusterBarrier{};
        clusterBarrier.buffer = fp.GetClusterListBuffer(_domain).GetHandle(fIdx);
        clusterBarrier.srcStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        clusterBarrier.srcAccess = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
        clusterBarrier.dstStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        clusterBarrier.dstAccess = VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
        Vk::BufferUtils::InsertBarrier(context.cmd, clusterBarrier);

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
