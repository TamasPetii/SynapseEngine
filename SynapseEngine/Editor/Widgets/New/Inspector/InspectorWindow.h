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
#include "Editor/Widgets/New/Layout/EmptyState.h"
#include <string>
#include <string_view>

namespace Syn::UI
{
    struct InspectorWindowProps {
        UiText title{};
        std::string_view id{};
        const char* icon = Icon::Sliders;
        UiText searchPlaceholder = keys.common.search_placeholder;
        UiText noResultsText = keys.common.no_results;
        bool showToolbar = true;
        bool disableToolbarWhenEmpty = false;
        bool isEmpty = false;
        EmptyStateProps emptyState{};
        std::string* externalSearchQuery = nullptr;
        UiAction toolbarPrefix{};
        UiFn<void(std::string)> onSearchChange{};
    };

    class InspectorWindowWidget {
    public:
        static bool operator()(const InspectorWindowProps& props, UiAction body);
    };

    inline constexpr InspectorWindowWidget InspectorWindow{};
}
