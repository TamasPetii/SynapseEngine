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
    struct BreadcrumbItem {
        UiText label{};
        const char* icon = Icon::None;
    };

    struct BreadcrumbBarProps {
        std::string_view id{};
        UiSpan<BreadcrumbItem> items{};
        float width = 0.0f;
        UiText overflowTooltip{};
        UiFn<void(size_t index)> onSelect{};
    };

    class BreadcrumbBarWidget {
    public:
        static void operator()(const BreadcrumbBarProps& props);
    };

    inline constexpr BreadcrumbBarWidget BreadcrumbBar{};
}
