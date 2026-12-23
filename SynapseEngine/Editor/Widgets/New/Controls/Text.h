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
#include "Editor/Widgets/New/Core/UiCallback.h"
#include "Editor/Widgets/New/Core/UiText.h"
#include "Editor/Widgets/New/Core/UiTypes.h"
#include <imgui.h>
#include <optional>
#include <string>
#include <string_view>

namespace Syn::UI
{
    struct TextProps {
        UiText text{};
        TextTone tone = TextTone::Primary;
        bool mono = false;
        bool semiBold = false;
        bool wrap = false;
        bool alignToFrame = false;
    };

    struct InputTextProps {
        std::string_view id{};
        std::string_view value{};
        std::string* bind = nullptr;
        UiText placeholder{};
        float width = 0.0f;
        bool readOnly = false;
        bool disabled = false;
        bool selectAllOnFocus = false;
        bool autoFocus = false;
        ImGuiInputTextFlags flags = ImGuiInputTextFlags_None;
        UiFn<void(std::string)> onChange{};
        UiFn<void(std::string)> onSubmit{};
    };

    struct SearchBarProps {
        std::string_view id{};
        std::string_view value{};
        UiText placeholder = keys.common.search_placeholder;
        float width = -1.0f;
        UiFn<void(std::string)> onChange{};
    };

    struct BadgeProps {
        UiText text{};
        const char* icon = Icon::None;
        TextTone tone = TextTone::Secondary;
        std::optional<ImVec4> accentColor{};
        bool mono = true;
    };

    class TextWidget {
    public:
        static void operator()(const TextProps& props);
    };

    class InputTextWidget {
    public:
        static WidgetResult operator()(const InputTextProps& props);

    private:
        static int ResizeCallback(ImGuiInputTextCallbackData* data);
    };

    class SearchBarWidget {
    public:
        static WidgetResult operator()(const SearchBarProps& props);

    private:
        static int ResizeCallback(ImGuiInputTextCallbackData* data);
    };

    class BadgeWidget {
    public:
        static void operator()(const BadgeProps& props);
    };

    inline constexpr TextWidget Text{};
    inline constexpr InputTextWidget InputText{};
    inline constexpr SearchBarWidget SearchBar{};
    inline constexpr BadgeWidget Badge{};
    inline constexpr BadgeWidget MetaPill{};
}
