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
#include "Editor/Widgets/New/Core/UiText.h"
#include "Editor/Workspace/IView.h"
#include "EditorCore/ViewModels/SceneWorkspace/Statistics/StatisticsViewModel.h"
#include <cstddef>
#include <cstdint>
#include <string>

namespace Syn
{
    class StatisticsView : public IView<StatisticsViewModel>
    {
    public:
        void Draw(StatisticsViewModel& vm) override;

    private:
        void DrawOverviewCard(StatisticsViewModel& vm, const StatisticsState& state);
        void DrawSettingsPopup(StatisticsViewModel& vm, const StatisticsState& state);
        void DrawCullingFunnelTable(const StatisticsState& state);
        void DrawResourceSummary(const StatisticsState& state);
        void DrawPassStatsCard(StatisticsViewModel& vm, const StatisticsState& state);

        static void DrawPassStatsTooltip(
            const UI::UiText& title,
            const UI::UiText& subtitle,
            uint64_t iaVertices,
            uint64_t iaPrimitives,
            uint64_t vsInvocations,
            uint64_t fsInvocations,
            uint64_t clipIn,
            uint64_t clipOut,
            uint64_t domainTotalTriangles,
            size_t passCount = 0
        );
    };
}
