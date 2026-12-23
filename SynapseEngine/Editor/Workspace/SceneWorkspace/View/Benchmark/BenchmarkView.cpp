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

#include "BenchmarkView.h"
#include "Editor/Widgets/New/UiWidgets.h"
#include <algorithm>
#include <array>
#include <format>

namespace Syn
{
    void BenchmarkView::Draw(BenchmarkViewModel& vm) {
        const BenchmarkState& state = vm.GetState();

        UI::Window({
            .title   = keys.benchmark.window,
            .icon    = UI::Icon::Tachometer,
            .padding = ImVec2(8.0f, 8.0f),
        }, [&] {
            UI::Card({
                .title = keys.benchmark.overview_card,
                .icon  = UI::Icon::ChartLine,
            }, [&] {
                DrawOverviewCard(vm, state);
            });

            UI::Card({
                .title = keys.benchmark.tasks_card,
                .icon  = UI::Icon::Microchip,
            }, [&] {
                static const std::array<UI::SegmentedTabOption<ProfilerTab>, 2> tabOptions{{
                    { ProfilerTab::CPU, keys.benchmark.tab_cpu, UI::Icon::Microchip },
                    { ProfilerTab::GPU, keys.benchmark.tab_gpu, UI::Icon::Desktop   },
                }};

                UI::SegmentedTabs<ProfilerTab>({
                    .id       = keys.benchmark.tasks_card.id,
                    .value    = state.activeTab,
                    .height   = 32.0f,
                    .options  = tabOptions,
                    .onChange = [&](ProfilerTab tab) { vm.Dispatch(BenchmarkSwitchTabIntent{ tab }); },
                });

                UI::Divider();

                const UI::ExpandCommand expandCmd = UI::TreeToolbar({
                    .id          = keys.benchmark.filter_tasks.id,
                    .searchValue = state.filters.searchQuery,
                    .placeholder = keys.benchmark.filter_tasks,
                    .expandTip   = keys.benchmark.expand_groups,
                    .collapseTip = keys.benchmark.collapse_groups,
                    .afterExpand = [&] {
                        if (state.activeTab != ProfilerTab::CPU) return;

                        const bool anyHidden = !state.filters.showUpdate || !state.filters.showUploadGPU || !state.filters.showFinish;
                        UI::IconButton({
                            .id      = keys.benchmark.filter_phases_tip.id,
                            .icon    = UI::Icon::Filter,
                            .tooltip = keys.benchmark.filter_phases_tip,
                            .active  = anyHidden,
                            .onClick = [&] { UI::OpenPopup(keys.benchmark.filter_phases_tip.id); },
                        });

                        UI::Popup({
                            .id      = keys.benchmark.filter_phases_tip.id,
                            .padding = ImVec2(10.0f, 8.0f),
                        }, [&] {
                            UI::Text({
                                .text = keys.benchmark.filter_phases_tip,
                                .tone = UI::TextTone::Muted,
                            });
                            UI::Divider();

                            UI::Checkbox({
                                .label    = keys.benchmark.phase_update,
                                .value    = state.filters.showUpdate,
                                .onChange = [&](bool v) { vm.Dispatch(BenchmarkTogglePhaseFilterIntent{ SystemPhaseNames::Update, v }); },
                            });

                            UI::Checkbox({
                                .label    = keys.benchmark.phase_upload_gpu,
                                .value    = state.filters.showUploadGPU,
                                .onChange = [&](bool v) { vm.Dispatch(BenchmarkTogglePhaseFilterIntent{ SystemPhaseNames::UploadGPU, v }); },
                            });

                            UI::Checkbox({
                                .label    = keys.benchmark.phase_finish,
                                .value    = state.filters.showFinish,
                                .onChange = [&](bool v) { vm.Dispatch(BenchmarkTogglePhaseFilterIntent{ SystemPhaseNames::Finish, v }); },
                            });
                        });
                    },
                    .onSearch    = [&](std::string query) { vm.Dispatch(BenchmarkSetSearchQueryIntent{ std::move(query) }); },
                });

                const bool isCpu = (state.activeTab == ProfilerTab::CPU);
                const auto& timings = isCpu ? state.cpuTimings : state.gpuTimings;
                const float totalMs = isCpu ? state.totalCpuTimeMs : state.totalGpuTimeMs;
                DrawProfilerTable(vm, timings, totalMs, state, expandCmd);
            });
        });
    }

