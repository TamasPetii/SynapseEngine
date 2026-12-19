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
#include "Engine/Profiler/IProfiler.h"
#include "Engine/Profiler/ProfilerStatistics.h"
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace Syn
{
    enum class ProfilerTab : uint8_t {
        CPU = 0,
        GPU
    };

    enum class ProfilerViewMode : uint8_t {
        SingleFrame = 0,
        Statistics
    };

    enum class ProfilerSortMode : uint8_t {
        ExecutionOrder = 0,
        DurationDesc,
        DurationAsc,
        NameAsc,
        NameDesc
    };

    struct UiProfilerEntry {
        std::string name;
        float timeMs = 0.0f;
        TimingStats stats;
    };

    struct UiProfilerPhase {
        std::string name;
        float totalTimeMs = 0.0f;
        TimingStats stats;
        std::vector<UiProfilerEntry> entries;
    };

    struct UiProfilerGroup {
        std::string name;
        float totalTimeMs = 0.0f;
        TimingStats stats;
        std::vector<UiProfilerPhase> phases;
    };

    struct ProfilerFilters {
        bool showUpdate = true;
        bool showUploadGPU = true;
        bool showFinish = true;
        std::string searchQuery;
    };

    struct BenchmarkState {
        ProfilerTab activeTab = ProfilerTab::GPU;
        ProfilerViewMode viewMode = ProfilerViewMode::Statistics;
        ProfilerSortMode sortMode = ProfilerSortMode::ExecutionOrder;

        float refreshIntervalSec = 0.5f;
        bool isPaused = false;

        uint32_t windowSize = 1000;
        uint32_t captureWarmupFrames = 60;
        uint32_t captureTargetFrames = 1000;

        ProfilerCaptureStatus cpuCapture;
        ProfilerCaptureStatus gpuCapture;
        uint32_t cpuRecordedFrames = 0;
        uint32_t gpuRecordedFrames = 0;
        uint32_t cpuWindowCapacity = 1000;
        uint32_t gpuWindowCapacity = 1000;

        static constexpr int FRAME_HISTORY_SIZE = 240;
        std::array<float, FRAME_HISTORY_SIZE> frameTimeHistory = {};
        int frameHistoryOffset = 0;
        int frameHistoryCount = 0;

        float currentFrameTimeMs = 0.0f;
        float currentFps = 0.0f;
        float averageFps = 0.0f;

        TimingStats frameTimeStats;
        TimingStats cpuTotalStats;
        TimingStats gpuTotalStats;

        float totalCpuTimeMs = 0.0f;
        float totalGpuTimeMs = 0.0f;

        std::vector<UiProfilerGroup> cpuTimings;
        std::vector<UiProfilerGroup> gpuTimings;

        ProfilerFilters filters;
    };
}
