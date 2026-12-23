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
#include <functional>
#include <imgui.h>
#include <vector>

namespace Syn::UI
{
    struct TitlebarHitTestState {
        float barHeight = 44.0f;
        bool anyPopupOpen = false;
        float measuredInlineMenusWidth = 300.0f;
        std::vector<ImVec4> interactiveRects;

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

        std::function<void()> onDrawMenus;
        std::vector<TitlebarWorkspaceItem> workspaces;

        std::function<void()> onMinimize;
        std::function<void()> onToggleMaximize;
        std::function<void()> onClose;
    };

    float DrawTitlebar(const TitlebarDesc& desc, TitlebarHitTestState& outHitTest);
}
