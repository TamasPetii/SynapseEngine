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
#include <imgui.h>
#include <string_view>

namespace Syn::UI
{
    struct FloatingToolbarProps {
        std::string_view id{};
        ImVec2 screenPos = ImVec2(0.0f, 0.0f);
        ImVec2 size = ImVec2(0.0f, 0.0f);
        ImVec2 padding = ImVec2(6.0f, 6.0f);
    };

    class FloatingToolbarWidget {
    public:
        static bool operator()(const FloatingToolbarProps& props, UiAction body);

    private:
        static bool Begin(const FloatingToolbarProps& props);
        static void End();
    };

    inline constexpr FloatingToolbarWidget FloatingToolbar{};
}
