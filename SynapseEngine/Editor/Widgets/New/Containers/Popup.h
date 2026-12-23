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
#include <imgui.h>
#include <string_view>

namespace Syn::UI
{
    struct PopupProps {
        std::string_view id{};
        float width = 0.0f;
        ImVec2 padding = ImVec2(12.0f, 10.0f);
        ImGuiWindowFlags flags = ImGuiWindowFlags_None;
    };

    struct ContextMenuProps {
        std::string_view id{};
        ImVec2 padding = ImVec2(8.0f, 8.0f);
        bool onWindow = false;
    };

    struct ModalProps {
        UiText title{};
        std::string_view id{};
        float width = 360.0f;
        ImVec2 padding = ImVec2(14.0f, 12.0f);
        bool* open = nullptr;
        bool closeOnEscape = true;
        ImGuiWindowFlags flags = ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings;
    };

    struct MenuItemProps {
        UiText label{};
        const char* icon = Icon::None;
        const char* shortcut = nullptr;
        bool selected = false;
        bool enabled = true;
        bool danger = false;
        UiAction onClick{};
    };

    class PopupWidget {
    public:
        static bool operator()(const PopupProps& props, UiAction body);

    private:
        static void PushStyle(const ImVec2& padding, float rounding);
        static void PopStyle();
    };

    class ContextMenuWidget {
    public:
        static bool operator()(const ContextMenuProps& props, UiAction body);
    };

    class ModalWidget {
    public:
        static bool operator()(const ModalProps& props, UiAction body);
    };

    struct SubMenuProps {
        UiText label{};
        const char* icon = Icon::None;
        bool enabled = true;
    };

    class SubMenuWidget {
    public:
        static bool operator()(const SubMenuProps& props, UiAction body);
    };

    class MenuItemWidget {
    public:
        static bool operator()(const MenuItemProps& props);
    };

    inline constexpr PopupWidget Popup{};
    inline constexpr ContextMenuWidget ContextMenu{};
    inline constexpr ModalWidget Modal{};
    inline constexpr SubMenuWidget SubMenu{};
    inline constexpr MenuItemWidget MenuItem{};

    void CloseCurrentPopup();
}
