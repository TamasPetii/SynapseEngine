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
#include <imgui.h>
#include <cstdint>
#include <functional>
#include <vector>

namespace Syn::UI {

    struct TreeRowDesc {
        uint64_t id = 0;
        const char* label = "";
        const char* icon = nullptr;
        const ImVec4* iconColor = nullptr;
        int depth = 0;
        bool isLastSibling = true;
        uint32_t ancestorContinueMask = 0;
        bool hasChildren = false;
        bool isExpanded = false;
        bool isSelected = false;
        bool isVisible = true;
        bool isLocked = false;
        bool showVisibilityToggle = true;
        bool showLockToggle = true;
        float rowHeight = 28.0f;

        std::function<void()> onDragDropSource;
        std::function<void()> onDragDropTarget;
        std::function<void()> onContextMenu;
    };

    struct TreeRowResult {
        bool clicked = false;
        bool doubleClicked = false;
        bool toggleExpand = false;
        bool toggleVisibility = false;
        bool toggleLock = false;
        bool hovered = false;
    };

    // Computes whether rowIndex is the last sibling at its depth and which ancestor
    // columns have continuing sibling branches below it in a flat pre-order tree list.
    // TNode must expose an integer `depth` member.
    template <typename TNode>
    inline void ComputeTreeRowGuides(const std::vector<TNode>& nodes, int rowIndex,
                                     bool& outIsLastSibling, uint32_t& outAncestorContinueMask)
    {
        outIsLastSibling = true;
        outAncestorContinueMask = 0;

        const int curDepth = nodes[rowIndex].depth;
        if (curDepth <= 0) {
            return;
        }

        int minDepth = curDepth;
        for (int i = rowIndex + 1; i < static_cast<int>(nodes.size()); ++i) {
            const int d = nodes[i].depth;
            if (d == curDepth && minDepth == curDepth) {
                outIsLastSibling = false;
            } else if (d < minDepth) {
                if (d > 0 && d < 32) {
                    outAncestorContinueMask |= (1u << (d - 1));
                }
                minDepth = d;
                if (minDepth <= 1) {
                    break;
                }
            }
        }
    }

    // Renders a modern rounded tree/outliner row with hierarchy guide lines,
    // safe text clipping, and sleek right-aligned Lock + Visibility actions.
    TreeRowResult DrawTreeRow(const TreeRowDesc& desc);

}
