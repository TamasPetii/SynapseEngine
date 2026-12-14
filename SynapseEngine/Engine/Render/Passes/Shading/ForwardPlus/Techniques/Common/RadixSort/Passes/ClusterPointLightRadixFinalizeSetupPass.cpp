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

#include "ClusterPointLightRadixFinalizeSetupPass.h"
#include "Engine/ServiceLocator.h"
#include "Engine/Shader/ShaderManager.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Vk/Buffer/BufferUtils.h"
#include "Engine/Vk/Rendering/PushConstant.h"
#include <algorithm>

namespace Syn {
    #include "Engine/Shaders/Includes/PushConstants/ClusterRadixPC.glsl"

    void ClusterPointLightRadixFinalizeSetupPass::Initialize() {
        auto shaderManager = ServiceLocator::Get<ShaderManager>();
        Vk::ShaderProgramConfig config;
        config.useDescriptorBuffers = false;

        _shaderProgramId = shaderManager->LoadProgramAsync("ClusterPointLightRadixFinalizeSetupProgram", {
            ShaderNames::ClusterPointLightRadixFinalizeSetup
            }, config);
    }

    void ClusterPointLightRadixFinalizeSetupPass::PushConstants(const RenderContext& context) {
        auto drawData = context.scene->GetSceneDrawData();
        uint32_t fIdx = context.frameIndex;

        uint64_t cap = std::min(
            drawData->ForwardPlus.pointRadixKeyBuffer.GetElementCount(fIdx),
            drawData->ForwardPlus.GetPointLightIndexBuffer(_domain).GetElementCount(fIdx)
        );

        Vk::PushConstant<ClusterRadixPC> pc;
        pc->frameGlobalContextBufferAddr = drawData->frameContextBuffer.GetAddress(fIdx);
        pc->dispatchArgsBufferAddr = drawData->ForwardPlus.dispatchArgsBuffer.GetAddress(fIdx);
        pc->clusterCountBufferAddr = drawData->ForwardPlus.GetClusterCountBuffer(_domain).GetAddress(fIdx);
        pc->clusterListBufferAddr = drawData->ForwardPlus.GetClusterListBuffer(_domain).GetAddress(fIdx);
        pc->lightIndexListBufferAddr = drawData->ForwardPlus.GetPointLightIndexBuffer(_domain).GetAddress(fIdx);
        pc->pairKeysBufferAddr = drawData->ForwardPlus.pointRadixKeyBuffer.GetAddress(fIdx);
        pc->pairCountBufferAddr = drawData->ForwardPlus.pointRadixPairCountBuffer.GetAddress(fIdx);
        pc->maxPairCapacity = static_cast<uint32_t>(cap);
        pc->_pad = 0u;
        pc.Push(context.cmd, _shaderProgram->GetLayout());
    }

    void ClusterPointLightRadixFinalizeSetupPass::Dispatch(const RenderContext& context) {
        auto drawData = context.scene->GetSceneDrawData();
        uint32_t fIdx = context.frameIndex;

        Vk::BufferBarrierInfo countPre{};
        countPre.buffer = drawData->ForwardPlus.pointRadixPairCountBuffer.GetHandle(fIdx);
        countPre.srcStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        countPre.srcAccess = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
        countPre.dstStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        countPre.dstAccess = VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
        Vk::BufferUtils::InsertBarrier(context.cmd, countPre);

        vkCmdDispatch(context.cmd, 1, 1, 1);

        Vk::BufferBarrierInfo countPost{};
        countPost.buffer = drawData->ForwardPlus.pointRadixPairCountBuffer.GetHandle(fIdx);
        countPost.srcStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        countPost.srcAccess = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
        countPost.dstStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        countPost.dstAccess = VK_ACCESS_2_TRANSFER_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_READ_BIT;
        Vk::BufferUtils::InsertBarrier(context.cmd, countPost);

        Vk::BufferBarrierInfo argsPost{};
        argsPost.buffer = drawData->ForwardPlus.dispatchArgsBuffer.GetHandle(fIdx);
        argsPost.srcStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        argsPost.srcAccess = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
        argsPost.dstStage = VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT;
        argsPost.dstAccess = VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT;
        Vk::BufferUtils::InsertBarrier(context.cmd, argsPost);
    }
}
