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

#include "VulkanMemoryCollector.h"
#include "Engine/ServiceLocator.h"
#include "Engine/Vk/Context.h"

namespace Syn
{
    void VulkanMemoryCollector::Collect(MemorySnapshot& outSnapshot) const
    {
        auto* vkContext = ServiceLocator::Get<Vk::Context>();
        if (!vkContext || !vkContext->GetDevice() || !vkContext->GetPhysicalDevice()) {
            return;
        }

        auto* physDevice = vkContext->GetPhysicalDevice();
        auto* device = vkContext->GetDevice();
        VmaAllocator allocator = device->GetAllocator();
        if (allocator == VK_NULL_HANDLE) {
            return;
        }

        auto& summary = outSnapshot.summary;
        summary.gpuDeviceName = physDevice->GetProperties().deviceName;

        VkPhysicalDeviceMemoryProperties memProps{};
        vkGetPhysicalDeviceMemoryProperties(physDevice->Handle(), &memProps);

        VmaBudget budgets[VK_MAX_MEMORY_HEAPS]{};
        vmaGetHeapBudgets(allocator, budgets);

        VmaTotalStatistics totalStats{};
        vmaCalculateStatistics(allocator, &totalStats);

        summary.vmaAllocatedBytes = totalStats.total.statistics.allocationBytes;
        summary.vmaBlockBytes = totalStats.total.statistics.blockBytes;
        summary.vmaAllocationCount = totalStats.total.statistics.allocationCount;
        summary.vmaBlockCount = totalStats.total.statistics.blockCount;

        summary.gpuHeaps.clear();
        summary.gpuHeaps.reserve(memProps.memoryHeapCount);

        for (uint32_t i = 0; i < memProps.memoryHeapCount; ++i) {
            const VkMemoryHeap& heap = memProps.memoryHeaps[i];
            const bool isDeviceLocal = (heap.flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) != 0;

            GpuMemoryHeapInfo info{};
            info.heapIndex = i;
            info.isDeviceLocal = isDeviceLocal;
            info.heapSizeBytes = heap.size;
            info.budgetBytes = budgets[i].budget;
            info.usageBytes = budgets[i].usage;
            info.vmaAllocatedBytes = totalStats.memoryHeap[i].statistics.allocationBytes;
            info.vmaBlockBytes = totalStats.memoryHeap[i].statistics.blockBytes;
            info.vmaAllocationCount = totalStats.memoryHeap[i].statistics.allocationCount;
            info.vmaBlockCount = totalStats.memoryHeap[i].statistics.blockCount;

            if (isDeviceLocal) {
                summary.vramTotalHeapBytes += info.heapSizeBytes;
                summary.vramBudgetBytes += info.budgetBytes;
                summary.vramUsageBytes += info.usageBytes;
                summary.vmaDeviceLocalAllocatedBytes += info.vmaAllocatedBytes;
            } else {
                summary.vmaHostVisibleAllocatedBytes += info.vmaAllocatedBytes;
            }

            summary.gpuHeaps.push_back(info);
        }
    }
}
