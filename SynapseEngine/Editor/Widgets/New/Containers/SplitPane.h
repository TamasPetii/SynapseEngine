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
#include "Editor/Widgets/New/Core/UiTypes.h"
#include <imgui.h>
#include <string_view>

namespace Syn::UI
{
    struct SplitPaneProps {
        std::string_view id{};
        SplitAxis axis = SplitAxis::Horizontal;
        float defaultRatio = 0.25f;
        float minFirstSize = 120.0f;
        float minSecondSize = 160.0f;
        float splitterThickness = 6.0f;
        bool noScrollbar = false;
        float* ratio = nullptr;
    };

    class SplitPaneWidget {
    public:
        static void operator()(const SplitPaneProps& props, UiAction firstPane, UiAction secondPane);

    private:
        struct Layout {
            ImVec2 firstSize{};
            ImVec2 secondSize{};
            float totalPrimary = 0.0f;
            float* ratioPtr = nullptr;
            bool horizontal = true;
        };

        static Layout ComputeLayout(const SplitPaneProps& props);
        static void DrawSplitterBar(const SplitPaneProps& props, const Layout& layout);
    };

    inline constexpr SplitPaneWidget SplitPane{};
}
