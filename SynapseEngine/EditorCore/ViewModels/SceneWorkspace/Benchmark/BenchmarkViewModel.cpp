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

#include "BenchmarkViewModel.h"
#include "Engine/ServiceLocator.h"
#include "Engine/FrameContext.h"
#include "Engine/Profiler/IProfiler.h"
#include "Engine/Profiler/ICpuProfiler.h"
#include "Engine/Profiler/IGpuProfiler.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <print>
#include <unordered_map>

namespace Syn {

    BenchmarkViewModel::BenchmarkViewModel()
        : _frameTimeBuffer(_state.windowSize)
        , _lastRefreshTime(std::chrono::steady_clock::now())
    {
    }

    const BenchmarkState& BenchmarkViewModel::GetState() const {
        return _state;
    }

    void BenchmarkViewModel::SyncWithEngine() {
        auto frameCtx = ServiceLocator::Get<FrameContext>();
        if (!frameCtx) return;

        auto cpuProfiler = ServiceLocator::Get<ICpuProfiler>();
        auto gpuProfiler = ServiceLocator::Get<IGpuProfiler>();

        bool generationChanged = false;
        if (cpuProfiler) {
            const uint64_t gen = cpuProfiler->GetHistory().GetGeneration();
            if (gen != _lastCpuGeneration) {
                _lastCpuGeneration = gen;
                generationChanged = true;
            }
            _state.cpuCapture = cpuProfiler->GetHistory().GetCaptureStatus();
        }
        if (gpuProfiler) {
            const uint64_t gen = gpuProfiler->GetHistory().GetGeneration();
            if (gen != _lastGpuGeneration) {
                _lastGpuGeneration = gen;
                generationChanged = true;
            }
            _state.gpuCapture = gpuProfiler->GetHistory().GetCaptureStatus();
        }

        if (generationChanged) {
            const uint32_t bufCap = (_state.cpuCapture.state == ProfilerCaptureState::Warmup ||
                                     _state.cpuCapture.state == ProfilerCaptureState::Capturing)
                ? _state.cpuCapture.targetFrames
                : _state.windowSize;
            _frameTimeBuffer.SetCapacity(bufCap);
            _state.frameTimeHistory.fill(0.0f);
            _state.frameHistoryOffset = 0;
            _state.frameHistoryCount = 0;
            _forceRefresh = true;
        }

        const float frameTimeMs = std::max(0.0f, frameCtx->deltaTime * 1000.0f);
        if (!_state.isPaused && frameTimeMs > 0.0f) {
            _lastLiveFrameTimeMs = frameTimeMs;
            _state.frameTimeHistory[_state.frameHistoryOffset] = frameTimeMs;
            _state.frameHistoryOffset = (_state.frameHistoryOffset + 1) % BenchmarkState::FRAME_HISTORY_SIZE;
            if (_state.frameHistoryCount < BenchmarkState::FRAME_HISTORY_SIZE) {
                ++_state.frameHistoryCount;
            }

            // Keep _frameTimeBuffer aligned with active capture / rolling window
            const bool isWarmup = (_state.cpuCapture.state == ProfilerCaptureState::Warmup || _state.gpuCapture.state == ProfilerCaptureState::Warmup);
            const bool isFrozenCapture = (_state.cpuCapture.state == ProfilerCaptureState::Completed && _state.gpuCapture.state == ProfilerCaptureState::Completed);
            if (!isWarmup && !isFrozenCapture) {
                _frameTimeBuffer.Push(static_cast<double>(frameTimeMs));
            }
        }

        const auto now = std::chrono::steady_clock::now();
        const float elapsedSec = std::chrono::duration<float>(now - _lastRefreshTime).count();

        const bool captureFinished =
            (_state.cpuCapture.state == ProfilerCaptureState::Completed && _cachedCpuSnapshot.capture.state != ProfilerCaptureState::Completed) ||
            (_state.gpuCapture.state == ProfilerCaptureState::Completed && _cachedGpuSnapshot.capture.state != ProfilerCaptureState::Completed);

        const bool shouldRefresh = _forceRefresh || captureFinished ||
            (!_state.isPaused && elapsedSec >= _state.refreshIntervalSec);

        if (shouldRefresh) {
            _lastRefreshTime = now;
            _forceRefresh = false;
            RefreshSnapshotFromEngine();
        }
    }

