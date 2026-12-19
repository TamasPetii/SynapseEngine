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
#include "Engine/Profiler/ProfilerStatistics.h"
#include <imgui.h>

namespace Syn::UI {

    void DrawTimingStatsTooltip(
        const char* title,
        const char* subtitle,
        const TimingStats& stats,
        double totalRefMs,
        uint32_t windowCapacity = 0,
        bool isCaptured = false
    );

    void DrawFrameTimeGraph(
        const float* historyData,
        int historySize,
        int historyOffset,
        int validCount,
        const char* overlayText,
        float height = 52.0f
    );

    void DrawMemoryUsageGraph(
        const float* historyMB,
        int historySize,
        int historyOffset,
        int validCount,
        float budgetMB,
        const char* overlayText,
        float height = 92.0f
    );

}
