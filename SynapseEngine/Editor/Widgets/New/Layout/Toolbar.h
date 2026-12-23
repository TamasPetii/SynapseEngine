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
#include <string>
#include <string_view>

namespace Syn::UI
{
    struct ToolbarProps {
        std::string_view id{};
        float itemSpacing = 4.0f;
        float height = 0.0f;
    };

    class ToolbarScope {
    public:
        ToolbarScope(std::string_view id, float itemSpacing);

        void Left(UiAction body);
        void Right(UiAction body);
        void NextItem();
        float AvailableLeftWidth(float minWidth = 0.0f, float fallbackRightWidth = 140.0f) const;

    private:
        std::string_view _id;
        float _itemSpacing = 4.0f;
        float _leftEndX = 0.0f;
        bool _hasLeft = false;
    };

    class ToolbarWidget {
    public:
        static void operator()(const ToolbarProps& props, UiFn<void(ToolbarScope&)> body);
        static void operator()(UiFn<void(ToolbarScope&)> body);
    };

    struct TreeToolbarProps {
        std::string_view id{};
        std::string_view searchValue{};
        UiText placeholder = keys.common.search_placeholder;
        UiText expandTip = keys.common.expand_all;
        UiText collapseTip = keys.common.collapse_all;
        bool disabled = false;
        UiAction prefix{};
        UiAction afterExpand{};
        UiFn<void(std::string)> onSearch{};
    };

    class TreeToolbarWidget {
    public:
        static ExpandCommand operator()(const TreeToolbarProps& props);
    };

    inline constexpr ToolbarWidget Toolbar{};
    inline constexpr TreeToolbarWidget TreeToolbar{};
}