    void BenchmarkViewModel::RefreshSnapshotFromEngine() {
        auto frameCtx = ServiceLocator::Get<FrameContext>();
        auto cpuProfiler = ServiceLocator::Get<ICpuProfiler>();
        auto gpuProfiler = ServiceLocator::Get<IGpuProfiler>();

        const uint32_t prevFrame = frameCtx
            ? ((frameCtx->currentFrameIndex + frameCtx->framesInFlight - 1) % frameCtx->framesInFlight)
            : 0;

        _state.frameTimeStats = _frameTimeBuffer.ComputeStats();
        _state.currentFrameTimeMs = (_lastLiveFrameTimeMs > 0.0f) ? _lastLiveFrameTimeMs : static_cast<float>(_state.frameTimeStats.lastMs);
        _state.currentFps = (_state.currentFrameTimeMs > 0.0001f)
            ? (1000.0f / _state.currentFrameTimeMs)
            : 0.0f;
        _state.averageFps = (_state.frameTimeStats.meanMs > 0.0001)
            ? static_cast<float>(1000.0 / _state.frameTimeStats.meanMs)
            : 0.0f;

        if (cpuProfiler) {
            _cachedCpuSnapshot = cpuProfiler->BuildStatsSnapshot();
            _cachedLiveCpuTimings = cpuProfiler->GetTimings(prevFrame);
            _state.cpuCapture = _cachedCpuSnapshot.capture;
            _state.cpuRecordedFrames = _cachedCpuSnapshot.recordedFrames;
            _state.cpuWindowCapacity = _cachedCpuSnapshot.windowCapacity;
            _state.cpuTotalStats = _cachedCpuSnapshot.totalStats;
        }

        if (gpuProfiler) {
            _cachedGpuSnapshot = gpuProfiler->BuildStatsSnapshot();
            _cachedLiveGpuTimings = gpuProfiler->GetTimings(prevFrame);
            _state.gpuCapture = _cachedGpuSnapshot.capture;
            _state.gpuRecordedFrames = _cachedGpuSnapshot.recordedFrames;
            _state.gpuWindowCapacity = _cachedGpuSnapshot.windowCapacity;
            _state.gpuTotalStats = _cachedGpuSnapshot.totalStats;
        }

        RebuildProcessedViews();
    }

    void BenchmarkViewModel::RebuildProcessedViews() {
        ProcessSnapshot(_cachedCpuSnapshot, _cachedLiveCpuTimings, true, _state.cpuTimings, _state.totalCpuTimeMs);
        ProcessSnapshot(_cachedGpuSnapshot, _cachedLiveGpuTimings, false, _state.gpuTimings, _state.totalGpuTimeMs);
    }

