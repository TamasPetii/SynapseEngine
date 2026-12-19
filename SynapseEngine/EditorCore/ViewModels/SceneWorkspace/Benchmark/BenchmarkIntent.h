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
#include <cstdint>
#include <string>
#include <variant>
#include "BenchmarkState.h"

namespace Syn {
    struct BenchmarkSwitchTabIntent {
        ProfilerTab tab;
    };

    struct BenchmarkSetViewModeIntent {
        ProfilerViewMode mode;
    };

    struct BenchmarkSetSortModeIntent {
        ProfilerSortMode sortMode;
    };

    struct BenchmarkSetRefreshIntervalIntent {
        float intervalSec;
    };

    struct BenchmarkTogglePauseIntent {
        bool paused;
    };

    struct BenchmarkSetWindowSizeIntent {
        uint32_t windowSize;
    };

    struct BenchmarkSetCaptureConfigIntent {
        uint32_t warmupFrames;
        uint32_t targetFrames;
    };

    struct BenchmarkStartCaptureIntent {};
    struct BenchmarkCancelCaptureIntent {};
    struct BenchmarkResetStatsIntent {};
    struct BenchmarkPrintTerminalReportIntent {};

    struct BenchmarkTogglePhaseFilterIntent {
        std::string phase;
        bool isVisible;
    };

    struct BenchmarkSetSearchQueryIntent {
        std::string query;
    };

    using BenchmarkIntent = std::variant<
        BenchmarkSwitchTabIntent,
        BenchmarkSetViewModeIntent,
        BenchmarkSetSortModeIntent,
        BenchmarkSetRefreshIntervalIntent,
        BenchmarkTogglePauseIntent,
        BenchmarkSetWindowSizeIntent,
        BenchmarkSetCaptureConfigIntent,
        BenchmarkStartCaptureIntent,
        BenchmarkCancelCaptureIntent,
        BenchmarkResetStatsIntent,
        BenchmarkPrintTerminalReportIntent,
        BenchmarkTogglePhaseFilterIntent,
        BenchmarkSetSearchQueryIntent
    >;
}
