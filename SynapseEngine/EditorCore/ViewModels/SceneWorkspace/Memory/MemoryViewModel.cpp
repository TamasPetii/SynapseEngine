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

#include "MemoryViewModel.h"
#include "Engine/ServiceLocator.h"
#include "Engine/Memory/IMemoryProfiler.h"

#include <algorithm>
#include <cctype>
#include <format>
#include <sstream>

namespace Syn
{
    namespace
    {
        std::string ToLowerStr(const std::string& input) {
            std::string out = input;
            std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) {
                return static_cast<char>(std::tolower(c));
            });
            return out;
        }

        bool MatchesQuery(const std::string& text, const std::string& lowerQuery) {
            if (lowerQuery.empty()) return true;
            return ToLowerStr(text).find(lowerQuery) != std::string::npos;
        }

        double BytesToMiB(uint64_t bytes) {
            return static_cast<double>(bytes) / (1024.0 * 1024.0);
        }

        std::string EscapeCsv(const std::string& s) {
            if (s.find_first_of(",\"\n\r") == std::string::npos) return s;
            std::string out = "\"";
            for (char c : s) {
                if (c == '"') out += "\"\"";
                else out += c;
            }
            out += "\"";
            return out;
        }
    }

    MemoryViewModel::MemoryViewModel() {
        _lastRefreshTime = std::chrono::steady_clock::now() - std::chrono::seconds(10);
    }

    const MemoryState& MemoryViewModel::GetState() const {
        return _state;
    }

    void MemoryViewModel::SyncWithEngine() {
        if (_state.isPaused && !_forceRefresh) {
            return;
        }

        const auto now = std::chrono::steady_clock::now();
        const float elapsedSec = std::chrono::duration<float>(now - _lastRefreshTime).count();

        if (_forceRefresh || elapsedSec >= _state.refreshIntervalSec) {
            _lastRefreshTime = now;
            _forceRefresh = false;
            RefreshSnapshotFromEngine();
            RebuildProcessedViews();
        }
    }

    void MemoryViewModel::RefreshSnapshotFromEngine() {
        auto* memProfiler = ServiceLocator::Get<IMemoryProfiler>();
        if (!memProfiler) {
            return;
        }

        _cachedSnapshot = memProfiler->CaptureSnapshot();
        _state.summary = _cachedSnapshot.summary;

        const uint64_t gpuSampleBytes = (_state.summary.vramUsageBytes > 0)
            ? _state.summary.vramUsageBytes
            : _state.summary.vmaAllocatedBytes;
        const uint64_t cpuSampleBytes = (_state.summary.processWorkingSetBytes > 0)
            ? _state.summary.processWorkingSetBytes
            : _state.summary.trackedCpuTotalBytes;

        _state.gpuVramHistoryMB[_state.historyOffset] = static_cast<float>(BytesToMiB(gpuSampleBytes));
        _state.cpuRamHistoryMB[_state.historyOffset]  = static_cast<float>(BytesToMiB(cpuSampleBytes));
        _state.historyOffset = (_state.historyOffset + 1) % MemoryState::HISTORY_SIZE;
        if (_state.historyCount < MemoryState::HISTORY_SIZE) {
            _state.historyCount++;
        }
    }

    void MemoryViewModel::RebuildProcessedViews() {
        ProcessGroups(_cachedSnapshot.cpuGroups, _state.cpuGroups);
        ProcessGroups(_cachedSnapshot.gpuGroups, _state.gpuGroups);
    }

    void MemoryViewModel::ProcessGroups(
        const std::vector<MemoryBreakdownGroup>& source,
        std::vector<MemoryBreakdownGroup>& out) const
    {
        out.clear();
        const std::string lowerQuery = ToLowerStr(_state.searchQuery);

        auto entryCmp = [this](const MemoryBreakdownEntry& a, const MemoryBreakdownEntry& b) {
            switch (_state.sortMode) {
                case MemorySortMode::SizeAsc:  return a.bytes < b.bytes;
                case MemorySortMode::NameAsc:  return a.name < b.name;
                case MemorySortMode::NameDesc: return a.name > b.name;
                case MemorySortMode::SizeDesc:
                default:                       return a.bytes > b.bytes;
            }
        };

        auto subGroupCmp = [this](const MemoryBreakdownSubGroup& a, const MemoryBreakdownSubGroup& b) {
            switch (_state.sortMode) {
                case MemorySortMode::SizeAsc:  return a.totalBytes < b.totalBytes;
                case MemorySortMode::NameAsc:  return a.name < b.name;
                case MemorySortMode::NameDesc: return a.name > b.name;
                case MemorySortMode::SizeDesc:
                default:                       return a.totalBytes > b.totalBytes;
            }
        };

        auto groupCmp = [this](const MemoryBreakdownGroup& a, const MemoryBreakdownGroup& b) {
            switch (_state.sortMode) {
                case MemorySortMode::SizeAsc:  return a.totalBytes < b.totalBytes;
                case MemorySortMode::NameAsc:  return a.name < b.name;
                case MemorySortMode::NameDesc: return a.name > b.name;
                case MemorySortMode::SizeDesc:
                default:                       return a.totalBytes > b.totalBytes;
            }
        };

        for (const auto& srcGroup : source) {
            const bool groupNameMatches = MatchesQuery(srcGroup.name, lowerQuery);

            MemoryBreakdownGroup dstGroup{};
            dstGroup.name = srcGroup.name;

            for (const auto& srcSub : srcGroup.subGroups) {
                const bool subNameMatches = groupNameMatches || MatchesQuery(srcSub.name, lowerQuery);

                MemoryBreakdownSubGroup dstSub{};
                dstSub.name = srcSub.name;

                for (const auto& srcEntry : srcSub.entries) {
                    if (_state.hideEmptyEntries && srcEntry.bytes == 0) continue;
                    if (!subNameMatches && !MatchesQuery(srcEntry.name, lowerQuery) && !MatchesQuery(srcEntry.detail, lowerQuery)) {
                        continue;
                    }

                    dstSub.entries.push_back(srcEntry);
                    dstSub.totalBytes += srcEntry.bytes;
                    dstSub.auxBytes += srcEntry.auxBytes;
                    dstSub.itemCount += std::max(1u, srcEntry.count);
                }

                if (!dstSub.entries.empty()) {
                    std::stable_sort(dstSub.entries.begin(), dstSub.entries.end(), entryCmp);
                    dstGroup.totalBytes += dstSub.totalBytes;
                    dstGroup.auxBytes += dstSub.auxBytes;
                    dstGroup.itemCount += dstSub.itemCount;
                    dstGroup.subGroups.push_back(std::move(dstSub));
                }
            }

            if (!dstGroup.subGroups.empty()) {
                std::stable_sort(dstGroup.subGroups.begin(), dstGroup.subGroups.end(), subGroupCmp);
                out.push_back(std::move(dstGroup));
            }
        }

        std::stable_sort(out.begin(), out.end(), groupCmp);
    }

    void MemoryViewModel::Dispatch(const MemoryIntent& intent) {
        std::visit([this](auto&& arg) {
            using T = std::decay_t<decltype(arg)>;

            if constexpr (std::is_same_v<T, MemorySwitchTabIntent>) {
                _state.activeTab = arg.tab;
            }
            else if constexpr (std::is_same_v<T, MemorySetSortModeIntent>) {
                _state.sortMode = arg.mode;
                RebuildProcessedViews();
            }
            else if constexpr (std::is_same_v<T, MemoryTogglePauseIntent>) {
                _state.isPaused = arg.paused;
                if (!_state.isPaused) {
                    _forceRefresh = true;
                }
            }
            else if constexpr (std::is_same_v<T, MemoryRefreshNowIntent>) {
                _forceRefresh = true;
            }
            else if constexpr (std::is_same_v<T, MemorySetRefreshIntervalIntent>) {
                _state.refreshIntervalSec = std::clamp(arg.intervalSec, 0.1f, 5.0f);
            }
            else if constexpr (std::is_same_v<T, MemorySetHideEmptyIntent>) {
                _state.hideEmptyEntries = arg.hideEmpty;
                RebuildProcessedViews();
            }
            else if constexpr (std::is_same_v<T, MemorySetSearchQueryIntent>) {
                _state.searchQuery = arg.query;
                RebuildProcessedViews();
            }
        }, intent);
    }

    std::string MemoryViewModel::GenerateCsvExport(bool includeBothDomains) const {
        std::ostringstream oss;
        const auto& s = _state.summary;

        oss << "# SynapseEngine Memory Report\n";
        if (!s.gpuDeviceName.empty()) {
            oss << "# GPU," << EscapeCsv(s.gpuDeviceName) << "\n";
        }
        oss << std::format("# VRAM Usage (MiB),{:.2f},Budget (MiB),{:.2f},Heap (MiB),{:.2f}\n",
            BytesToMiB(s.vramUsageBytes), BytesToMiB(s.vramBudgetBytes), BytesToMiB(s.vramTotalHeapBytes));
        oss << std::format("# VMA Allocated (MiB),{:.2f},Blocks (MiB),{:.2f},Allocs,{},Blocks,{}\n",
            BytesToMiB(s.vmaAllocatedBytes), BytesToMiB(s.vmaBlockBytes), s.vmaAllocationCount, s.vmaBlockCount);
        oss << std::format("# Process WorkingSet (MiB),{:.2f},Private (MiB),{:.2f},Peak (MiB),{:.2f}\n",
            BytesToMiB(s.processWorkingSetBytes), BytesToMiB(s.processPrivateBytes), BytesToMiB(s.processPeakWorkingSetBytes));
        oss << "Domain,Group,SubGroup,Entry,Bytes,MiB,AuxBytes,Count,Detail\n";

        auto writeDomain = [&](const char* domainName, const std::vector<MemoryBreakdownGroup>& groups) {
            for (const auto& g : groups) {
                for (const auto& sg : g.subGroups) {
                    for (const auto& e : sg.entries) {
                        oss << std::format("{},{},{},{},{},{:.4f},{},{},{}\n",
                            domainName,
                            EscapeCsv(g.name),
                            EscapeCsv(sg.name),
                            EscapeCsv(e.name),
                            e.bytes,
                            BytesToMiB(e.bytes),
                            e.auxBytes,
                            e.count,
                            EscapeCsv(e.detail));
                    }
                }
            }
        };

        if (includeBothDomains || _state.activeTab == MemoryTab::GPU) {
            writeDomain("GPU", _cachedSnapshot.gpuGroups);
        }
        if (includeBothDomains || _state.activeTab == MemoryTab::CPU) {
            writeDomain("CPU", _cachedSnapshot.cpuGroups);
        }

        return oss.str();
    }
}
