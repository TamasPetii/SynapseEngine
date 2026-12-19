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
#include "Engine/Memory/MemorySnapshot.h"
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace Syn
{
    enum class MemoryTab : uint8_t {
        CPU = 0,
        GPU
    };

    enum class MemorySortMode : uint8_t {
        SizeDesc = 0,
        SizeAsc,
        NameAsc,
        NameDesc
    };

    struct MemoryState {
        MemoryTab activeTab = MemoryTab::GPU;
        MemorySortMode sortMode = MemorySortMode::SizeDesc;

        float refreshIntervalSec = 0.5f;
        bool isPaused = false;
        bool hideEmptyEntries = true;
        std::string searchQuery;

        static constexpr int HISTORY_SIZE = 240;
        std::array<float, HISTORY_SIZE> gpuVramHistoryMB = {};
        std::array<float, HISTORY_SIZE> cpuRamHistoryMB = {};
        int historyOffset = 0;
        int historyCount = 0;

        MemorySnapshotSummary summary;

        // Filtered & sorted trees ready for direct View rendering
        std::vector<MemoryBreakdownGroup> cpuGroups;
        std::vector<MemoryBreakdownGroup> gpuGroups;
    };
}
