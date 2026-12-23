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
#include <string_view>

namespace Syn::UI
{
    struct CardProps {
        UiText title{};
        std::string_view id{};
        const char* icon = Icon::None;
        bool defaultOpen = true;
        bool collapsible = true;
        bool* open = nullptr;
        bool filterBySearch = true;
    };

    class CardWidget {
    public:
        static bool operator()(const CardProps& props, UiAction body);

    private:
        static bool Begin(const CardProps& props, bool forceExpanded);
        static void End();
    };

    inline constexpr CardWidget Card{};
}