    void BenchmarkViewModel::ProcessSnapshot(
        const ProfilerStatsSnapshot& snapshot,
        const std::vector<GroupTiming>& liveFrameTimings,
        bool parsePhases,
        std::vector<UiProfilerGroup>& outGroups,
        float& outDisplayTotalMs) const
    {
        outGroups.clear();

        const bool useStats = (_state.viewMode == ProfilerViewMode::Statistics);

        // Build fast lookup for live single-frame times (never frozen by completed captures!)
        std::unordered_map<std::string, float> liveGroupTotals;
        std::unordered_map<std::string, float> liveEntryTimes;
        float liveGlobalTotal = 0.0f;
        for (const auto& lg : liveFrameTimings) {
            liveGlobalTotal += lg.totalTimeMs;
            liveGroupTotals[lg.name] = lg.totalTimeMs;
            for (const auto& le : lg.entries) {
                liveEntryTimes[lg.name + '\x1f' + le.name] = le.timeMs;
            }
        }

        outDisplayTotalMs = useStats
            ? static_cast<float>(snapshot.totalStats.meanMs)
            : (liveFrameTimings.empty() ? static_cast<float>(snapshot.totalStats.lastMs) : liveGlobalTotal);

        auto matchesSearchText = [&](const std::string& haystack) -> bool {
            if (_state.filters.searchQuery.empty()) return true;
            return std::search(
                haystack.begin(), haystack.end(),
                _state.filters.searchQuery.begin(), _state.filters.searchQuery.end(),
                [](char a, char b) {
                    return std::tolower(static_cast<unsigned char>(a)) == std::tolower(static_cast<unsigned char>(b));
                }
            ) != haystack.end();
        };

        // In SingleFrame mode with empty history (e.g. right after Reset or during Warmup), fall back to live groups
        const bool buildFromLive = (!useStats && snapshot.groups.empty() && !liveFrameTimings.empty());

        auto appendGroup = [&](const std::string& groupName, const TimingStats& groupStats, float groupDisplayMs, auto&& iterateEntries) {
            UiProfilerGroup uiGroup;
            uiGroup.name = groupName;
            uiGroup.stats = groupStats;
            uiGroup.totalTimeMs = groupDisplayMs;

            std::vector<std::string> phaseOrder;
            std::unordered_map<std::string, UiProfilerPhase> phaseMap;

            iterateEntries([&](const std::string& rawName, const TimingStats& entryStats, float entryDisplayMs) {
                std::string entryName = rawName;
                std::string phaseName;

                if (parsePhases) {
                    const size_t bStart = entryName.find('[');
                    const size_t bEnd = entryName.find(']');
                    if (bStart != std::string::npos && bEnd != std::string::npos && bEnd > bStart) {
                        phaseName = entryName.substr(bStart + 1, bEnd - bStart - 1);
                        entryName = entryName.substr(0, bStart);
                        const size_t lastNonSpace = entryName.find_last_not_of(" \n\r\t");
                        if (lastNonSpace != std::string::npos) {
                            entryName.erase(lastNonSpace + 1);
                        }
                    } else {
                        const std::vector<std::string> knownPhases = {
                            SystemPhaseNames::Update,
                            SystemPhaseNames::UploadGPU,
                            SystemPhaseNames::UploadSparseMap,
                            SystemPhaseNames::FinishResetState,
                            SystemPhaseNames::Finish
                        };

                        for (const auto& known : knownPhases) {
                            const size_t pos = entryName.find(known);
                            if (pos != std::string::npos) {
                                phaseName = entryName.substr(pos);
                                entryName = entryName.substr(0, pos);
                                const size_t lastNonSpace = entryName.find_last_not_of(" \n\r\t");
                                if (lastNonSpace != std::string::npos) {
                                    entryName.erase(lastNonSpace + 1);
                                }
                                break;
                            }
                        }
                    }
                }

                if (!matchesSearchText(groupName + " " + entryName + " " + phaseName)) {
                    return;
                }

                if (parsePhases) {
                    if (!_state.filters.showUpdate && phaseName.find(SystemPhaseNames::Update) != std::string::npos) return;
                    if (!_state.filters.showUploadGPU && phaseName.find(SystemPhaseNames::UploadGPU) != std::string::npos) return;
                    if (!_state.filters.showFinish && phaseName.find(SystemPhaseNames::Finish) != std::string::npos) return;
                }

                if (phaseMap.find(phaseName) == phaseMap.end()) {
                    phaseOrder.push_back(phaseName);
                    phaseMap[phaseName].name = phaseName;
                }

                UiProfilerPhase& phase = phaseMap[phaseName];
                phase.entries.push_back(UiProfilerEntry{
                    entryName,
                    entryDisplayMs,
                    entryStats
                });
                phase.totalTimeMs += entryDisplayMs;
                phase.stats.sampleCount = std::max(phase.stats.sampleCount, entryStats.sampleCount);
                phase.stats.lastMs += entryStats.lastMs;
                phase.stats.meanMs += entryStats.meanMs;
                phase.stats.p50Ms += entryStats.p50Ms;
                phase.stats.p80Ms += entryStats.p80Ms;
                phase.stats.p95Ms += entryStats.p95Ms;
                phase.stats.p99Ms += entryStats.p99Ms;
                phase.stats.maxMs += entryStats.maxMs;
                phase.stats.minMs += entryStats.minMs;
                phase.stats.stdDevMs = std::hypot(phase.stats.stdDevMs, entryStats.stdDevMs);
            });

            for (const auto& pName : phaseOrder) {
                auto& phase = phaseMap[pName];
                if (_state.sortMode == ProfilerSortMode::DurationDesc) {
                    std::sort(phase.entries.begin(), phase.entries.end(), [](const auto& a, const auto& b) {
                        return a.timeMs > b.timeMs;
                    });
                } else if (_state.sortMode == ProfilerSortMode::DurationAsc) {
                    std::sort(phase.entries.begin(), phase.entries.end(), [](const auto& a, const auto& b) {
                        return a.timeMs < b.timeMs;
                    });
                } else if (_state.sortMode == ProfilerSortMode::NameAsc) {
                    std::sort(phase.entries.begin(), phase.entries.end(), [](const auto& a, const auto& b) {
                        return a.name < b.name;
                    });
                } else if (_state.sortMode == ProfilerSortMode::NameDesc) {
                    std::sort(phase.entries.begin(), phase.entries.end(), [](const auto& a, const auto& b) {
                        return a.name > b.name;
                    });
                }
                uiGroup.phases.push_back(std::move(phase));
            }

            if (parsePhases && _state.sortMode == ProfilerSortMode::ExecutionOrder) {
                std::sort(uiGroup.phases.begin(), uiGroup.phases.end(), [](const auto& a, const auto& b) {
                    auto getWeight = [](const std::string& n) {
                        if (n.find(SystemPhaseNames::Update) != std::string::npos) return 1;
                        if (n.find(SystemPhaseNames::UploadGPU) != std::string::npos) return 2;
                        if (n.find(SystemPhaseNames::Finish) != std::string::npos) return 3;
                        return 4;
                    };
                    return getWeight(a.name) < getWeight(b.name);
                });
            }

            if (!uiGroup.phases.empty()) {
                if (!_state.filters.searchQuery.empty() || (parsePhases && (!_state.filters.showUpdate || !_state.filters.showUploadGPU || !_state.filters.showFinish))) {
                    float filteredTotal = 0.0f;
                    for (const auto& p : uiGroup.phases) {
                        filteredTotal += p.totalTimeMs;
                    }
                    uiGroup.totalTimeMs = filteredTotal;
                }
                outGroups.push_back(std::move(uiGroup));
            }
        };

        if (buildFromLive) {
            for (const auto& lg : liveFrameTimings) {
                TimingStats gs;
                gs.sampleCount = 1;
                gs.lastMs = lg.totalTimeMs;
                gs.meanMs = lg.totalTimeMs;
                gs.minMs = lg.totalTimeMs;
                gs.maxMs = lg.totalTimeMs;
                gs.p50Ms = gs.p80Ms = gs.p95Ms = gs.p99Ms = lg.totalTimeMs;

                appendGroup(lg.name, gs, lg.totalTimeMs, [&](auto&& emit) {
                    for (const auto& le : lg.entries) {
                        TimingStats es;
                        es.sampleCount = 1;
                        es.lastMs = le.timeMs;
                        es.meanMs = le.timeMs;
                        es.minMs = le.timeMs;
                        es.maxMs = le.timeMs;
                        es.p50Ms = es.p80Ms = es.p95Ms = es.p99Ms = le.timeMs;
                        emit(le.name, es, le.timeMs);
                    }
                });
            }
        } else {
            for (const auto& rawGroup : snapshot.groups) {
                float groupDisplay = static_cast<float>(rawGroup.stats.meanMs);
                TimingStats groupStats = rawGroup.stats;
                if (!useStats) {
                    auto liveIt = liveGroupTotals.find(rawGroup.name);
                    groupDisplay = (liveIt != liveGroupTotals.end()) ? liveIt->second : static_cast<float>(rawGroup.stats.lastMs);
                    groupStats.lastMs = groupDisplay;
                }

                appendGroup(rawGroup.name, groupStats, groupDisplay, [&](auto&& emit) {
                    for (const auto& rawEntry : rawGroup.entries) {
                        float entryDisplay = static_cast<float>(rawEntry.stats.meanMs);
                        TimingStats entryStats = rawEntry.stats;
                        if (!useStats) {
                            auto liveIt = liveEntryTimes.find(rawGroup.name + '\x1f' + rawEntry.name);
                            entryDisplay = (liveIt != liveEntryTimes.end()) ? liveIt->second : static_cast<float>(rawEntry.stats.lastMs);
                            entryStats.lastMs = entryDisplay;
                        }
                        emit(rawEntry.name, entryStats, entryDisplay);
                    }
                });
            }
        }

        if (_state.sortMode == ProfilerSortMode::DurationDesc) {
            std::sort(outGroups.begin(), outGroups.end(), [](const auto& a, const auto& b) {
                return a.totalTimeMs > b.totalTimeMs;
            });
        } else if (_state.sortMode == ProfilerSortMode::DurationAsc) {
            std::sort(outGroups.begin(), outGroups.end(), [](const auto& a, const auto& b) {
                return a.totalTimeMs < b.totalTimeMs;
            });
        } else if (_state.sortMode == ProfilerSortMode::NameAsc) {
            std::sort(outGroups.begin(), outGroups.end(), [](const auto& a, const auto& b) {
                return a.name < b.name;
            });
        } else if (_state.sortMode == ProfilerSortMode::NameDesc) {
            std::sort(outGroups.begin(), outGroups.end(), [](const auto& a, const auto& b) {
                return a.name > b.name;
            });
        }
    }

