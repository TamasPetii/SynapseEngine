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

#include "ClusterPointLightRadixSortPass.h"
#include "Engine/ServiceLocator.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Vk/Buffer/BufferUtils.h"
#include "Engine/Vk/Context.h"
#include <algorithm>

#include <volk.h>
#include <vk_radix_sort.h>

namespace Syn {
    ClusterPointLightRadixSortPass::~ClusterPointLightRadixSortPass() {
        if (_radixSorter != VK_NULL_HANDLE) {
            vrdxDestroySorter(_radixSorter);
            _radixSorter = VK_NULL_HANDLE;
        }
    }

    void ClusterPointLightRadixSortPass::Initialize() {
        auto vulkanContext = ServiceLocator::Get<Vk::Context>();

        VrdxSorterCreateInfo sorterInfo = {};
        sorterInfo.physicalDevice = vulkanContext->GetPhysicalDevice()->Handle();
        sorterInfo.device = vulkanContext->GetDevice()->Handle();
        vrdxCreateSorter(&sorterInfo, &_radixSorter);
    }

    void ClusterPointLightRadixSortPass::Execute(const RenderContext& context) {
        auto drawData = context.scene->GetSceneDrawData();
        uint32_t fIdx = context.frameIndex;

        uint32_t maxSortCount = static_cast<uint32_t>(std::min(
            drawData->ForwardPlus.pointRadixKeyBuffer.GetElementCount(fIdx),
            drawData->ForwardPlus.GetPointLightIndexBuffer(_domain).GetElementCount(fIdx)
        ));
        if (maxSortCount == 0) return;

        auto& tempBuffer = drawData->ForwardPlus.pointRadixTempBuffer;

        VrdxSorterStorageRequirements reqs{};
        vrdxGetSorterStorageRequirements(_radixSorter, maxSortCount, VRDX_SORT_MODE_KEY_VALUE, &reqs);
        tempBuffer.UpdateCapacity(fIdx, reqs.size);

        VkBuffer keysHandle = drawData->ForwardPlus.pointRadixKeyBuffer.GetHandle(fIdx);
        VkBuffer valuesHandle = drawData->ForwardPlus.GetPointLightIndexBuffer(_domain).GetHandle(fIdx);
        VkBuffer countBuffer = drawData->ForwardPlus.pointRadixPairCountBuffer.GetHandle(fIdx);

        Vk::BufferBarrierInfo keysPreBarrier{};
        keysPreBarrier.buffer = keysHandle;
        keysPreBarrier.srcStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        keysPreBarrier.srcAccess = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
        keysPreBarrier.dstStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        keysPreBarrier.dstAccess = VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
        Vk::BufferUtils::InsertBarrier(context.cmd, keysPreBarrier);

        Vk::BufferBarrierInfo valuesPreBarrier{};
        valuesPreBarrier.buffer = valuesHandle;
        valuesPreBarrier.srcStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        valuesPreBarrier.srcAccess = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
        valuesPreBarrier.dstStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        valuesPreBarrier.dstAccess = VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
        Vk::BufferUtils::InsertBarrier(context.cmd, valuesPreBarrier);

        VrdxSortInfo sortInfo{};
        sortInfo.elementCount = maxSortCount;
        sortInfo.elementCountBuffer = countBuffer;
        sortInfo.elementCountOffset = 0;
        sortInfo.keysBuffer = keysHandle;
        sortInfo.keysOffset = 0;
        sortInfo.valuesBuffer = valuesHandle;
        sortInfo.valuesOffset = 0;
        sortInfo.storageBuffer = tempBuffer.GetHandle(fIdx);
        sortInfo.storageOffset = 0;
        sortInfo.queryPool = VK_NULL_HANDLE;
        sortInfo.query = 0;

        vrdxCmdSort(context.cmd, _radixSorter, &sortInfo);

        Vk::BufferBarrierInfo keysPostBarrier{};
        keysPostBarrier.buffer = keysHandle;
        keysPostBarrier.srcStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        keysPostBarrier.srcAccess = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
        keysPostBarrier.dstStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        keysPostBarrier.dstAccess = VK_ACCESS_2_SHADER_STORAGE_READ_BIT;
        Vk::BufferUtils::InsertBarrier(context.cmd, keysPostBarrier);

        Vk::BufferBarrierInfo valuesPostBarrier{};
        valuesPostBarrier.buffer = valuesHandle;
        valuesPostBarrier.srcStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        valuesPostBarrier.srcAccess = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
        valuesPostBarrier.dstStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
        valuesPostBarrier.dstAccess = VK_ACCESS_2_SHADER_STORAGE_READ_BIT;
        Vk::BufferUtils::InsertBarrier(context.cmd, valuesPostBarrier);
    }
}
