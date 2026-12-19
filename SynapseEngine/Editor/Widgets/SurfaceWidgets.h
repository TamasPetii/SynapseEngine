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

namespace Syn::UI {

    // Recessed dark Qt-style container for tables, trees, logs, and asset grids.
    bool BeginInsetPanel(const char* strId,
                         const ImVec2& size = ImVec2(0, 0),
                         const ImVec2& padding = ImVec2(0.0f, 0.0f),
                         ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoScrollbar,
                         bool autoResizeY = false);
    void EndInsetPanel();

    // Floating dark translucent pill toolbar with top rim highlight and soft drop shadow (for Viewports).
    bool BeginFloatingToolbar(const char* strId,
                              const ImVec2& screenPos,
                              const ImVec2& size,
                              const ImVec2& padding = ImVec2(6.0f, 6.0f));
    void EndFloatingToolbar();

    // Segmented workspace switcher tab for the unified titlebar.
    bool DrawWorkspaceTab(const char* label, bool isSelected, float height = 0.0f);

    // Subtle section heading with etched divider.
    void DrawSectionHeader(const char* title);

}
