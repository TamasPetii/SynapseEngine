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
#include "Editor/Widgets/New/Core/UiTypes.h"
#include "Editor/Workspace/IView.h"
#include "EditorCore/ViewModels/SceneWorkspace/Memory/MemoryViewModel.h"
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace Syn
{
    class MemoryView : public IView<MemoryViewModel>
    {
    public:
        void Draw(MemoryViewModel& vm) override;

    private:
        void DrawOverviewCard(MemoryViewModel& vm, const MemoryState& state);
        void DrawSettingsPopup(MemoryViewModel& vm, const MemoryState& state);
        void DrawMemoryTable(
            MemoryViewModel& vm,
            const std::vector<MemoryBreakdownGroup>& groups,
            uint64_t totalReferenceBytes,
            bool isCpuTab,
            UI::ExpandCommand expandCmd
        );

        static void DrawCpuOverviewTooltip(const MemorySnapshotSummary& s);
        static void DrawGpuOverviewTooltip(const MemorySnapshotSummary& s);
        static void DrawAllocationTooltip(
            std::string_view title,
            std::string_view subtitle,
            uint64_t bytes,
            uint64_t auxBytes,
            uint32_t count,
            uint64_t totalRefBytes,
            bool isCpuTab
        );
    };
}
