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
#include "EditorCore/ViewModels/SceneWorkspace/Memory/MemoryViewModel.h"
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace Syn
{
    class MemoryView : public IView<MemoryViewModel>
    {
    public:
        void Draw(MemoryViewModel& vm) override;

    private:
        enum class TreeExpandCommand : uint8_t { None, ExpandAll, CollapseAll };

        void RenderOverviewCard(MemoryViewModel& vm, const MemoryState& state);
        void RenderSettingsPopup(MemoryViewModel& vm, const MemoryState& state);
        void RenderFilterToolbar(MemoryViewModel& vm, const MemoryState& state, TreeExpandCommand& outExpandCmd);
        void RenderMemoryTable(
            MemoryViewModel& vm,
            const std::vector<MemoryBreakdownGroup>& groups,
            uint64_t totalReferenceBytes,
            bool isCpuTab,
            TreeExpandCommand expandCmd
        );

        void RenderGroupRow(
            const MemoryBreakdownGroup& group,
            uint64_t totalReferenceBytes,
            bool isCpuTab,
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

        static void DrawCpuOverviewTooltip(const MemorySnapshotSummary& s);
        static void DrawGpuOverviewTooltip(const MemorySnapshotSummary& s);
        static void DrawAllocationTooltip(
            const char* title,
            const char* subtitle,
            uint64_t bytes,
            uint64_t auxBytes,
            uint32_t count,
            uint64_t totalRefBytes,
            bool isCpuTab
        );

        static std::string FormatBytes(uint64_t bytes);
        static std::string FormatExactBytes(uint64_t bytes);
        static std::string FormatPercent(uint64_t part, uint64_t whole);

    private:
        std::unordered_map<std::string, bool> _cardStates;
        std::unordered_map<std::string, bool> _expandedNodes;
        double _copiedFeedbackUntil = 0.0;
    };
}
