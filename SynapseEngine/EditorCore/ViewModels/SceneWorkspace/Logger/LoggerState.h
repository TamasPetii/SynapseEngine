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
#include <vector>

namespace Syn {
    struct LoggerFilters {
        bool showInfo = true;
        bool showWarning = true;
        bool showError = true;
        bool showCritical = true;
        bool caseSensitive = false;
        std::string searchQuery;
    };

    struct LoggerSettings {
        bool showTimestamp = true;
        bool showLevel = true;
        bool showSource = true;
        bool collapseDuplicates = false;
        bool autoScroll = true;
        bool showDetailPane = true;
        bool pauseUpdates = false;
    };

    struct LoggerCounts {
        uint32_t info = 0;
        uint32_t warning = 0;
        uint32_t error = 0;
        uint32_t critical = 0;
        uint32_t total = 0;
    };

    struct LoggerEntry {
        uint64_t id = 0;
        LogLevel level = LogLevel::Info;
        std::string timeShort;
        std::string timeFull;
        std::string sourceShort;
        std::string sourceFile;
        int line = 0;
        std::string singleLineMessage;
        std::string fullMessage;
        uint32_t duplicateCount = 1;
    };

    struct LoggerState {
        LoggerFilters filters;
        LoggerSettings settings;
        LoggerCounts counts;
        std::vector<LoggerEntry> filteredLogs;

        uint64_t selectedEntryId = 0;
        uint64_t version = 0;
    };
}
