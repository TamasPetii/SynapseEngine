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
#include <glm/glm.hpp>
#include <imgui.h>
#include <string_view>

namespace Syn::UI
{
    struct ColorEdit3Props {
        std::string_view id{};
        glm::vec3 value{ 1.0f };
        glm::vec3* bind = nullptr;
        ImGuiColorEditFlags flags = ImGuiColorEditFlags_None;
        bool disabled = false;
        UiText tooltip{};
        UiFn<void(glm::vec3)> onChange{};
        UiAction onActivated{};
        UiFn<void(glm::vec3)> onDeactivated{};
    };

    struct ColorEdit4Props {
        std::string_view id{};
        glm::vec4 value{ 1.0f };
        glm::vec4* bind = nullptr;
        ImGuiColorEditFlags flags = ImGuiColorEditFlags_None;
        bool disabled = false;
        UiText tooltip{};
        UiFn<void(glm::vec4)> onChange{};
        UiAction onActivated{};
        UiFn<void(glm::vec4)> onDeactivated{};
    };

    class ColorEdit3Widget {
    public:
        static WidgetResult operator()(const ColorEdit3Props& props);
    };

    class ColorEdit4Widget {
    public:
        static WidgetResult operator()(const ColorEdit4Props& props);
    };

    inline constexpr ColorEdit3Widget ColorEdit3{};
    inline constexpr ColorEdit4Widget ColorEdit4{};
}