    void BenchmarkView::DrawOverviewCard(BenchmarkViewModel& vm, const BenchmarkState& state) {
        const bool isStats = (state.viewMode == ProfilerViewMode::Statistics);
        const bool isCpu = (state.activeTab == ProfilerTab::CPU);
        const auto& cap = isCpu ? state.cpuCapture : state.gpuCapture;
        const uint32_t recorded = isCpu ? state.cpuRecordedFrames : state.gpuRecordedFrames;
        const bool isCapturing = (cap.state == ProfilerCaptureState::Warmup || cap.state == ProfilerCaptureState::Capturing);
        const bool isCaptured = (cap.state == ProfilerCaptureState::Completed);

        const float rowH = UI::FrameHeight();
        const float iconBtnW = rowH + 2.0f;

        UI::Toolbar({
            .id          = keys.benchmark.overview_card.id,
            .itemSpacing = 4.0f,
        }, [&](UI::ToolbarScope& t) {
            t.Left([&] {
                UI::IconButton({
                    .id      = keys.benchmark.pause_updates.id,
                    .icon    = state.isPaused ? UI::Icon::Play : UI::Icon::Pause,
                    .tooltip = state.isPaused ? keys.benchmark.resume_updates : keys.benchmark.pause_updates,
                    .active  = state.isPaused,
                    .width   = iconBtnW,
                    .height  = rowH,
                    .onClick = [&] { vm.Dispatch(BenchmarkTogglePauseIntent{ !state.isPaused }); },
                });

                t.NextItem();

                UI::IconButton({
                    .id      = keys.benchmark.reset_stats.id,
                    .icon    = UI::Icon::Sync,
                    .tooltip = keys.benchmark.reset_stats,
                    .width   = iconBtnW,
                    .height  = rowH,
                    .onClick = [&] { vm.Dispatch(BenchmarkResetStatsIntent{}); },
                });

                t.NextItem();

                if (isCapturing) {
                    const UI::UiText capLabel = (cap.state == ProfilerCaptureState::Warmup)
                        ? UI::Fmt(keys.benchmark.warmup_fmt, cap.currentWarmup, cap.warmupFrames)
                        : UI::Fmt(keys.benchmark.capturing_fmt, cap.capturedFrames, cap.targetFrames);

                    UI::Button({
                        .label   = capLabel,
                        .id      = keys.benchmark.capturing_fmt.id,
                        .icon    = UI::Icon::Stop,
                        .primary = true,
                        .height  = rowH,
                        .onClick = [&] { vm.Dispatch(BenchmarkCancelCaptureIntent{}); },
                    });
                } else {
                    const UI::UiText capLabel = isCaptured
                        ? UI::Fmt(keys.benchmark.captured_fmt, recorded)
                        : UI::Fmt(keys.benchmark.capture_fmt, state.captureTargetFrames);

                    const UI::UiText capTooltip = isCaptured
                        ? UI::Fmt(keys.benchmark.capture_frozen_tip_fmt, recorded)
                        : UI::Fmt(keys.benchmark.capture_run_tip_fmt, state.captureWarmupFrames, state.captureTargetFrames);

                    UI::Button({
                        .label   = capLabel,
                        .id      = keys.benchmark.capture_fmt.id,
                        .icon    = isCaptured ? UI::Icon::Check : UI::Icon::None,
                        .tooltip = capTooltip,
                        .primary = isCaptured,
                        .height  = rowH,
                        .onClick = [&] { vm.Dispatch(BenchmarkStartCaptureIntent{}); },
                    });
                }
            });

            t.Right([&] {
                UI::TimedCopyButton({
                    .id      = keys.benchmark.copy_all_tip.id,
                    .tooltip = keys.benchmark.copy_all_tip,
                    .height  = rowH,
                    .onCopy  = [&] { return vm.GenerateCsvExport(true); },
                });

                t.NextItem();

                UI::IconButton({
                    .id      = keys.benchmark.settings_tip.id,
                    .icon    = UI::Icon::Cog,
                    .tooltip = keys.benchmark.settings_tip,
                    .width   = iconBtnW,
                    .height  = rowH,
                    .onClick = [&] { UI::OpenPopup(keys.benchmark.settings_tip.id); },
                });

                DrawSettingsPopup(vm, state);
            });
        });

        UI::Space();

        const float displayFps = isStats ? state.averageFps : state.currentFps;
        const double displayFrameMs = isStats ? state.frameTimeStats.meanMs : static_cast<double>(state.currentFrameTimeMs);

        UI::FrameTimeGraph({
            .id      = keys.benchmark.overview_card.id,
            .history = state.frameTimeHistory,
            .offset  = state.frameHistoryOffset,
            .count   = state.frameHistoryCount,
            .overlay = UI::Raw(std::format("{:.1f} FPS  |  {:.2f} ms", displayFps, displayFrameMs)),
            .height  = 92.0f,
        });

        UI::Space();

        UI::MetricStrip(keys.benchmark.overview_card.id, {
            {
                .icon    = UI::Icon::Microchip,
                .label   = keys.benchmark.cpu_label,
                .value   = UI::Raw(UI::FormatMs(state.totalCpuTimeMs)),
                .onHover = [&] {
                    if (state.cpuTotalStats.sampleCount == 0) return;
                    const bool cpuCaptured = (state.cpuCapture.state == ProfilerCaptureState::Completed);
                    DrawTimingTooltip(keys.benchmark.total_cpu_title, {}, state.cpuTotalStats, state.frameTimeStats.meanMs, state.cpuWindowCapacity, cpuCaptured);
                },
            },
            {
                .icon    = UI::Icon::Desktop,
                .label   = keys.benchmark.gpu_label,
                .value   = UI::Raw(UI::FormatMs(state.totalGpuTimeMs)),
                .onHover = [&] {
                    if (state.gpuTotalStats.sampleCount == 0) return;
                    const bool gpuCaptured = (state.gpuCapture.state == ProfilerCaptureState::Completed);
                    DrawTimingTooltip(keys.benchmark.total_gpu_title, {}, state.gpuTotalStats, state.frameTimeStats.meanMs, state.gpuWindowCapacity, gpuCaptured);
                },
            },
        });
    }

