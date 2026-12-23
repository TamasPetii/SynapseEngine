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
#include <string>
#include <string_view>

namespace Syn::UI
{
    struct RangeScrollbarProps {
        std::string_view id{};
        float leftX = 0.0f;
        float width = 100.0f;
        float y = 0.0f;
        float height = 18.0f;

        float fullMin = 0.0f;
        float fullMax = 1.0f;
        float viewStart = 0.0f;
        float viewEnd = 1.0f;
        float minSpan = 0.05f;
        std::string centerLabel{};

        UiFn<void(float newStart, float newEnd)> onChange{};
    };

    struct PlayheadOverlayProps {
        float x = 0.0f;
        float clipMinX = 0.0f;
        float clipMaxX = 0.0f;
        float topY = 0.0f;
        float botY = 0.0f;
    };

    class RangeScrollbarWidget {
    public:
        static bool operator()(const RangeScrollbarProps& props);

    private:
        struct DragState {
            int mode = 0;
            float startMouseX = 0.0f;
            float startViewStart = 0.0f;
            float startViewEnd = 0.0f;
        };

        static DragState& GetDragState(std::string_view id);
    };

    class PlayheadOverlayWidget {
    public:
        static void operator()(const PlayheadOverlayProps& props);
    };

    inline constexpr RangeScrollbarWidget RangeScrollbar{};
    inline constexpr PlayheadOverlayWidget PlayheadOverlay{};
}
