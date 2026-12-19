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

#pragma once
#include "Engine/SynApi.h"
#include <cstdint>
#include <string>
#include <vector>

namespace Syn
{
    struct SYN_API GpuMemoryHeapInfo
    {
        uint32_t heapIndex = 0;
        bool isDeviceLocal = false;
        uint64_t heapSizeBytes = 0;
        uint64_t budgetBytes = 0;
        uint64_t usageBytes = 0;
        uint64_t vmaAllocatedBytes = 0;
        uint64_t vmaBlockBytes = 0;
        uint32_t vmaAllocationCount = 0;
        uint32_t vmaBlockCount = 0;
    };

    struct SYN_API MemoryBreakdownEntry
    {
        std::string name;
        std::string category;
        std::string detail;
        uint64_t bytes = 0;
        uint64_t auxBytes = 0; // Host-mapped mirror (GPU) or sparse mapping/aux bytes (CPU)
        uint32_t count = 0;
    };

    struct SYN_API MemoryBreakdownSubGroup
    {
        std::string name;
        uint64_t totalBytes = 0;
        uint64_t auxBytes = 0;
        uint32_t itemCount = 0;
        std::vector<MemoryBreakdownEntry> entries;
    };

    struct SYN_API MemoryBreakdownGroup
    {
        std::string name;
        uint64_t totalBytes = 0;
        uint64_t auxBytes = 0;
        uint32_t itemCount = 0;
        std::vector<MemoryBreakdownSubGroup> subGroups;
    };

    struct SYN_API MemorySnapshotSummary
    {
        std::string gpuDeviceName;

        // GPU OS / API Memory Budget (Device-Local heaps)
        uint64_t vramUsageBytes = 0;
        uint64_t vramBudgetBytes = 0;
        uint64_t vramTotalHeapBytes = 0;

        // GPU Allocator Totals (across all heaps)
        uint64_t vmaAllocatedBytes = 0;
        uint64_t vmaBlockBytes = 0;
        uint64_t vmaDeviceLocalAllocatedBytes = 0;
        uint64_t vmaHostVisibleAllocatedBytes = 0;
        uint32_t vmaAllocationCount = 0;
        uint32_t vmaBlockCount = 0;

        // Tracked Engine GPU Totals
        uint64_t trackedGpuTotalBytes = 0;
        uint64_t trackedGpuImageBytes = 0;
        uint64_t trackedGpuBufferBytes = 0;
        uint64_t trackedGpuHostMappedBufferBytes = 0;
        uint32_t trackedGpuImageCount = 0;
        uint32_t trackedGpuBufferCount = 0;

        // CPU OS Process & System Memory
        uint64_t processWorkingSetBytes = 0;
        uint64_t processPrivateBytes = 0;
        uint64_t processPeakWorkingSetBytes = 0;
        uint64_t systemTotalRamBytes = 0;
        uint64_t systemAvailableRamBytes = 0;

        // Tracked Engine CPU Totals
        uint64_t trackedCpuTotalBytes = 0;
        uint64_t trackedCpuEcsBytes = 0;
        uint64_t trackedCpuManagerBytes = 0;
        uint64_t trackedCpuSceneBytes = 0;
        uint32_t activeEntityCount = 0;
        uint32_t activeComponentPoolCount = 0;

        std::vector<GpuMemoryHeapInfo> gpuHeaps;
    };

    struct SYN_API MemorySnapshot
    {
        MemorySnapshotSummary summary;
        std::vector<MemoryBreakdownGroup> cpuGroups;
        std::vector<MemoryBreakdownGroup> gpuGroups;
    };
}