    void BenchmarkView::DrawSettingsPopup(BenchmarkViewModel& vm, const BenchmarkState& state) {

        static const std::array<UI::SegmentedTabOption<ProfilerViewMode>, 2> modeOptions{{
            { ProfilerViewMode::SingleFrame, keys.benchmark.settings.single_frame },
            { ProfilerViewMode::Statistics,  keys.benchmark.settings.statistics   },
        }};

        static const std::array<UI::SelectOption<float>, 6> refreshOptions{{
            { 0.0f,  keys.benchmark.settings.every_frame },
            { 0.1f,  UI::Raw("0.10 s") },
            { 0.25f, UI::Raw("0.25 s") },
            { 0.5f,  UI::Raw("0.50 s") },
            { 1.0f,  UI::Raw("1.00 s") },
            { 2.0f,  UI::Raw("2.00 s") },
        }};

        UI::Popup({
            .id    = keys.benchmark.settings_tip.id,
            .width = 260.0f,
        }, [&] {
            UI::SectionHeader(keys.benchmark.settings.display_mode);

            UI::SegmentedTabs<ProfilerViewMode>({
                .id       = keys.benchmark.settings.display_mode.id,
                .value    = state.viewMode,
                .height   = 28.0f,
                .options  = modeOptions,
                .onChange = [&](ProfilerViewMode mode) { vm.Dispatch(BenchmarkSetViewModeIntent{ mode }); },
            });

            UI::Space();
            UI::SectionHeader(keys.benchmark.settings.refresh_rate);

            UI::Select<float>({
                .id       = keys.benchmark.settings.refresh_rate.id,
                .value    = state.refreshIntervalSec,
                .options  = refreshOptions,
                .onChange = [&](float interval) { vm.Dispatch(BenchmarkSetRefreshIntervalIntent{ interval }); },
            });

            UI::Space();
            UI::SectionHeader(keys.benchmark.settings.stats_window);

            if (!_editingWindowSlider) _pendingWindowSize = static_cast<int>(state.windowSize);

            UI::SliderInt({
                .id            = keys.benchmark.settings.stats_window.id,
                .value         = _pendingWindowSize,
                .min           = 10,
                .max           = 1000,
                .format        = "%d frames",
                .onChange      = [&](int v) { _pendingWindowSize = v; },
                .onActivated   = [&] { _editingWindowSlider = true; },
                .onDeactivated = [&](int v) {
                    _editingWindowSlider = false;
                    vm.Dispatch(BenchmarkSetWindowSizeIntent{ static_cast<uint32_t>(std::clamp(v, 10, 1000)) });
                },
            });

            UI::Space();
            UI::SectionHeader(keys.benchmark.settings.research_capture);

            UI::Text({
                .text = keys.benchmark.settings.warmup_frames,
                .tone = UI::TextTone::Secondary,
            });
            UI::SliderInt({
                .id       = keys.benchmark.settings.warmup_frames.id,
                .value    = static_cast<int>(state.captureWarmupFrames),
                .min      = 0,
                .max      = 500,
                .format   = "%d",
                .onChange = [&](int warmup) {
                    vm.Dispatch(BenchmarkSetCaptureConfigIntent{ static_cast<uint32_t>(std::clamp(warmup, 0, 500)), state.captureTargetFrames });
                },
            });

            UI::Space();

            UI::Text({
                .text = keys.benchmark.settings.measured_frames,
                .tone = UI::TextTone::Secondary,
            });
            UI::SliderInt({
                .id       = keys.benchmark.settings.measured_frames.id,
                .value    = static_cast<int>(state.captureTargetFrames),
                .min      = 10,
                .max      = 1000,
                .format   = "%d",
                .onChange = [&](int target) {
                    vm.Dispatch(BenchmarkSetCaptureConfigIntent{ state.captureWarmupFrames, static_cast<uint32_t>(std::clamp(target, 10, 1000)) });
                },
            });

            UI::Space();
            UI::SectionHeader(keys.benchmark.settings.terminal_export);

            UI::Button({
                .label     = keys.benchmark.settings.print_terminal,
                .icon      = UI::Icon::Terminal,
                .fullWidth = true,
                .height    = 28.0f,
                .onClick   = [&] { vm.Dispatch(BenchmarkPrintTerminalReportIntent{}); },
            });

            UI::Button({
                .label     = keys.benchmark.settings.copy_active_csv,
                .icon      = UI::Icon::Copy,
                .fullWidth = true,
                .height    = 28.0f,
                .onClick   = [&] { UI::CopyToClipboard(vm.GenerateCsvExport(false), keys.benchmark.copy_all_tip.id); },
            });
        });
    }

