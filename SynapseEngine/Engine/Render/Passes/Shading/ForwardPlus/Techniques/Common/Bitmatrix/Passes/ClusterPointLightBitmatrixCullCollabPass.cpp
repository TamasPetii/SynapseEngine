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

#include "ClusterPointLightBitmatrixCullCollabPass.h"
#include "Engine/ServiceLocator.h"
#include "Engine/Shader/ShaderManager.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Vk/Rendering/PushConstant.h"

namespace Syn {
    #include "Engine/Shaders/Includes/PushConstants/ClusterBitmatrixPC.glsl"

    void ClusterPointLightBitmatrixCullCollabPass::Initialize() {
        auto shaderManager = ServiceLocator::Get<ShaderManager>();

        auto loadVariant = [&](size_t idx, const char* name, std::vector<std::string> defines) {
            Vk::ShaderProgramConfig config;
            config.useDescriptorBuffers = false;
            config.defines = std::move(defines);
            _shaderProgramIds[idx] = shaderManager->LoadProgramAsync(name, { ShaderNames::ClusterPointLightBitmatrixCullCollab }, config);
        };

        loadVariant(0, "ClusterPointLightBitmatrixCullCollab_Vol_32", {});
        loadVariant(1, "ClusterPointLightBitmatrixCullCollab_Vol_64", { ShaderDefines::UseClusterCollab64Threads });
        loadVariant(2, "ClusterPointLightBitmatrixCullCollab_Fru_32", { ShaderDefines::UseClusterFrustumPointCulling });
        loadVariant(3, "ClusterPointLightBitmatrixCullCollab_Fru_64", { ShaderDefines::UseClusterFrustumPointCulling, ShaderDefines::UseClusterCollab64Threads });
    }

    bool ClusterPointLightBitmatrixCullCollabPass::ShouldExecute(const RenderContext& context) const {
        return context.scene->GetSettings()->lighting.clusterLightDispatchMode == ClusterLightDispatchMode::Collaborative;
    }

    void ClusterPointLightBitmatrixCullCollabPass::PrepareFrame(const RenderContext& context) {
        const auto& lighting = context.scene->GetSettings()->lighting;
        size_t idx = (lighting.clusterLightCullingShape == ClusterLightCullingShape::Frustum ? 2u : 0u)
                   + (lighting.clusterCollaborativeThreadCount == ClusterCollaborativeThreadCount::Threads64 ? 1u : 0u);

        if (!_shaderPrograms[idx] && _shaderProgramIds[idx] != UINT32_MAX) {
            _shaderPrograms[idx] = ServiceLocator::Get<ShaderManager>()->GetResource(_shaderProgramIds[idx]).get();
        }
        _shaderProgram = _shaderPrograms[idx];
    }

    void ClusterPointLightBitmatrixCullCollabPass::PushConstants(const RenderContext& context) {
        auto drawData = context.scene->GetSceneDrawData();
        uint32_t fIdx = context.frameIndex;

        Vk::PushConstant<ClusterBitmatrixPC> pc;
        pc->frameGlobalContextBufferAddr = drawData->frameContextBuffer.GetAddress(fIdx);
        pc->dispatchArgsBufferAddr = drawData->ForwardPlus.dispatchArgsBuffer.GetAddress(fIdx);
        pc->clusterCountBufferAddr = drawData->ForwardPlus.GetClusterCountBuffer(_domain).GetAddress(fIdx);
        pc->clusterListBufferAddr = drawData->ForwardPlus.GetClusterListBuffer(_domain).GetAddress(fIdx);
        pc->lightIndexListBufferAddr = drawData->ForwardPlus.GetPointLightIndexBuffer(_domain).GetAddress(fIdx);
        pc->bitmatrixBufferAddr = drawData->ForwardPlus.pointBitmatrixBuffer.GetAddress(fIdx);
        pc->maxBitmatrixWords = static_cast<uint32_t>(drawData->ForwardPlus.pointBitmatrixBuffer.GetElementCount(fIdx));
        pc->maxLightIndices = static_cast<uint32_t>(drawData->ForwardPlus.GetPointLightIndexBuffer(_domain).GetElementCount(fIdx));
        pc.Push(context.cmd, _shaderProgram->GetLayout());
    }

    void ClusterPointLightBitmatrixCullCollabPass::Dispatch(const RenderContext& context) {
        auto drawData = context.scene->GetSceneDrawData();
        VkBuffer indirectBuffer = drawData->ForwardPlus.dispatchArgsBuffer.GetHandle(context.frameIndex);
        vkCmdDispatchIndirect(context.cmd, indirectBuffer, offsetof(ForwardPlusDispatchArgs, pointBitmatrixCullCollab));
    }
}
