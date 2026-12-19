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

namespace Syn::UI {

    struct TreeRowDesc {
        uint64_t id = 0;
        const char* label = "";
        const char* icon = nullptr;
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

    // Renders a modern rounded tree/outliner row with hierarchy guide lines,
    // safe text clipping, and sleek right-aligned Lock + Visibility actions.
    TreeRowResult DrawTreeRow(const TreeRowDesc& desc);

}