    void BenchmarkView::DrawProfilerTable(BenchmarkViewModel& vm, const std::vector<UiProfilerGroup>& timings, float totalTime, const BenchmarkState& state, UI::ExpandCommand expandCmd) {
        const bool isCpu = (state.activeTab == ProfilerTab::CPU);
        const auto& cap = isCpu ? state.cpuCapture : state.gpuCapture;
        const bool isCaptured = (cap.state == ProfilerCaptureState::Completed);
        const uint32_t windowCap = isCpu ? state.cpuWindowCapacity : state.gpuWindowCapacity;

        const UI::UiText timeColLabel = (state.viewMode == ProfilerViewMode::Statistics) ? keys.benchmark.col_mean_ms : keys.benchmark.col_time_ms;

        auto makeMetricCells = [&](float timeMs, bool isPrimary) -> std::array<UI::TableCell, 2> {
            const double pct = (totalTime > 0.0001f) ? ((static_cast<double>(timeMs) / static_cast<double>(totalTime)) * 100.0) : 0.0;
            return {{
                {
                    .text = std::format("{:.3f}", timeMs),
                    .mono = true,
                    .tone = isPrimary ? UI::TextTone::Primary : UI::TextTone::Secondary,
                },
                {
                    .text = std::format("{:.1f}%", pct),
                    .mono = true,
                    .tone = UI::TextTone::Muted,
                },
            }};
        };

        UI::TreeTable({
            .id           = isCpu ? "benchmark.cpu" : "benchmark.gpu",
            .columns      = {
                {
                    .id      = 0,
                    .label   = keys.benchmark.col_pass,
                    .width   = 1.0f,
                    .stretch = true,
                },
                {
                    .id         = 1,
                    .label      = timeColLabel,
                    .width      = 96.0f,
                    .preferDesc = true,
                },
                {
                    .id         = 2,
                    .label      = keys.benchmark.col_cost_pct,
                    .width      = 80.0f,
                    .preferDesc = true,
                },
            },
            .emptyText    = keys.benchmark.empty_filtered,
            .isEmpty      = timings.empty(),
            .expandCmd    = expandCmd,
            .sortable     = true,
            .sortTristate = true,
            .resizable    = true,
            .autoResizeY  = true,
            .onSort       = [&](int colId, bool ascending, bool cleared) {
                if (cleared) {
                    vm.Dispatch(BenchmarkSetSortModeIntent{ ProfilerSortMode::ExecutionOrder });
                } else if (colId == 0) {
                    vm.Dispatch(BenchmarkSetSortModeIntent{ ascending ? ProfilerSortMode::NameAsc : ProfilerSortMode::NameDesc });
                } else {
                    vm.Dispatch(BenchmarkSetSortModeIntent{ ascending ? ProfilerSortMode::DurationAsc : ProfilerSortMode::DurationDesc });
                }
            },
        }, [&](UI::TreeTableScope& tree) {
            tree.ForEach(timings, [&](const UiProfilerGroup& group) {
                const auto groupCells = makeMetricCells(group.totalTimeMs, true);

                tree.Node({
                    .id          = group.name,
                    .label       = UI::Raw(group.name),
                    .bold        = true,
                    .defaultOpen = true,
                    .hasChildren = !group.phases.empty(),
                    .cells       = groupCells,
                    .onHover     = [&] { DrawTimingTooltip(UI::Raw(group.name), keys.benchmark.group_summary, group.stats, totalTime, windowCap, isCaptured); },
                }, [&] {
                    tree.ForEach(group.phases, [&](const UiProfilerPhase& phase) {
                        auto drawEntries = [&] {
                            tree.ForEach(phase.entries, [&](const UiProfilerEntry& entry) {
                                const auto entryCells = makeMetricCells(entry.timeMs, false);
                                tree.Leaf({
                                    .id      = entry.name,
                                    .label   = UI::Raw(entry.name),
                                    .cells   = entryCells,
                                    .onHover = [&] { DrawTimingTooltip(UI::Raw(entry.name), UI::Raw(group.name), entry.stats, totalTime, windowCap, isCaptured); },
                                });
                            });
                        };

                        if (phase.name.empty()) {
                            drawEntries();
                        } else {
                            const auto phaseCells = makeMetricCells(phase.totalTimeMs, false);
                            tree.Node({
                                .id          = phase.name,
                                .label       = UI::Raw(phase.name),
                                .defaultOpen = true,
                                .hasChildren = !phase.entries.empty(),
                                .cells       = phaseCells,
                                .onHover     = [&] { DrawTimingTooltip(UI::Raw(phase.name), UI::Raw(group.name), phase.stats, totalTime, windowCap, isCaptured); },
                            }, drawEntries);
                        }
                    });
                });
            });
        });
    }

