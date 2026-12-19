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
#include <imgui.h>
#include <string>
#include <unordered_map>
#include <vector>

namespace Syn {
    class BenchmarkView : public IView<BenchmarkViewModel> {
    public:
        void Draw(BenchmarkViewModel& vm) override;

    private:
        enum class TreeExpandCommand {
            None,
            ExpandAll,
            CollapseAll
        };

        void RenderOverviewCard(BenchmarkViewModel& vm, const BenchmarkState& state);
        void RenderSettingsPopup(BenchmarkViewModel& vm, const BenchmarkState& state);
        void RenderFilterToolbar(BenchmarkViewModel& vm, const BenchmarkState& state, TreeExpandCommand& outExpandCmd);
        void RenderProfilerTable(
            BenchmarkViewModel& vm,
            const std::vector<UiProfilerGroup>& timings,
            float totalTime,
            const BenchmarkState& state,
            TreeExpandCommand expandCmd
        );
        void RenderGroupRow(
            const UiProfilerGroup& group,
            float globalTotalTime,
            uint32_t windowCap,
            bool isCaptured,
            TreeExpandCommand expandCmd
        );

        bool DrawHierarchyTreeCell(
            const char* id,
            const char* label,
            int depth,
            bool hasChildren,
            bool& isExpanded,
            bool isLastSibling,
            bool parentContinues,
            bool isBold
        );

    private:
        std::unordered_map<std::string, bool> _cardStates;
        std::unordered_map<std::string, bool> _expandedNodes;
        double _copiedFeedbackUntil = 0.0;
        int _pendingWindowSize = 1000;
        bool _editingWindowSlider = false;
    };
}
