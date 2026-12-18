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
#include <functional>
#include <vector>

namespace Syn::UI {

    // Stores client-space interactive rects and cached layout measurements from the latest frame.
    struct TitlebarHitTestState {
        float barHeight = 44.0f;
        bool anyPopupOpen = false;
        float measuredInlineMenusWidth = 300.0f;
        std::vector<ImVec4> interactiveRects; // (minX, minY, maxX, maxY) in client pixel coords

        bool IsDragArea(int clientX, int clientY) const;
    };

    struct TitlebarWorkspaceItem {
        const char* label = "";
        bool selected = false;
        std::function<void()> onSelect;
    };

    struct TitlebarDesc {
        float height = 44.0f;
        const char* brandPrimary = "SYNAPSE";
        const char* brandSecondary = nullptr;
        ImTextureID logoTexture = 0;
        bool isMaximized = false;

        // Draws menus via ImGui::BeginMenu(...) — works identically both inline
        // and stacked vertically inside the compact logo dropdown popup.
        std::function<void()> onDrawMenus;

        // Responsive workspace tabs (overflows cleanly into a vertical 3-dots popup).
        std::vector<TitlebarWorkspaceItem> workspaces;

        // Window chrome actions
        std::function<void()> onMinimize;
        std::function<void()> onToggleMaximize;
        std::function<void()> onClose;
    };

    // Renders the responsive unified borderless editor titlebar and updates hit-test state.
    // Returns the exact rendered titlebar height in pixels.
    float DrawTitlebar(const TitlebarDesc& desc, TitlebarHitTestState& outHitTest);

}
