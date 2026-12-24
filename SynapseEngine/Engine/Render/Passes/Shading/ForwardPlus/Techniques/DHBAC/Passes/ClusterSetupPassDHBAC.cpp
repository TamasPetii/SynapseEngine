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

#include "ClusterSetupPassDHBAC.h"
#include "Engine/ServiceLocator.h"
#include "Engine/Shader/ShaderManager.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Vk/Buffer/BufferUtils.h"
#include "Engine/Render/RenderNames.h"
#include "Engine/Render/ShaderNames.h"
#include "Engine/Render/ComputeGroupSize.h"
#include "Engine/Vk/Rendering/PushConstant.h"

namespace Syn {

    #include "Engine/Shaders/Includes/PushConstants/ClusterSetupPC.glsl"

    void ClusterSetupPassDHBAC::Initialize() {
        auto shaderManager = ServiceLocator::Get<ShaderManager>();

        auto loadVariant = [&](size_t idx, const char* name, std::vector<std::string> defines) {
            Vk::ShaderProgramConfig config;
            config.useDescriptorBuffers = false;
            config.defines = std::move(defines);
            _shaderProgramIds[idx] = shaderManager->LoadProgramAsync(name, { ShaderNames::ClusterSetupDHBAC }, config);
        };

        loadVariant(0, "ClusterSetupProgramDHBAC_Log", {});
        loadVariant(1, "ClusterSetupProgramDHBAC_Linear", { ShaderDefines::UseClusterLinearSlicing });
    }

    void ClusterSetupPassDHBAC::PrepareFrame(const RenderContext& context) {
        size_t idx = (context.scene->GetSettings()->lighting.clusterSlicingMode == ClusterSlicingMode::Linear) ? 1u : 0u;
        if (!_shaderPrograms[idx] && _shaderProgramIds[idx] != UINT32_MAX) {
            _shaderPrograms[idx] = ServiceLocator::Get<ShaderManager>()->GetResource(_shaderProgramIds[idx]).get();
        }
        _shaderProgram = _shaderPrograms[idx];
    }

    void ClusterSetupPassDHBAC::PushConstants(const RenderContext& context) {
        auto drawData = context.scene->GetSceneDrawData();
        uint32_t fIdx = context.frameIndex;

        Vk::PushConstant<ClusterSetupPC> pc;
        pc->frameGlobalContextBufferAddr = drawData->frameContextBuffer.GetAddress(fIdx);
        pc.Push(context.cmd, _shaderProgram->GetLayout());
    }

    void ClusterSetupPassDHBAC::Dispatch(const RenderContext& context) {
        auto scene = context.scene;
        auto rtGroup = context.renderTargetManager->GetGroup(RenderTargetGroupNames::Main, context.frameIndex);
        auto drawData = scene->GetSceneDrawData();
        uint32_t fIdx = context.frameIndex;

        uint32_t groupCountX = ComputeGroupSize::CalculateDispatchCount(rtGroup->GetWidth(), scene->GetSettings()->lighting.tileSize);
        uint32_t groupCountY = ComputeGroupSize::CalculateDispatchCount(rtGroup->GetHeight(), scene->GetSettings()->lighting.tileSize);

        VkDispatchIndirectCommand resetCmd{ 0, 1, 1 };

        Vk::BufferUpdateInfo updateInfo{};
        updateInfo.buffer = drawData->ForwardPlus.clusterCountBuffer.GetHandle(fIdx);
        updateInfo.offset = 0;
        updateInfo.size = sizeof(VkDispatchIndirectCommand);
        updateInfo.pData = &resetCmd;
        Vk::BufferUtils::UpdateBuffer(context.cmd, updateInfo);

        Vk::BufferUpdateInfo transUpdateInfo{};
        transUpdateInfo.buffer = drawData->ForwardPlus.transparentClusterCountBuffer.GetHandle(fIdx);
        transUpdateInfo.offset = 0;
        transUpdateInfo.size = sizeof(VkDispatchIndirectCommand);
        transUpdateInfo.pData = &resetCmd;
        Vk::BufferUtils::UpdateBuffer(context.cmd, transUpdateInfo);

        Vk::BufferBarrierInfo updateBarrier{};
        updateBarrier.buffer = updateInfo.buffer;
        updateBarrier.srcStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
        updateBarrier.srcAccess = VK_ACCESS_2_TRANSFER_WRITE_BIT;
        updateBarrier.dstStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        updateBarrier.dstAccess = VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
        Vk::BufferUtils::InsertBarrier(context.cmd, updateBarrier);

        Vk::BufferBarrierInfo transUpdateBarrier = updateBarrier;
        transUpdateBarrier.buffer = transUpdateInfo.buffer;
        Vk::BufferUtils::InsertBarrier(context.cmd, transUpdateBarrier);

        vkCmdDispatch(context.cmd, groupCountX, groupCountY, 1);

        Vk::BufferBarrierInfo tileGridBarrier{};
        tileGridBarrier.buffer = drawData->ForwardPlus.tileGridBuffer.GetHandle(fIdx);
        tileGridBarrier.srcStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        tileGridBarrier.srcAccess = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
        tileGridBarrier.dstStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
        tileGridBarrier.dstAccess = VK_ACCESS_2_SHADER_STORAGE_READ_BIT;
        Vk::BufferUtils::InsertBarrier(context.cmd, tileGridBarrier);

        Vk::BufferBarrierInfo clusterListBarrier{};
        clusterListBarrier.buffer = drawData->ForwardPlus.clusterListBuffer.GetHandle(fIdx);
        clusterListBarrier.srcStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        clusterListBarrier.srcAccess = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
        clusterListBarrier.dstStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
        clusterListBarrier.dstAccess = VK_ACCESS_2_SHADER_STORAGE_READ_BIT;
        Vk::BufferUtils::InsertBarrier(context.cmd, clusterListBarrier);

        Vk::BufferBarrierInfo countBarrier{};
        countBarrier.buffer = drawData->ForwardPlus.clusterCountBuffer.GetHandle(fIdx);
        countBarrier.srcStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        countBarrier.srcAccess = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
        countBarrier.dstStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT;
        countBarrier.dstAccess = VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT;
        Vk::BufferUtils::InsertBarrier(context.cmd, countBarrier);

        Vk::BufferBarrierInfo transTileGridBarrier = tileGridBarrier;
        transTileGridBarrier.buffer = drawData->ForwardPlus.transparentTileGridBuffer.GetHandle(fIdx);
        Vk::BufferUtils::InsertBarrier(context.cmd, transTileGridBarrier);

        Vk::BufferBarrierInfo transClusterListBarrier = clusterListBarrier;
        transClusterListBarrier.buffer = drawData->ForwardPlus.transparentClusterListBuffer.GetHandle(fIdx);
        Vk::BufferUtils::InsertBarrier(context.cmd, transClusterListBarrier);

        Vk::BufferBarrierInfo transCountBarrier = countBarrier;
        transCountBarrier.buffer = drawData->ForwardPlus.transparentClusterCountBuffer.GetHandle(fIdx);
        Vk::BufferUtils::InsertBarrier(context.cmd, transCountBarrier);
    }
}
