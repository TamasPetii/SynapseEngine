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
#include "Editor/Widgets/New/Core/UiText.h"
#include <span>
#include <string_view>

namespace Syn::UI
{
    struct FrameTimeGraphProps {
        std::string_view id{};
        std::span<const float> history{};
        int offset = 0;
        int count = 0;
        UiText overlay{};
        float height = 52.0f;
    };

    struct MemoryGraphProps {
        std::string_view id{};
        std::span<const float> historyMB{};
        int offset = 0;
        int count = 0;
        float budgetMB = 0.0f;
        UiText overlay{};
        float height = 92.0f;
    };

    class FrameTimeGraphWidget {
    public:
        static void operator()(const FrameTimeGraphProps& props);
    };

    class MemoryGraphWidget {
    public:
        static void operator()(const MemoryGraphProps& props);
    };

    inline constexpr FrameTimeGraphWidget FrameTimeGraph{};
    inline constexpr MemoryGraphWidget MemoryGraph{};
}
