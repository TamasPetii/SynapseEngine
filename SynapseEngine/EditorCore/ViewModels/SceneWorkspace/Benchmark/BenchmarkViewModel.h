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
#include "EditorCore/ViewModels/IViewModel.h"
#include "Engine/System/SystemPhaseNames.h"
#include "Engine/Profiler/ProfilerStatistics.h"
#include "BenchmarkState.h"
#include "BenchmarkIntent.h"
#include <chrono>
#include <cstdint>
#include <string>

namespace Syn {
    class BenchmarkViewModel : public IViewModel<BenchmarkState, BenchmarkIntent> {
    public:
        BenchmarkViewModel();
        ~BenchmarkViewModel() override = default;

        const BenchmarkState& GetState() const override;

        void SyncWithEngine() override;
        void Dispatch(const BenchmarkIntent& intent) override;

        std::string GenerateCsvExport(bool includeBothDomains = true) const;

    private:
        void RefreshSnapshotFromEngine();
        void RebuildProcessedViews();
        void ProcessSnapshot(
            const ProfilerStatsSnapshot& snapshot,
            const std::vector<GroupTiming>& liveFrameTimings,
            bool parsePhases,
            std::vector<UiProfilerGroup>& outGroups,
            float& outDisplayTotalMs
        ) const;

    private:
        BenchmarkState _state;
        RollingSampleBuffer _frameTimeBuffer;
        ProfilerStatsSnapshot _cachedCpuSnapshot;
        ProfilerStatsSnapshot _cachedGpuSnapshot;
        std::vector<GroupTiming> _cachedLiveCpuTimings;
        std::vector<GroupTiming> _cachedLiveGpuTimings;
        float _lastLiveFrameTimeMs = 0.0f;

        uint64_t _lastCpuGeneration = 0;
        uint64_t _lastGpuGeneration = 0;
        std::chrono::steady_clock::time_point _lastRefreshTime;
        bool _forceRefresh = true;
    };
}
