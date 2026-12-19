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

#include "LoggerViewModel.h"
#include "Engine/Logger/LogUtils.h"
#include <algorithm>
#include <cctype>
#include <chrono>
#include <format>
#include <sstream>
#include <unordered_map>

namespace Syn {

    namespace {
        std::string ToLowerCopy(const std::string& input) {
            std::string out = input;
            std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) {
                return static_cast<char>(std::tolower(c));
            });
            return out;
        }

        uint64_t Fnv1aAppend(uint64_t hash, const void* data, size_t len) {
            const auto* bytes = static_cast<const unsigned char*>(data);
            for (size_t i = 0; i < len; ++i) {
                hash ^= static_cast<uint64_t>(bytes[i]);
                hash *= 1099511628211ULL;
            }
            return hash;
        }
    }

    LoggerViewModel::LoggerViewModel(ILoggerApi* api) : _api(api) {}

    const LoggerState& LoggerViewModel::GetState() const {
        return _state;
    }

    void LoggerViewModel::SyncWithEngine() {
        if (!_api) return;

        bool needsRebuild = _filtersDirty;

        if (!_state.settings.pauseUpdates) {
            const uint64_t currentVersion = _api->GetVersion();
            if (currentVersion != _lastSyncedVersion) {
                _api->CopyLogs(_rawLogs);
                _lastSyncedVersion = currentVersion;
                _state.version = currentVersion;
                needsRebuild = true;
            }
        }

        if (needsRebuild) {
            RebuildViewEntries();
            _filtersDirty = false;
        }
    }

    void LoggerViewModel::Dispatch(const LoggerIntent& intent) {
        std::visit([this](auto&& arg) {
            using T = std::decay_t<decltype(arg)>;

            if constexpr (std::is_same_v<T, LoggerToggleLevelIntent>) {
                if (arg.level == LogLevel::Info) _state.filters.showInfo = arg.isVisible;
                else if (arg.level == LogLevel::Warning) _state.filters.showWarning = arg.isVisible;
                else if (arg.level == LogLevel::Error) _state.filters.showError = arg.isVisible;
                else if (arg.level == LogLevel::Critical) _state.filters.showCritical = arg.isVisible;
                _filtersDirty = true;
            }
            else if constexpr (std::is_same_v<T, LoggerSetSearchQueryIntent>) {
                if (_state.filters.searchQuery != arg.query) {
                    _state.filters.searchQuery = arg.query;
                    _filtersDirty = true;
                }
            }
            else if constexpr (std::is_same_v<T, LoggerSetCaseSensitiveIntent>) {
                if (_state.filters.caseSensitive != arg.caseSensitive) {
                    _state.filters.caseSensitive = arg.caseSensitive;
                    _filtersDirty = true;
                }
            }
            else if constexpr (std::is_same_v<T, LoggerSetAutoScrollIntent>) {
                _state.settings.autoScroll = arg.autoScroll;
            }
            else if constexpr (std::is_same_v<T, LoggerSetCollapseDuplicatesIntent>) {
                if (_state.settings.collapseDuplicates != arg.collapse) {
                    _state.settings.collapseDuplicates = arg.collapse;
                    _filtersDirty = true;
                }
            }
            else if constexpr (std::is_same_v<T, LoggerSetShowTimestampIntent>) {
                _state.settings.showTimestamp = arg.show;
            }
            else if constexpr (std::is_same_v<T, LoggerSetShowLevelIntent>) {
                _state.settings.showLevel = arg.show;
            }
            else if constexpr (std::is_same_v<T, LoggerSetShowSourceIntent>) {
                _state.settings.showSource = arg.show;
            }
            else if constexpr (std::is_same_v<T, LoggerSetShowDetailPaneIntent>) {
                _state.settings.showDetailPane = arg.show;
            }
            else if constexpr (std::is_same_v<T, LoggerSetPauseIntent>) {
                _state.settings.pauseUpdates = arg.paused;
            }
            else if constexpr (std::is_same_v<T, LoggerSelectEntryIntent>) {
                _state.selectedEntryId = arg.entryId;
            }
            else if constexpr (std::is_same_v<T, LoggerClearIntent>) {
                if (_api) _api->ClearLogs();
                _rawLogs.clear();
                _state.filteredLogs.clear();
                _state.counts = {};
                _state.selectedEntryId = 0;
                _lastSyncedVersion = _api ? _api->GetVersion() : 0;
                _state.version = _lastSyncedVersion;
                _filtersDirty = false;
            }
        }, intent);
    }

    std::string LoggerViewModel::GenerateClipboardExport() const {
        std::ostringstream oss;
        for (const auto& entry : _state.filteredLogs) {
            oss << "[" << entry.timeFull << "] "
                << "[" << LogUtils::LevelToString(entry.level) << "] "
                << "[" << entry.sourceShort << "] ";
            if (entry.duplicateCount > 1) {
                oss << "(x" << entry.duplicateCount << ") ";
            }
            oss << entry.fullMessage << "\n";
        }
        return oss.str();
    }

    const LoggerEntry* LoggerViewModel::FindSelectedEntry() const {
        if (_state.selectedEntryId == 0) return nullptr;
        for (const auto& entry : _state.filteredLogs) {
            if (entry.id == _state.selectedEntryId) {
                return &entry;
            }
        }
        return nullptr;
    }

    void LoggerViewModel::RebuildViewEntries() {
        _state.counts = {};
        _state.filteredLogs.clear();
        _state.filteredLogs.reserve(_rawLogs.size());

        const bool hasQuery = !_state.filters.searchQuery.empty();
        const bool caseSens = _state.filters.caseSensitive;
        const std::string queryCmp = (hasQuery && !caseSens)
            ? ToLowerCopy(_state.filters.searchQuery)
            : _state.filters.searchQuery;

        std::unordered_map<uint64_t, size_t> collapseIndex;
        if (_state.settings.collapseDuplicates) {
            collapseIndex.reserve(_rawLogs.size());
        }

        for (size_t i = 0; i < _rawLogs.size(); ++i) {
            const LogMessage& log = _rawLogs[i];

            ++_state.counts.total;
            switch (log.level) {
                case LogLevel::Info:     ++_state.counts.info; break;
                case LogLevel::Warning:  ++_state.counts.warning; break;
                case LogLevel::Error:    ++_state.counts.error; break;
                case LogLevel::Critical: ++_state.counts.critical; break;
            }

            if (log.level == LogLevel::Info && !_state.filters.showInfo) continue;
            if (log.level == LogLevel::Warning && !_state.filters.showWarning) continue;
            if (log.level == LogLevel::Error && !_state.filters.showError) continue;
            if (log.level == LogLevel::Critical && !_state.filters.showCritical) continue;

            const std::string fileName = ExtractFileName(log.file);
            const std::string sourceShort = fileName.empty()
                ? std::string("Engine")
                : std::format("{}:{}", fileName, log.line);

            if (hasQuery) {
                if (caseSens) {
                    if (log.message.find(queryCmp) == std::string::npos &&
                        sourceShort.find(queryCmp) == std::string::npos &&
                        log.file.find(queryCmp) == std::string::npos) {
                        continue;
                    }
                } else {
                    if (ToLowerCopy(log.message).find(queryCmp) == std::string::npos &&
                        ToLowerCopy(sourceShort).find(queryCmp) == std::string::npos) {
                        continue;
                    }
                }
            }

            if (_state.settings.collapseDuplicates) {
                const uint64_t key = ComputeEntryId(log, 0, true);
                auto it = collapseIndex.find(key);
                if (it != collapseIndex.end()) {
                    LoggerEntry& existing = _state.filteredLogs[it->second];
                    existing.duplicateCount++;
                    existing.timeShort = FormatShortTime(log.time);
                    existing.timeFull = FormatFullTime(log.time);
                    continue;
                }
                collapseIndex.emplace(key, _state.filteredLogs.size());
            }

            LoggerEntry entry{};
            entry.id = ComputeEntryId(log, i, _state.settings.collapseDuplicates);
            entry.level = log.level;
            entry.timeShort = FormatShortTime(log.time);
            entry.timeFull = FormatFullTime(log.time);
            entry.sourceShort = sourceShort;
            entry.sourceFile = log.file;
            entry.line = log.line;
            entry.singleLineMessage = MakeSingleLine(log.message);
            entry.fullMessage = log.message;
            entry.duplicateCount = 1;

            _state.filteredLogs.push_back(std::move(entry));
        }

        // Clear selection if selected entry was filtered out or evicted
        if (_state.selectedEntryId != 0 && FindSelectedEntry() == nullptr) {
            _state.selectedEntryId = 0;
        }
    }

    uint64_t LoggerViewModel::ComputeEntryId(const LogMessage& msg, size_t index, bool collapsed) {
        uint64_t h = 14695981039346656037ULL;
        const int lvl = static_cast<int>(msg.level);
        h = Fnv1aAppend(h, &lvl, sizeof(lvl));
        h = Fnv1aAppend(h, &msg.line, sizeof(msg.line));
        h = Fnv1aAppend(h, msg.file.data(), msg.file.size());
        h = Fnv1aAppend(h, msg.message.data(), msg.message.size());
        if (!collapsed) {
            const auto ns = msg.time.time_since_epoch().count();
            h = Fnv1aAppend(h, &ns, sizeof(ns));
            h = Fnv1aAppend(h, &index, sizeof(index));
        }
        return (h == 0) ? 1ULL : h;
    }

    std::string LoggerViewModel::FormatShortTime(std::chrono::system_clock::time_point tp) {
        const auto msTp = std::chrono::time_point_cast<std::chrono::milliseconds>(tp);
        const auto localTime = std::chrono::zoned_time{ std::chrono::current_zone(), msTp };
        return std::format("{:%H:%M:%S}", localTime);
    }

    std::string LoggerViewModel::FormatFullTime(std::chrono::system_clock::time_point tp) {
        const auto msTp = std::chrono::time_point_cast<std::chrono::milliseconds>(tp);
        const auto localTime = std::chrono::zoned_time{ std::chrono::current_zone(), msTp };
        return std::format("{:%Y-%m-%d %H:%M:%S}", localTime);
    }

    std::string LoggerViewModel::ExtractFileName(const std::string& filePath) {
        if (filePath.empty()) return "";
        const size_t pos = filePath.find_last_of("/\\");
        return (pos == std::string::npos) ? filePath : filePath.substr(pos + 1);
    }

    std::string LoggerViewModel::MakeSingleLine(const std::string& text) {
        std::string out;
        out.reserve(text.size());
        bool prevSpace = false;
        for (char c : text) {
            if (c == '\r') continue;
            if (c == '\n' || c == '\t') {
                if (!prevSpace) {
                    out.push_back(' ');
                    prevSpace = true;
                }
            } else {
                out.push_back(c);
                prevSpace = (c == ' ');
            }
        }
        return out;
    }
}
