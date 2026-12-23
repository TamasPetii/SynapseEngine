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
    struct ButtonProps {
        UiText label{};
        std::string_view id{};
        const char* icon = Icon::None;
        UiText tooltip{};
        bool primary = false;
        bool fullWidth = false;
        bool disabled = false;
        float width = 0.0f;
        float height = 0.0f;
        UiAction onClick{};
    };

    struct IconButtonProps {
        std::string_view id{};
        const char* icon = Icon::None;
        UiText tooltip{};
        bool active = false;
        bool disabled = false;
        float width = 0.0f;
        float height = 0.0f;
        std::optional<ImVec4> iconColor{};
        UiAction onClick{};
    };

    struct ToggleButtonProps {
        UiText label{};
        std::string_view id{};
        const char* icon = Icon::None;
        UiText tooltip{};
        bool active = false;
        bool disabled = false;
        float width = 0.0f;
        float height = 0.0f;
        UiAction onClick{};
    };

    struct TimedCopyButtonProps {
        std::string_view id{};
        UiText label = keys.common.copy;
        UiText copiedLabel = keys.common.copied;
        UiText tooltip{};
        double feedbackDurationSec = 1.8;
        float height = 0.0f;
        UiFn<std::string()> onCopy{};
    };

    struct FilterPillProps {
        std::string_view id{};
        const char* icon = Icon::None;
        UiText tooltip{};
        TextTone tone = TextTone::Primary;
        std::optional<ImVec4> accentColor{};
        uint32_t count = 0;
        bool active = true;
        UiAction onClick{};
    };

    struct HelpButtonProps {
        std::string_view id{};
        UiText tooltip{};
        const char* icon = Icon::InfoCircle;
    };

    class ButtonWidget {
    public:
        static WidgetResult operator()(const ButtonProps& props);

    private:
        static std::string BuildLabel(const char* icon, std::string_view text);
    };

    class IconButtonWidget {
    public:
        static WidgetResult operator()(const IconButtonProps& props);
    };

    class ToggleButtonWidget {
    public:
        static WidgetResult operator()(const ToggleButtonProps& props);
    };

    class TimedCopyButtonWidget {
    public:
        static WidgetResult operator()(const TimedCopyButtonProps& props);
    };

    class FilterPillWidget {
    public:
        static WidgetResult operator()(const FilterPillProps& props);
    };

    class HelpButtonWidget {
    public:
        static WidgetResult operator()(const HelpButtonProps& props);
    };

    inline constexpr ButtonWidget Button{};
    inline constexpr IconButtonWidget IconButton{};
    inline constexpr ToggleButtonWidget ToggleButton{};
    inline constexpr TimedCopyButtonWidget TimedCopyButton{};
    inline constexpr FilterPillWidget FilterPill{};
    inline constexpr HelpButtonWidget HelpButton{};
}