    void BenchmarkView::DrawTimingTooltip(const UI::UiText& title, const UI::UiText& subtitle, const TimingStats& stats, double totalRefMs, uint32_t windowCapacity, bool isCaptured) {
        const double pct = (totalRefMs > 0.0001) ? ((stats.meanMs / totalRefMs) * 100.0) : 0.0;

        UI::InfoTooltip({
            .title    = title,
            .subtitle = subtitle,
        }, [&](UI::TooltipScope& tip) {
            tip.FourColumnSection([&](UI::TooltipTable& tbl) {
                tbl.PairRow({
                    .leftLabel  = keys.benchmark.tooltip.last,
                    .leftValue  = UI::Raw(UI::FormatMs(stats.lastMs)),
                    .rightLabel = keys.benchmark.tooltip.p50,
                    .rightValue = UI::Raw(UI::FormatMs(stats.p50Ms)),
                });

                tbl.PairRow({
                    .leftLabel  = keys.benchmark.tooltip.mean,
                    .leftValue  = UI::Raw(UI::FormatMs(stats.meanMs)),
                    .rightLabel = keys.benchmark.tooltip.p80,
                    .rightValue = UI::Raw(UI::FormatMs(stats.p80Ms)),
                });

                tbl.PairRow({
                    .leftLabel  = keys.benchmark.tooltip.stddev,
                    .leftValue  = UI::Raw(UI::FormatMs(stats.stdDevMs)),
                    .rightLabel = keys.benchmark.tooltip.p95,
                    .rightValue = UI::Raw(UI::FormatMs(stats.p95Ms)),
                });

                tbl.PairRow({
                    .leftLabel  = keys.benchmark.tooltip.min_val,
                    .leftValue  = UI::Raw(UI::FormatMs(stats.minMs)),
                    .rightLabel = keys.benchmark.tooltip.p99,
                    .rightValue = UI::Raw(UI::FormatMs(stats.p99Ms)),
                });

                tbl.PairRow({
                    .leftLabel  = keys.benchmark.tooltip.max_val,
                    .leftValue  = UI::Raw(UI::FormatMs(stats.maxMs)),
                    .rightLabel = keys.benchmark.tooltip.pct_tot,
                    .rightValue = UI::Raw(std::format("{:.1f}%", pct)),
                });
            });

            if (windowCapacity > 0) {
                tip.Footer(isCaptured
                    ? UI::Fmt(keys.benchmark.tooltip.captured_frames_fmt, stats.sampleCount, windowCapacity)
                    : UI::Fmt(keys.benchmark.tooltip.window_frames_fmt, stats.sampleCount, windowCapacity));
            } else {
                tip.Footer(UI::Fmt(keys.benchmark.tooltip.samples_frames_fmt, stats.sampleCount));
            }
        });
    }
}
