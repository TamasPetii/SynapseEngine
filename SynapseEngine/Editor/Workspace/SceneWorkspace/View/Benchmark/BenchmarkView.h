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
#include "Editor/Workspace/IView.h"
#include "EditorCore/ViewModels/SceneWorkspace/Benchmark/BenchmarkViewModel.h"
#include "Editor/Widgets/New/Core/UiText.h"
#include "Editor/Widgets/New/Core/UiTypes.h"
#include <vector>

namespace Syn
{
    class BenchmarkView : public IView<BenchmarkViewModel> {
    public:
        void Draw(BenchmarkViewModel& vm) override;

    private:
        void DrawOverviewCard(BenchmarkViewModel& vm, const BenchmarkState& state);
        void DrawSettingsPopup(BenchmarkViewModel& vm, const BenchmarkState& state);
        void DrawProfilerTable(BenchmarkViewModel& vm, const std::vector<UiProfilerGroup>& timings, float totalTime, const BenchmarkState& state, UI::ExpandCommand expandCmd);
        static void DrawTimingTooltip(const UI::UiText& title, const UI::UiText& subtitle, const TimingStats& stats, double totalRefMs, uint32_t windowCapacity, bool isCaptured);

        int _pendingWindowSize = 1000;
        bool _editingWindowSlider = false;
    };
}
