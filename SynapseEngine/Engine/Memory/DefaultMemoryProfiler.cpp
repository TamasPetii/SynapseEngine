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

#include "DefaultMemoryProfiler.h"
#include "MemoryNames.h"
#include "MemoryUtils.h"

namespace Syn
{
    void DefaultMemoryProfiler::AddCollector(std::unique_ptr<IMemoryCollector> collector)
    {
        if (collector) {
            _collectors.push_back(std::move(collector));
        }
    }

    MemorySnapshot DefaultMemoryProfiler::CaptureSnapshot() const
    {
        MemorySnapshot snapshot{};

        for (const auto& collector : _collectors) {
            collector->Collect(snapshot);
        }

        auto& summary = snapshot.summary;
        summary.trackedGpuTotalBytes = summary.trackedGpuImageBytes + summary.trackedGpuBufferBytes;
        summary.trackedCpuTotalBytes = summary.trackedCpuEcsBytes + summary.trackedCpuManagerBytes + summary.trackedCpuSceneBytes;

        // Reconcile any uncategorized allocator memory (e.g., ImGui, external libs, transient staging)
        if (summary.vmaAllocatedBytes > summary.trackedGpuTotalBytes) {
            const uint64_t delta = summary.vmaAllocatedBytes - summary.trackedGpuTotalBytes;
            const uint32_t trackedAllocs = summary.trackedGpuImageCount + summary.trackedGpuBufferCount;

            MemoryBreakdownSubGroup sub{};
            sub.name = MemorySubGroupNames::UncategorizedEditor;
            sub.entries.push_back({
                "ImGui / External / Staging",
                "Allocator",
                "Difference between total GPU allocator active bytes and tracked engine assets",
                delta,
                0,
                (summary.vmaAllocationCount > trackedAllocs) ? (summary.vmaAllocationCount - trackedAllocs) : 1u
            });

            MemoryUtils::AppendSubGroup(snapshot.gpuGroups, MemoryGroupNames::OtherVmaAllocations, std::move(sub));
        }

        return snapshot;
    }
}
