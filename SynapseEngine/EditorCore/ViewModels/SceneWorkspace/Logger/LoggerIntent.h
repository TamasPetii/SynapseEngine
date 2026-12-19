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
#include "Engine/Logger/LogMessage.h"
#include <cstdint>
#include <string>
#include <variant>

namespace Syn {
    struct LoggerToggleLevelIntent {
        LogLevel level;
        bool isVisible;
    };

    struct LoggerSetSearchQueryIntent {
        std::string query;
    };

    struct LoggerSetCaseSensitiveIntent {
        bool caseSensitive;
    };

    struct LoggerSetAutoScrollIntent {
        bool autoScroll;
    };

    struct LoggerSetCollapseDuplicatesIntent {
        bool collapse;
    };

    struct LoggerSetShowTimestampIntent {
        bool show;
    };

    struct LoggerSetShowLevelIntent {
        bool show;
    };

    struct LoggerSetShowSourceIntent {
        bool show;
    };

    struct LoggerSetShowDetailPaneIntent {
        bool show;
    };

    struct LoggerSetPauseIntent {
        bool paused;
    };

    struct LoggerSelectEntryIntent {
        uint64_t entryId;
    };

    struct LoggerClearIntent {};

    using LoggerIntent = std::variant<
        LoggerToggleLevelIntent,
        LoggerSetSearchQueryIntent,
        LoggerSetCaseSensitiveIntent,
        LoggerSetAutoScrollIntent,
        LoggerSetCollapseDuplicatesIntent,
        LoggerSetShowTimestampIntent,
        LoggerSetShowLevelIntent,
        LoggerSetShowSourceIntent,
        LoggerSetShowDetailPaneIntent,
        LoggerSetPauseIntent,
        LoggerSelectEntryIntent,
        LoggerClearIntent
    >;
}
