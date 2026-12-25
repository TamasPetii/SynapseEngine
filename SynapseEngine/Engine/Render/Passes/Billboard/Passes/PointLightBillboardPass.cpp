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

#include "PointLightBillboardPass.h"
#include "Engine/ServiceLocator.h"
#include "Engine/Shader/ShaderManager.h"
#include "Engine/Manager/ComponentBufferManager.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/BufferNames.h"
#include "Engine/Render/RenderNames.h"
#include "Engine/Vk/Image/ImageViewNames.h"
#include "Engine/Image/ImageManager.h"
#include "Engine/Image/SamplerNames.h"
#include "Engine/Vk/Buffer/BufferUtils.h"
#include "Engine/Vk/Descriptor/PushDescriptorWriter.h"
#include "Engine/Component/Light/Point/PointLightComponent.h"
#include "Engine/Vk/Rendering/PushConstant.h"
#include "Engine/Utils/PathUtils.h"

namespace Syn {
    #include "Engine/Shaders/Includes/PushConstants/BillboardPC.glsl"

    bool PointLightBillboardPass::ShouldExecute(const RenderContext& context) const {
        auto pool = context.scene->GetRegistry()->GetPool<PointLightComponent>();

        if (!pool || pool->Size() == 0)
            return false;

        return context.scene->GetSettings()->debug.enableBillboardPointLights;
    }

    void PointLightBillboardPass::Initialize() {
        InitializeBillboard("PointLightBillboardProgram", "Assets/Engine/Icons/PointLightIcon.png");
    }

    void PointLightBillboardPass::PrepareFrame(const RenderContext& context) {
        PrepareBillboardFrame(context);

        if (_mode == BillboardPassMode::Color) {
            auto drawData = context.scene->GetSceneDrawData();
            uint32_t fIdx = context.frameIndex;

            Vk::BufferCopyInfo copyRegion{};
            copyRegion.srcBuffer = drawData->PointLights.indirectBuffer.GetHandle(fIdx);
            copyRegion.dstBuffer = drawData->PointLights.billboardSingleCmdBuffer.GetHandle(fIdx);
            copyRegion.srcOffset = offsetof(VkDrawIndirectCommand, instanceCount);
            copyRegion.dstOffset = offsetof(VkDrawIndirectCommand, instanceCount);
            copyRegion.size = sizeof(uint32_t);

            Vk::BufferUtils::CopyBuffer(context.cmd, copyRegion);

            Vk::BufferBarrierInfo memBarrier{};
            memBarrier.buffer = drawData->PointLights.billboardSingleCmdBuffer.GetHandle(fIdx);
            memBarrier.srcStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
            memBarrier.srcAccess = VK_ACCESS_2_TRANSFER_WRITE_BIT;
            memBarrier.dstStage = VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT;
            memBarrier.dstAccess = VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT;

            Vk::BufferUtils::InsertBarrier(context.cmd, memBarrier);
        }
    }

    void PointLightBillboardPass::PushConstants(const RenderContext& context) {
        auto scene = context.scene;
        auto compManager = scene->GetComponentBufferManager();
        uint32_t fIdx = context.frameIndex;

        Vk::PushConstant<BillboardPC> pc;
        pc->frameGlobalContextBufferAddr = scene->GetSceneDrawData()->frameContextBuffer.GetAddress(fIdx);
        pc->visibleEntitiesAddr = compManager->GetBufferAddr(BufferNames::PointLightVisibleData, fIdx);
        pc->baseScale = 1.0f;
        pc.Push(context.cmd, _shaderProgram->GetLayout());
    }

    void PointLightBillboardPass::Draw(const RenderContext& context) {
        auto scene = context.scene;
        auto drawData = scene->GetSceneDrawData();
        uint32_t fIdx = context.frameIndex;

        vkCmdDrawIndirect(
            context.cmd,
            drawData->PointLights.billboardSingleCmdBuffer.GetHandle(fIdx),
            0,
            1,
            sizeof(VkDrawIndirectCommand)
        );
    }
}