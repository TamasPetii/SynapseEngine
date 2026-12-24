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
#include "Editor/Localization/Generated/Keys.h"
#include "Editor/Widgets/Core/UiCallback.h"
#include "Editor/Widgets/Core/UiText.h"
#include "Editor/Widgets/Core/UiTypes.h"
#include <cstddef>
#include <imgui.h>
#include <string_view>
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
        UiText label{};
        const char* icon = Icon::None;
        bool selected = false;
    };

    struct TitlebarProps {
        float height = 44.0f;
        std::string_view brandPrimary = "SYNAPSE";
        std::string_view brandSecondary{};
        ImTextureID logoTexture = 0;
        bool isMaximized = false;

        UiText overflowTooltip = keys.titlebar.more_workspaces;
        UiText overflowTitle = keys.titlebar.workspaces_header;

        UiSpan<TitlebarWorkspaceItem> workspaces{};
        UiAction onDrawMenus{};
        UiFn<void(size_t)> onSelectWorkspace{};
        UiAction onMinimize{};
        UiAction onToggleMaximize{};
        UiAction onClose{};
    };

    class TitlebarWidget {
    public:
        static float operator()(const TitlebarProps& props, TitlebarHitTestState& outHitTest);
    };

    inline constexpr TitlebarWidget Titlebar{};
}
