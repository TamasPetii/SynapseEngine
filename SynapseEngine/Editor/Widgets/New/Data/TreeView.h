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
#include "Editor/Widgets/New/Core/UiCallback.h"
#include "Editor/Widgets/New/Core/UiText.h"
#include "Editor/Widgets/New/Core/UiTypes.h"
#include <cstdint>
#include <imgui.h>
#include <optional>
#include <span>

namespace Syn::UI
{
    struct TreeRowProps {
        uint64_t id = 0;
        UiText label{};
        const char* icon = Icon::None;
        std::optional<ImVec4> iconColor{};
        int depth = 0;
        bool isLastSibling = true;
        uint32_t ancestorContinueMask = 0;
        bool hasChildren = false;
        bool expanded = false;
        bool selected = false;
        bool visible = true;
        bool locked = false;
        bool showVisibilityToggle = true;
        bool showLockToggle = true;
        float rowHeight = 28.0f;

        UiAction onClick{};
        UiAction onDoubleClick{};
        UiAction onToggleExpand{};
        UiAction onToggleVisibility{};
        UiAction onToggleLock{};
        UiAction onHover{};
        UiAction onDragDropSource{};
        UiAction onDragDropTarget{};
        UiAction onContextMenu{};
    };

    struct TreeRowActionResult {
        bool clicked = false;
        bool doubleClicked = false;
        bool toggleExpand = false;
        bool toggleVisibility = false;
        bool toggleLock = false;
        bool hovered = false;
    };

    class TreeRowWidget {
    public:
        static TreeRowActionResult operator()(const TreeRowProps& props);
    };

    inline constexpr TreeRowWidget TreeRow{};

    template <typename TNode>
    void ComputeHierarchyGuides(std::span<const TNode> nodes, int rowIndex, bool& outIsLastSibling, uint32_t& outAncestorContinueMask);

    template <typename TNode>
    void ComputeHierarchyGuides(std::span<const TNode> nodes, int rowIndex, bool& outIsLastSibling, uint32_t& outAncestorContinueMask) {
        outIsLastSibling = true;
        outAncestorContinueMask = 0;

        const int curDepth = nodes[static_cast<size_t>(rowIndex)].depth;
        if (curDepth <= 0) return;

        int minDepth = curDepth;
        for (int i = rowIndex + 1; i < static_cast<int>(nodes.size()); ++i) {
            const int d = nodes[static_cast<size_t>(i)].depth;
            if (d == curDepth && minDepth == curDepth) {
                outIsLastSibling = false;
            } else if (d < minDepth) {
                if (d > 0 && d < 32) outAncestorContinueMask |= (1u << (d - 1));
                minDepth = d;
                if (minDepth <= 1) break;
            }
        }
    }
}
