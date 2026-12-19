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
#include "MemoryState.h"
#include <string>
#include <variant>

namespace Syn
{
    struct MemorySwitchTabIntent {
        MemoryTab tab;
    };

    struct MemorySetSortModeIntent {
        MemorySortMode mode;
    };

    struct MemoryTogglePauseIntent {
        bool paused;
    };

    struct MemoryRefreshNowIntent {};

    struct MemorySetRefreshIntervalIntent {
        float intervalSec;
    };

    struct MemorySetHideEmptyIntent {
        bool hideEmpty;
    };

    struct MemorySetSearchQueryIntent {
        std::string query;
    };

    using MemoryIntent = std::variant<
        MemorySwitchTabIntent,
        MemorySetSortModeIntent,
        MemoryTogglePauseIntent,
        MemoryRefreshNowIntent,
        MemorySetRefreshIntervalIntent,
        MemorySetHideEmptyIntent,
        MemorySetSearchQueryIntent
    >;
}
