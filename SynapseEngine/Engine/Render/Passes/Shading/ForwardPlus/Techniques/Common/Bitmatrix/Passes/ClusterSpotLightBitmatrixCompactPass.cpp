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

#include "ClusterSpotLightBitmatrixCompactPass.h"
#include "Engine/ServiceLocator.h"
#include "Engine/Shader/ShaderManager.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Vk/Buffer/BufferUtils.h"
#include "Engine/Vk/Rendering/PushConstant.h"

namespace Syn {
    #include "Engine/Shaders/Includes/PushConstants/ClusterBitmatrixPC.glsl"

    void ClusterSpotLightBitmatrixCompactPass::Initialize() {
        auto shaderManager = ServiceLocator::Get<ShaderManager>();

        auto loadVariant = [&](size_t idx, const char* name, std::vector<std::string> defines) {
            Vk::ShaderProgramConfig config;
            config.useDescriptorBuffers = false;
            config.defines = std::move(defines);
            _shaderProgramIds[idx] = shaderManager->LoadProgramAsync(name, { ShaderNames::ClusterSpotLightBitmatrixCompact }, config);
        };

        loadVariant(0, "ClusterSpotLightBitmatrixCompact_32", {});
        loadVariant(1, "ClusterSpotLightBitmatrixCompact_64", { ShaderDefines::UseClusterCollab64Threads });
    }

    void ClusterSpotLightBitmatrixCompactPass::PrepareFrame(const RenderContext& context) {
        size_t idx = (context.scene->GetSettings()->lighting.clusterCollaborativeThreadCount == ClusterCollaborativeThreadCount::Threads64 ? 1u : 0u);
        if (!_shaderPrograms[idx] && _shaderProgramIds[idx] != UINT32_MAX) {
            _shaderPrograms[idx] = ServiceLocator::Get<ShaderManager>()->GetResource(_shaderProgramIds[idx]).get();
        }
        _shaderProgram = _shaderPrograms[idx];
    }

    void ClusterSpotLightBitmatrixCompactPass::PushConstants(const RenderContext& context) {
        auto drawData = context.scene->GetSceneDrawData();
        uint32_t fIdx = context.frameIndex;

        Vk::PushConstant<ClusterBitmatrixPC> pc;
        pc->frameGlobalContextBufferAddr = drawData->frameContextBuffer.GetAddress(fIdx);
        pc->dispatchArgsBufferAddr = drawData->ForwardPlus.dispatchArgsBuffer.GetAddress(fIdx);
        pc->clusterCountBufferAddr = drawData->ForwardPlus.GetClusterCountBuffer(_domain).GetAddress(fIdx);
        pc->clusterListBufferAddr = drawData->ForwardPlus.GetClusterListBuffer(_domain).GetAddress(fIdx);
        pc->lightIndexListBufferAddr = drawData->ForwardPlus.GetSpotLightIndexBuffer(_domain).GetAddress(fIdx);
        pc->bitmatrixBufferAddr = drawData->ForwardPlus.spotBitmatrixBuffer.GetAddress(fIdx);
        pc->maxBitmatrixWords = static_cast<uint32_t>(drawData->ForwardPlus.spotBitmatrixBuffer.GetElementCount(fIdx));
        pc->maxLightIndices = static_cast<uint32_t>(drawData->ForwardPlus.GetSpotLightIndexBuffer(_domain).GetElementCount(fIdx));
        pc.Push(context.cmd, _shaderProgram->GetLayout());
    }

    void ClusterSpotLightBitmatrixCompactPass::Dispatch(const RenderContext& context) {
        auto drawData = context.scene->GetSceneDrawData();
        uint32_t fIdx = context.frameIndex;

        Vk::BufferBarrierInfo bitmatrixBarrier{};
        bitmatrixBarrier.buffer = drawData->ForwardPlus.spotBitmatrixBuffer.GetHandle(fIdx);
        bitmatrixBarrier.srcStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        bitmatrixBarrier.srcAccess = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
        bitmatrixBarrier.dstStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        bitmatrixBarrier.dstAccess = VK_ACCESS_2_SHADER_STORAGE_READ_BIT;
        Vk::BufferUtils::InsertBarrier(context.cmd, bitmatrixBarrier);

        VkBuffer indirectBuffer = drawData->ForwardPlus.dispatchArgsBuffer.GetHandle(fIdx);
        vkCmdDispatchIndirect(context.cmd, indirectBuffer, offsetof(ForwardPlusDispatchArgs, spotBitmatrixCompact));
    }
}
