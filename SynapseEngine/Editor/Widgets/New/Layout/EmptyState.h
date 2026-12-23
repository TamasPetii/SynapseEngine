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

namespace Syn::UI
{
    struct EmptyStateProps {
        const char* icon = Icon::InfoCircle;
        UiText title = keys.common.empty;
        UiText description{};
        UiText actionLabel{};
        UiAction onAction{};
    };

    class EmptyStateWidget {
    public:
        static void operator()(const EmptyStateProps& props);
    };

    inline constexpr EmptyStateWidget EmptyState{};
}
