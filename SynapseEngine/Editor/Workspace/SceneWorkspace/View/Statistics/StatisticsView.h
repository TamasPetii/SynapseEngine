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
#include "EditorCore/ViewModels/SceneWorkspace/Statistics/StatisticsViewModel.h"
#include <string>
#include <unordered_map>

namespace Syn {
    class StatisticsView : public IView<StatisticsViewModel> {
    public:
        void Draw(StatisticsViewModel& vm) override;
    private:
        enum class TreeExpandCommand { None, ExpandAll, CollapseAll };

        void RenderOverviewCard(StatisticsViewModel& vm, const StatisticsState& state);
        void RenderSettingsPopup(StatisticsViewModel& vm, const StatisticsState& state);
        void RenderCullingFunnelTable(const StatisticsState& state);
        void RenderResourceSummary(const StatisticsState& state);
        void RenderPassStatsCard(StatisticsViewModel& vm, const StatisticsState& state);
        void RenderGroupRow(const UiStatGroup& group, uint64_t totalDomainTriangles, TreeExpandCommand expandCmd);

        static bool DrawHierarchyTreeCell(
            const char* id,
            const char* label,
            int depth,
            bool hasChildren,
            bool& isExpanded,
            bool isLastSibling,
            bool isBold
        );

        static void DrawPassStatsTooltip(
            const char* title,
            const char* subtitle,
            uint64_t iaVertices,
            uint64_t iaPrimitives,
            uint64_t vsInvocations,
            uint64_t fsInvocations,
            uint64_t clipIn,
            uint64_t clipOut,
            uint64_t domainTotalTriangles,
            size_t passCount = 0
        );

        static std::string FormatCompactCount(uint64_t value);
        static std::string FormatExactCount(uint64_t value);
        static std::string FormatPercent(uint64_t part, uint64_t whole);

        std::unordered_map<std::string, bool> _cardStates;
        std::unordered_map<std::string, bool> _expandedNodes;
        double _copiedFeedbackUntil = 0.0;
    };
}