    std::string BenchmarkViewModel::GenerateCsvExport(bool includeBothDomains) const {
        if (!includeBothDomains) {
            const bool isCpu = (_state.activeTab == ProfilerTab::CPU);
            return ProfilerHistory::FormatCsvReport(
                isCpu ? _cachedCpuSnapshot : _cachedGpuSnapshot,
                isCpu ? "CPU" : "GPU",
                true
            );
        }

        std::string csv = ProfilerHistory::FormatCsvReport(_cachedCpuSnapshot, "CPU", true);
        csv += ProfilerHistory::FormatCsvReport(_cachedGpuSnapshot, "GPU", false);
        return csv;
    }

    void BenchmarkViewModel::Dispatch(const BenchmarkIntent& intent) {
        std::visit([this](auto&& arg) {
            using T = std::decay_t<decltype(arg)>;

            if constexpr (std::is_same_v<T, BenchmarkSwitchTabIntent>) {
                _state.activeTab = arg.tab;
                RebuildProcessedViews();
            }
            else if constexpr (std::is_same_v<T, BenchmarkSetViewModeIntent>) {
                _state.viewMode = arg.mode;
                _forceRefresh = true;
                RefreshSnapshotFromEngine();
            }
            else if constexpr (std::is_same_v<T, BenchmarkSetSortModeIntent>) {
                _state.sortMode = arg.sortMode;
                RebuildProcessedViews();
            }
            else if constexpr (std::is_same_v<T, BenchmarkSetRefreshIntervalIntent>) {
                _state.refreshIntervalSec = std::max(0.0f, arg.intervalSec);
                _forceRefresh = true;
            }
            else if constexpr (std::is_same_v<T, BenchmarkTogglePauseIntent>) {
                _state.isPaused = arg.paused;
                if (!_state.isPaused) {
                    _forceRefresh = true;
                    RefreshSnapshotFromEngine();
                }
            }
            else if constexpr (std::is_same_v<T, BenchmarkSetWindowSizeIntent>) {
                _state.windowSize = std::clamp(arg.windowSize, 10u, 1000u);
                _frameTimeBuffer.SetCapacity(_state.windowSize);
                if (auto cpu = ServiceLocator::Get<ICpuProfiler>()) cpu->SetHistoryWindowSize(_state.windowSize);
                if (auto gpu = ServiceLocator::Get<IGpuProfiler>()) gpu->SetHistoryWindowSize(_state.windowSize);
                _forceRefresh = true;
                RefreshSnapshotFromEngine();
            }
            else if constexpr (std::is_same_v<T, BenchmarkSetCaptureConfigIntent>) {
                _state.captureWarmupFrames = std::min(arg.warmupFrames, 500u);
                _state.captureTargetFrames = std::clamp(arg.targetFrames, 10u, 1000u);
            }
            else if constexpr (std::is_same_v<T, BenchmarkStartCaptureIntent>) {
                _state.isPaused = false;
                _state.viewMode = ProfilerViewMode::Statistics;
                _frameTimeBuffer.SetCapacity(_state.captureTargetFrames);
                if (auto cpu = ServiceLocator::Get<ICpuProfiler>()) cpu->StartCapture(_state.captureWarmupFrames, _state.captureTargetFrames);
                if (auto gpu = ServiceLocator::Get<IGpuProfiler>()) gpu->StartCapture(_state.captureWarmupFrames, _state.captureTargetFrames);
                _forceRefresh = true;
                RefreshSnapshotFromEngine();
            }
            else if constexpr (std::is_same_v<T, BenchmarkCancelCaptureIntent>) {
                if (auto cpu = ServiceLocator::Get<ICpuProfiler>()) cpu->CancelCapture();
                if (auto gpu = ServiceLocator::Get<IGpuProfiler>()) gpu->CancelCapture();
                _forceRefresh = true;
                RefreshSnapshotFromEngine();
            }
            else if constexpr (std::is_same_v<T, BenchmarkResetStatsIntent>) {
                _frameTimeBuffer.SetCapacity(_state.windowSize);
                _state.frameTimeHistory.fill(0.0f);
                _state.frameHistoryOffset = 0;
                _state.frameHistoryCount = 0;
                if (auto cpu = ServiceLocator::Get<ICpuProfiler>()) cpu->ResetHistory();
                if (auto gpu = ServiceLocator::Get<IGpuProfiler>()) gpu->ResetHistory();
                _forceRefresh = true;
                RefreshSnapshotFromEngine();
            }
            else if constexpr (std::is_same_v<T, BenchmarkPrintTerminalReportIntent>) {
                std::string report;
                if (auto cpu = ServiceLocator::Get<ICpuProfiler>()) report += cpu->GenerateStatsReport("CPU") + "\n";
                if (auto gpu = ServiceLocator::Get<IGpuProfiler>()) report += gpu->GenerateStatsReport("GPU") + "\n";
                if (!report.empty()) {
                    std::println("{}", report);
                }
            }
            else if constexpr (std::is_same_v<T, BenchmarkSetSearchQueryIntent>) {
                _state.filters.searchQuery = arg.query;
                RebuildProcessedViews();
            }
            else if constexpr (std::is_same_v<T, BenchmarkTogglePhaseFilterIntent>) {
                if (arg.phase == SystemPhaseNames::Update) _state.filters.showUpdate = arg.isVisible;
                else if (arg.phase == SystemPhaseNames::UploadGPU) _state.filters.showUploadGPU = arg.isVisible;
                else if (arg.phase == SystemPhaseNames::Finish) _state.filters.showFinish = arg.isVisible;
                RebuildProcessedViews();
            }
        }, intent);
    }
}
