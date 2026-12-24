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
#include "StatisticsState.h"
#include "StatisticsIntent.h"
#include "Engine/Statistics/FrameStatisticsManager.h"
#include <chrono>
#include <span>
#include <string>
#include <vector>

namespace Syn {
    class StatisticsViewModel : public IViewModel<StatisticsState, StatisticsIntent> {
    public:
        StatisticsViewModel() = default;
        ~StatisticsViewModel() override = default;

        const StatisticsState& GetState() const override;

        void SyncWithEngine() override;
        void Dispatch(const StatisticsIntent& intent) override;

        std::string GenerateCsvExport() const;
    private:
        void RebuildState();
        void PopulateCullingOverview();
        void PopulatePassStats(std::span<const RenderPassStats> rawStats);

        static CullingStageStat MakeStage(uint64_t total, uint64_t visible, bool active);
        static const char* GetCategoryName(StatCategory category);

        StatisticsState _state;
        RawCpuRenderStats _lastRawCpuStats{};
        std::vector<RenderPassStats> _lastRawStats;
        std::chrono::steady_clock::time_point _lastRefreshTime{};
        bool _hasRefreshedOnce = false;
    };
}
