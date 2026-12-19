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
#include "Editor/Manager/EditorIcons.h"
#include "Editor/Style/EditorTheme.h"
#include "Editor/Style/DrawPrimitives.h"
#include "Editor/Widgets/CardWidget.h"
#include "Editor/Widgets/Controls.h"
#include "Editor/Widgets/ProfilerWidgets.h"
#include "Editor/Widgets/SurfaceWidgets.h"
#include "Editor/Widgets/ToggleWidget.h"
#include <algorithm>
#include <cmath>
#include <format>
#include <imgui.h>

namespace Syn {

    namespace {
        // Unified geometry matching TreeRowWidget (Scene Hierarchy)
        constexpr float kTreeLeftPad     = 4.0f;
        constexpr float kTreeIndentStep  = 18.0f;
        constexpr float kTreeChevronW    = 16.0f;
        constexpr float kTreeRowHeight   = 26.0f;
    }

    void BenchmarkView::Draw(BenchmarkViewModel& vm) {
        const BenchmarkState& state = vm.GetState();

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));

        if (ImGui::Begin(SYN_ICON_TACHOMETER " Performance Profiler")) {
            auto getCardState = [this](const char* name) -> bool& {
                std::string key(name);
                if (_cardStates.find(key) == _cardStates.end()) _cardStates[key] = true;
                return _cardStates[key];
            };

            constexpr const char* CardOverviewTitle = "Performance Overview";
            if (Syn::UI::BeginCard(CardOverviewTitle, SYN_ICON_CHART_LINE, getCardState(CardOverviewTitle))) {
                RenderOverviewCard(vm, state);
            }
            Syn::UI::EndCard();

            constexpr const char* CardTasksTitle = "Task Timings";
            if (Syn::UI::BeginCard(CardTasksTitle, SYN_ICON_MICROCHIP, getCardState(CardTasksTitle))) {
                const float spacing = ImGui::GetStyle().ItemSpacing.x;
                const float halfWidth = (ImGui::GetContentRegionAvail().x - spacing) * 0.5f;

                if (Syn::UI::ToggleButton(SYN_ICON_MICROCHIP " CPU Profiler", state.activeTab == ProfilerTab::CPU, ImVec2(halfWidth, 32.0f))) {
                    vm.Dispatch(BenchmarkSwitchTabIntent{ ProfilerTab::CPU });
                }
                ImGui::SameLine();
                if (Syn::UI::ToggleButton(SYN_ICON_DESKTOP " GPU Profiler", state.activeTab == ProfilerTab::GPU, ImVec2(halfWidth, 32.0f))) {
                    vm.Dispatch(BenchmarkSwitchTabIntent{ ProfilerTab::GPU });
                }

                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();

                TreeExpandCommand expandCmd = TreeExpandCommand::None;
                RenderFilterToolbar(vm, state, expandCmd);

                const bool isCpu = (state.activeTab == ProfilerTab::CPU);
                const auto& timings = isCpu ? state.cpuTimings : state.gpuTimings;
                const float totalMs = isCpu ? state.totalCpuTimeMs : state.totalGpuTimeMs;
                RenderProfilerTable(vm, timings, totalMs, state, expandCmd);
            }
            Syn::UI::EndCard();
        }

        ImGui::End();
        ImGui::PopStyleVar();
    }

    void BenchmarkView::RenderOverviewCard(BenchmarkViewModel& vm, const BenchmarkState& state) {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;

        const bool isStats = (state.viewMode == ProfilerViewMode::Statistics);
        const bool isCpu = (state.activeTab == ProfilerTab::CPU);
        const auto& cap = isCpu ? state.cpuCapture : state.gpuCapture;
        const uint32_t recorded = isCpu ? state.cpuRecordedFrames : state.gpuRecordedFrames;
        const bool isCapturing = (cap.state == ProfilerCaptureState::Warmup || cap.state == ProfilerCaptureState::Capturing);
        const bool isCaptured  = (cap.state == ProfilerCaptureState::Completed);

        // 1. Controls bar at the very top (above the graph)
        const float rowH = ImGui::GetFrameHeight();
        if (Syn::UI::IconButton(
                "##ProfPause",
                state.isPaused ? SYN_ICON_PLAY : SYN_ICON_PAUSE,
                state.isPaused ? "Resume updates" : "Pause updates",
                state.isPaused,
                ImVec2(rowH + 2.0f, rowH)))
        {
            vm.Dispatch(BenchmarkTogglePauseIntent{ !state.isPaused });
        }

        ImGui::SameLine(0.0f, 4.0f);
        if (Syn::UI::IconButton("##ProfReset", SYN_ICON_SYNC, "Reset statistics / resume live window", false, ImVec2(rowH + 2.0f, rowH))) {
            vm.Dispatch(BenchmarkResetStatsIntent{});
        }

        ImGui::SameLine(0.0f, 4.0f);
        if (isCapturing) {
            const std::string capText = (cap.state == ProfilerCaptureState::Warmup)
                ? std::format(SYN_ICON_STOP " Warmup {}/{}##CancelCap", cap.currentWarmup, cap.warmupFrames)
                : std::format(SYN_ICON_STOP " {}/{}##CancelCap", cap.capturedFrames, cap.targetFrames);
            if (Syn::UI::BeveledButton(capText.c_str(), ImVec2(0.0f, rowH), true)) {
                vm.Dispatch(BenchmarkCancelCaptureIntent{});
            }
        } else {
            const std::string capLabel = isCaptured
                ? std::format(SYN_ICON_CHECK " Captured {}##StartCap", recorded)
                : std::format("Capture {}##StartCap", state.captureTargetFrames);
            if (Syn::UI::BeveledButton(capLabel.c_str(), ImVec2(0.0f, rowH), isCaptured)) {
                vm.Dispatch(BenchmarkStartCaptureIntent{});
            }
            if (ImGui::IsItemHovered()) {
                if (isCaptured) {
                    ImGui::SetTooltip("Capture frozen (%u frames). Click to re-capture, or Reset for live rolling window.", recorded);
                } else {
                    ImGui::SetTooltip("Run fixed capture (%u warmup + %u frames)", state.captureWarmupFrames, state.captureTargetFrames);
                }
            }
        }

        const bool showCopied = (ImGui::GetTime() < _copiedFeedbackUntil);
        const char* copyText = showCopied ? (SYN_ICON_CHECK " Copied") : (SYN_ICON_COPY " Copy");
        const char* copyBtnId = showCopied ? (SYN_ICON_CHECK " Copied##CopyCsv") : (SYN_ICON_COPY " Copy##CopyCsv");
        const float copyBtnW = ImGui::CalcTextSize(copyText).x + 20.0f;
        const float gearBtnW = rowH + 2.0f;
        const float rightBlockW = copyBtnW + 4.0f + gearBtnW;
        const float rightStartX = ImGui::GetWindowContentRegionMax().x - rightBlockW;

        if (rightStartX > ImGui::GetCursorPosX() + 4.0f) {
            ImGui::SameLine();
            ImGui::SetCursorPosX(rightStartX);
        } else {
            ImGui::SameLine(0.0f, 4.0f);
        }

        if (Syn::UI::BeveledButton(copyBtnId, ImVec2(copyBtnW, rowH), showCopied)) {
            const std::string csv = vm.GenerateCsvExport(true);
            ImGui::SetClipboardText(csv.c_str());
            _copiedFeedbackUntil = ImGui::GetTime() + 1.8;
        }
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Copy full CPU + GPU statistical summary (CSV)");
        }

        ImGui::SameLine(0.0f, 4.0f);
        if (Syn::UI::IconButton("##ProfSettings", SYN_ICON_COG, "Profiler Settings", false, ImVec2(gearBtnW, rowH))) {
            ImGui::OpenPopup("ProfilerSettingsPopup");
        }

        RenderSettingsPopup(vm, state);

        ImGui::Spacing();

        // 2. Taller, auto-ranged Frame-Time Graph with native-size FPS | ms overlay
        const float displayFps = isStats ? state.averageFps : state.currentFps;
        const double displayFrameMs = isStats ? state.frameTimeStats.meanMs : static_cast<double>(state.currentFrameTimeMs);
        const std::string overlay = std::format("{:.1f} FPS  |  {:.2f} ms", displayFps, displayFrameMs);

        Syn::UI::DrawFrameTimeGraph(
            state.frameTimeHistory.data(),
            BenchmarkState::FRAME_HISTORY_SIZE,
            state.frameHistoryOffset,
            state.frameHistoryCount,
            overlay.c_str(),
            92.0f
        );

        ImGui::Spacing();

        // 3. Symmetrically centered CPU & GPU time summary
        if (ImGui::BeginTable("##CpuGpuSummaryRow", 2, ImGuiTableFlags_SizingStretchSame)) {
            ImGui::TableNextRow();

            ImGui::TableSetColumnIndex(0);
            {
                const std::string cpuVal = std::format("{:.3f} ms", state.totalCpuTimeMs);
                float labelW = 0.0f;
                float valW = 0.0f;
                {
                    Syn::UI::ScopedFont mono(theme.fonts.mono);
                    labelW = ImGui::CalcTextSize(SYN_ICON_MICROCHIP " CPU: ").x;
                    valW = ImGui::CalcTextSize(cpuVal.c_str()).x;
                }
                const float colW = ImGui::GetColumnWidth();
                const float offset = std::max(0.0f, (colW - (labelW + valW)) * 0.5f);
                ImGui::SetCursorPosX(ImGui::GetCursorPosX() + offset);

                ImGui::BeginGroup();
                {
                    Syn::UI::ScopedFont mono(theme.fonts.mono);
                    ImGui::TextColored(p.textSecondary, SYN_ICON_MICROCHIP " CPU: ");
                    ImGui::SameLine(0.0f, 0.0f);
                    ImGui::TextColored(p.textPrimary, "%s", cpuVal.c_str());
                }
                ImGui::EndGroup();
                if (ImGui::IsItemHovered() && state.cpuTotalStats.sampleCount > 0) {
                    const bool cpuCaptured = (state.cpuCapture.state == ProfilerCaptureState::Completed);
                    Syn::UI::DrawTimingStatsTooltip("Total CPU Time", nullptr, state.cpuTotalStats, state.frameTimeStats.meanMs, state.cpuWindowCapacity, cpuCaptured);
                }
            }

            ImGui::TableSetColumnIndex(1);
            {
                const std::string gpuVal = std::format("{:.3f} ms", state.totalGpuTimeMs);
                float labelW = 0.0f;
                float valW = 0.0f;
                {
                    Syn::UI::ScopedFont mono(theme.fonts.mono);
                    labelW = ImGui::CalcTextSize(SYN_ICON_DESKTOP " GPU: ").x;
                    valW = ImGui::CalcTextSize(gpuVal.c_str()).x;
                }
                const float colW = ImGui::GetColumnWidth();
                const float offset = std::max(0.0f, (colW - (labelW + valW)) * 0.5f);
                ImGui::SetCursorPosX(ImGui::GetCursorPosX() + offset);

                ImGui::BeginGroup();
                {
                    Syn::UI::ScopedFont mono(theme.fonts.mono);
                    ImGui::TextColored(p.textSecondary, SYN_ICON_DESKTOP " GPU: ");
                    ImGui::SameLine(0.0f, 0.0f);
                    ImGui::TextColored(p.textPrimary, "%s", gpuVal.c_str());
                }
                ImGui::EndGroup();
                if (ImGui::IsItemHovered() && state.gpuTotalStats.sampleCount > 0) {
                    const bool gpuCaptured = (state.gpuCapture.state == ProfilerCaptureState::Completed);
                    Syn::UI::DrawTimingStatsTooltip("Total GPU Time", nullptr, state.gpuTotalStats, state.frameTimeStats.meanMs, state.gpuWindowCapacity, gpuCaptured);
                }
            }

            ImGui::EndTable();
        }
    }

    void BenchmarkView::RenderSettingsPopup(BenchmarkViewModel& vm, const BenchmarkState& state) {
        const auto& p = Syn::UI::GetTheme().palette;
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12.0f, 10.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 8.0f);
        ImGui::PushStyleColor(ImGuiCol_PopupBg, p.bgPopup);
        ImGui::PushStyleColor(ImGuiCol_Border, p.borderControl);

        if (ImGui::BeginPopup("ProfilerSettingsPopup")) {
            constexpr float kPopupW = 260.0f;
            ImGui::PushItemWidth(kPopupW);

            Syn::UI::DrawSectionHeader("Display Mode");
            {
                const float halfW = (kPopupW - 4.0f) * 0.5f;
                if (Syn::UI::ToggleButton("Single Frame##ModeOpt", state.viewMode == ProfilerViewMode::SingleFrame, ImVec2(halfW, 28.0f))) {
                    vm.Dispatch(BenchmarkSetViewModeIntent{ ProfilerViewMode::SingleFrame });
                }
                ImGui::SameLine(0.0f, 4.0f);
                if (Syn::UI::ToggleButton("Statistics##ModeOpt", state.viewMode == ProfilerViewMode::Statistics, ImVec2(halfW, 28.0f))) {
                    vm.Dispatch(BenchmarkSetViewModeIntent{ ProfilerViewMode::Statistics });
                }
            }

            ImGui::Spacing();
            Syn::UI::DrawSectionHeader("UI Refresh Rate");
            {
                const float intervals[] = { 0.0f, 0.1f, 0.25f, 0.5f, 1.0f, 2.0f };
                const char* labels[]    = { "Every Frame", "0.10 s", "0.25 s", "0.50 s", "1.00 s", "2.00 s" };
                int currentIdx = 3;
                for (int i = 0; i < IM_ARRAYSIZE(intervals); ++i) {
                    if (std::abs(state.refreshIntervalSec - intervals[i]) < 0.02f) {
                        currentIdx = i;
                        break;
                    }
                }
                if (ImGui::Combo("##RefreshInterval", &currentIdx, labels, IM_ARRAYSIZE(labels))) {
                    vm.Dispatch(BenchmarkSetRefreshIntervalIntent{ intervals[currentIdx] });
                }
            }

            ImGui::Spacing();
            Syn::UI::DrawSectionHeader("Statistics Window (N)");
            {
                if (!_editingWindowSlider) {
                    _pendingWindowSize = static_cast<int>(state.windowSize);
                }
                const bool changed = Syn::UI::SliderInt("##StatsWindowSlider", &_pendingWindowSize, 10, 1000, "%d frames");
                const bool active = ImGui::IsItemActive();
                const bool deactivated = ImGui::IsItemDeactivatedAfterEdit();
                _editingWindowSlider = active;
                if (deactivated || (changed && !active)) {
                    vm.Dispatch(BenchmarkSetWindowSizeIntent{ static_cast<uint32_t>(std::clamp(_pendingWindowSize, 10, 1000)) });
                }
            }

            ImGui::Spacing();
            Syn::UI::DrawSectionHeader("Research Capture");
            {
                int warmup = static_cast<int>(state.captureWarmupFrames);
                int target = static_cast<int>(state.captureTargetFrames);
                bool cfgChanged = false;

                ImGui::TextColored(p.textSecondary, "Warmup Frames");
                cfgChanged |= Syn::UI::SliderInt("##CapWarmupSlider", &warmup, 0, 500, "%d");

                ImGui::Spacing();
                ImGui::TextColored(p.textSecondary, "Measured Frames");
                cfgChanged |= Syn::UI::SliderInt("##CapTargetSlider", &target, 10, 1000, "%d");

                if (cfgChanged) {
                    vm.Dispatch(BenchmarkSetCaptureConfigIntent{
                        static_cast<uint32_t>(std::clamp(warmup, 0, 500)),
                        static_cast<uint32_t>(std::clamp(target, 10, 1000))
                    });
                }
            }

            ImGui::Spacing();
            Syn::UI::DrawSectionHeader("Terminal & Export");
            if (Syn::UI::BeveledButton(SYN_ICON_TERMINAL " Print Summary to Terminal", ImVec2(kPopupW, 28.0f))) {
                vm.Dispatch(BenchmarkPrintTerminalReportIntent{});
            }
            if (Syn::UI::BeveledButton(SYN_ICON_COPY " Copy Active Tab (CSV)", ImVec2(kPopupW, 28.0f))) {
                ImGui::SetClipboardText(vm.GenerateCsvExport(false).c_str());
                _copiedFeedbackUntil = ImGui::GetTime() + 1.8;
            }

            ImGui::PopItemWidth();
            ImGui::EndPopup();
        }

        ImGui::PopStyleColor(2);
        ImGui::PopStyleVar(2);
    }

    void BenchmarkView::RenderFilterToolbar(BenchmarkViewModel& vm, const BenchmarkState& state, TreeExpandCommand& outExpandCmd) {
        const auto& p = Syn::UI::GetTheme().palette;
        const float barH = ImGui::GetFrameHeight();

        ImGui::BeginChild("##ProfilerFilterBar", ImVec2(0.0f, barH), false, ImGuiWindowFlags_NoScrollbar);

        if (Syn::UI::IconButton("##ProfExpandAll", SYN_ICON_EXPAND_ALL, "Expand All Groups")) {
            outExpandCmd = TreeExpandCommand::ExpandAll;
        }
        ImGui::SameLine(0.0f, 3.0f);
        if (Syn::UI::IconButton("##ProfCollapseAll", SYN_ICON_COLLAPSE_ALL, "Collapse All Groups")) {
            outExpandCmd = TreeExpandCommand::CollapseAll;
        }

        if (state.activeTab == ProfilerTab::CPU) {
            ImGui::SameLine(0.0f, 3.0f);
            const bool anyHidden = !state.filters.showUpdate || !state.filters.showUploadGPU || !state.filters.showFinish;
            if (Syn::UI::IconButton("##ProfPhaseFilter", SYN_ICON_FILTER, "Filter CPU Phases", anyHidden)) {
                ImGui::OpenPopup("PhaseFilterPopup");
            }

            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.0f, 8.0f));
            ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 8.0f);
            ImGui::PushStyleColor(ImGuiCol_PopupBg, p.bgPopup);
            ImGui::PushStyleColor(ImGuiCol_Border, p.borderControl);
            if (ImGui::BeginPopup("PhaseFilterPopup")) {
                ImGui::TextDisabled("Filter CPU Phases");
                ImGui::Separator();

                bool showUpdate = state.filters.showUpdate;
                if (Syn::UI::Checkbox("Update", &showUpdate)) vm.Dispatch(BenchmarkTogglePhaseFilterIntent{ SystemPhaseNames::Update, showUpdate });

                bool showUpload = state.filters.showUploadGPU;
                if (Syn::UI::Checkbox("Upload GPU", &showUpload)) vm.Dispatch(BenchmarkTogglePhaseFilterIntent{ SystemPhaseNames::UploadGPU, showUpload });

                bool showFinish = state.filters.showFinish;
                if (Syn::UI::Checkbox("Finish", &showFinish)) vm.Dispatch(BenchmarkTogglePhaseFilterIntent{ SystemPhaseNames::Finish, showFinish });

                ImGui::EndPopup();
            }
            ImGui::PopStyleColor(2);
            ImGui::PopStyleVar(2);
        }

        ImGui::SameLine(0.0f, 5.0f);

        char searchBuffer[256] = {};
        const size_t copyLen = std::min(state.filters.searchQuery.size(), sizeof(searchBuffer) - 1);
        std::copy_n(state.filters.searchQuery.data(), copyLen, searchBuffer);
        searchBuffer[copyLen] = '\0';

        if (Syn::UI::SearchInput("##ProfilerSearch", "Filter tasks...", searchBuffer, IM_ARRAYSIZE(searchBuffer))) {
            vm.Dispatch(BenchmarkSetSearchQueryIntent{ std::string(searchBuffer) });
        }

        ImGui::EndChild();
        ImGui::Spacing();
    }

    void BenchmarkView::RenderProfilerTable(
        BenchmarkViewModel& vm,
        const std::vector<UiProfilerGroup>& timings,
        float totalTime,
        const BenchmarkState& state,
        TreeExpandCommand expandCmd)
    {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;

        const bool isCpu = (state.activeTab == ProfilerTab::CPU);
        const auto& cap = isCpu ? state.cpuCapture : state.gpuCapture;
        const bool isCaptured = (cap.state == ProfilerCaptureState::Completed);
        const uint32_t windowCap = isCpu ? state.cpuWindowCapacity : state.gpuWindowCapacity;

        ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(8.0f, 2.0f));
        ImGui::PushStyleColor(ImGuiCol_TableHeaderBg, p.bgInset);

        // Same rounded inset container & 6px outer padding as Scene Hierarchy (uniform dark bg, no row striping)
        const ImGuiWindowFlags insetFlags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;
        if (Syn::UI::BeginInsetPanel("TableContainer", ImVec2(0.0f, 0.0f), ImVec2(6.0f, 6.0f), insetFlags, true)) {
            if (timings.empty()) {
                ImGui::SetCursorPos(ImVec2(10.0f, 10.0f));
                ImGui::TextDisabled("No profiling data matches the current filters.");
                ImGui::Dummy(ImVec2(0.0f, 8.0f));
            } else {
                const ImGuiTableFlags flags =
                    ImGuiTableFlags_BordersInnerV |
                    ImGuiTableFlags_PadOuterX |
                    ImGuiTableFlags_Resizable |
                    ImGuiTableFlags_Sortable |
                    ImGuiTableFlags_SortTristate |
                    ImGuiTableFlags_NoSavedSettings;

                if (ImGui::BeginTable("ProfilerTable", 3, flags)) {
                    const char* timeColLabel = (state.viewMode == ProfilerViewMode::Statistics) ? "Mean (ms)" : "Time (ms)";

                    ImGui::TableSetupColumn("Pass", ImGuiTableColumnFlags_WidthStretch, 1.0f, 0);
                    ImGui::TableSetupColumn(timeColLabel, ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_PreferSortDescending, 96.0f, 1);
                    ImGui::TableSetupColumn("Cost (%)", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_PreferSortDescending, 80.0f, 2);

                    if (ImGuiTableSortSpecs* sortSpecs = ImGui::TableGetSortSpecs()) {
                        if (sortSpecs->SpecsDirty) {
                            sortSpecs->SpecsDirty = false;
                            if (sortSpecs->SpecsCount == 0) {
                                vm.Dispatch(BenchmarkSetSortModeIntent{ ProfilerSortMode::ExecutionOrder });
                            } else {
                                const ImGuiTableColumnSortSpecs& spec = sortSpecs->Specs[0];
                                const bool ascending = (spec.SortDirection == ImGuiSortDirection_Ascending);
                                if (spec.ColumnUserID == 0) {
                                    vm.Dispatch(BenchmarkSetSortModeIntent{ ascending ? ProfilerSortMode::NameAsc : ProfilerSortMode::NameDesc });
                                } else {
                                    vm.Dispatch(BenchmarkSetSortModeIntent{ ascending ? ProfilerSortMode::DurationAsc : ProfilerSortMode::DurationDesc });
                                }
                            }
                        }
                    }

                    ImGui::TableNextRow(ImGuiTableRowFlags_Headers);
                    for (int i = 0; i < 3; ++i) {
                        ImGui::TableSetColumnIndex(i);
                        Syn::UI::ScopedFont headerFont(theme.fonts.semiBold);
                        ImGui::PushStyleColor(ImGuiCol_Text, p.textSecondary);
                        ImGui::TableHeader(ImGui::TableGetColumnName(i));
                        ImGui::PopStyleColor();
                    }

                    // Subtle etched divider separating table headers from rows
                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);
                    {
                        const ImVec2 p0 = ImGui::GetCursorScreenPos();
                        const float fullW = ImGui::GetWindowWidth() - 12.0f;
                        Syn::UI::DrawEtchedSeparator(ImGui::GetWindowDrawList(), p0.x - 4.0f, p0.x - 4.0f + fullW, p0.y + 1.0f);
                        ImGui::Dummy(ImVec2(0.0f, 4.0f));
                    }

                    for (const auto& group : timings) {
                        RenderGroupRow(group, totalTime, windowCap, isCaptured, expandCmd);
                    }

                    ImGui::EndTable();
                }
            }
        }
        Syn::UI::EndInsetPanel();

        ImGui::PopStyleColor();
        ImGui::PopStyleVar();
    }

    bool BenchmarkView::DrawHierarchyTreeCell(
        const char* id,
        const char* label,
        int depth,
        bool hasChildren,
        bool& isExpanded,
        bool isLastSibling,
        bool parentContinues,
        bool isBold)
    {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;

        const ImVec2 cellMin = ImGui::GetCursorScreenPos();
        const float cellW = std::max(1.0f, ImGui::GetContentRegionAvail().x);
        const float h = kTreeRowHeight;
        const ImVec2 cellMax(cellMin.x + cellW, cellMin.y + h);

        ImDrawList* dl = ImGui::GetWindowDrawList();

        ImGui::InvisibleButton(id, ImVec2(cellW, h));
        const bool hovered = ImGui::IsItemHovered();
        const bool clicked = ImGui::IsItemClicked(ImGuiMouseButton_Left);
        if (clicked && hasChildren) {
            isExpanded = !isExpanded;
        }

        // Same rounded pill hover highlight as TreeRowWidget (Scene Hierarchy)
        if (hovered) {
            dl->AddRectFilled(cellMin, cellMax, Syn::UI::ToU32(p.bgSurfaceHover), 5.0f);
            dl->AddRect(cellMin, cellMax, Syn::UI::ToU32(p.borderSubtle), 5.0f, 0, 1.0f);
        }

        // Unified continuous rounded L-branch lines aligned dead-center beneath parent chevron
        if (depth > 0) {
            const float cellPadY = ImGui::GetStyle().CellPadding.y;
            const float topY = cellMin.y - cellPadY;
            const float botY = cellMax.y + cellPadY;
            const float cy = cellMin.y + h * 0.5f;
            const ImU32 guideCol = Syn::UI::WithAlphaU32(p.textMuted, 0.42f);

            if (depth >= 2 && parentContinues) {
                const float ax = std::floor(cellMin.x + kTreeLeftPad + kTreeChevronW * 0.5f) + 0.5f;
                dl->AddLine(ImVec2(ax, std::floor(topY) + 0.5f), ImVec2(ax, std::floor(botY) + 0.5f), guideCol, 1.0f);
            }

            const float bx = cellMin.x + kTreeLeftPad + static_cast<float>(depth - 1) * kTreeIndentStep + kTreeChevronW * 0.5f;
            const float branchW = hasChildren ? 8.0f : (kTreeIndentStep - 2.0f);
            Syn::UI::DrawTreeBranchLine(dl, bx, topY, botY, cy, branchW, guideCol, !isLastSibling, 3.0f);
        }

        const float chevronX = cellMin.x + kTreeLeftPad + static_cast<float>(depth) * kTreeIndentStep;
        if (hasChildren) {
            const float cx = std::floor(chevronX + kTreeChevronW * 0.5f) + 0.5f;
            const float cy = std::floor(cellMin.y + h * 0.5f) + 0.5f;
            const ImU32 chevCol = Syn::UI::ToU32(hovered ? p.textPrimary : p.textMuted);

            if (isExpanded) {
                const ImVec2 pts[3] = {
                    ImVec2(cx - 3.5f, cy - 1.5f),
                    ImVec2(cx,        cy + 2.2f),
                    ImVec2(cx + 3.5f, cy - 1.5f)
                };
                dl->AddPolyline(pts, 3, chevCol, ImDrawFlags_None, 1.5f);
            } else {
                const ImVec2 pts[3] = {
                    ImVec2(cx - 1.5f, cy - 3.5f),
                    ImVec2(cx + 2.2f, cy),
                    ImVec2(cx - 1.5f, cy + 3.5f)
                };
                dl->AddPolyline(pts, 3, chevCol, ImDrawFlags_None, 1.5f);
            }
        }

        const float textX = chevronX + (hasChildren ? (kTreeChevronW + 4.0f) : 8.0f);
        if (cellMax.x > textX + 4.0f) {
            dl->PushClipRect(ImVec2(textX, cellMin.y), ImVec2(cellMax.x - 4.0f, cellMax.y), true);
            Syn::UI::ScopedFont font(isBold ? theme.fonts.semiBold : theme.fonts.regular);
            const ImVec2 ts = ImGui::CalcTextSize(label);
            const ImVec4 textCol = isBold ? p.textPrimary : (hovered ? p.textPrimary : p.textSecondary);
            dl->AddText(
                ImGui::GetFont(),
                ImGui::GetFontSize(),
                ImVec2(textX, cellMin.y + (h - ts.y) * 0.5f),
                Syn::UI::ToU32(textCol),
                label
            );
            dl->PopClipRect();
        }

        return hovered;
    }

    void BenchmarkView::RenderGroupRow(
        const UiProfilerGroup& group,
        float globalTotalTime,
        uint32_t windowCap,
        bool isCaptured,
        TreeExpandCommand expandCmd)
    {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;

        auto renderMetricCells = [&](float timeMs, bool isPrimary) {
            const double pct = (globalTotalTime > 0.0001f)
                ? ((static_cast<double>(timeMs) / static_cast<double>(globalTotalTime)) * 100.0)
                : 0.0;
            const float vOffset = std::max(0.0f, (kTreeRowHeight - ImGui::GetTextLineHeight()) * 0.5f);

            ImGui::TableNextColumn();
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() + vOffset);
            {
                Syn::UI::ScopedFont mono(theme.fonts.mono);
                ImGui::TextColored(isPrimary ? p.textPrimary : p.textSecondary, "%.3f", timeMs);
            }

            ImGui::TableNextColumn();
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() + vOffset);
            {
                Syn::UI::ScopedFont mono(theme.fonts.mono);
                ImGui::TextColored(p.textMuted, "%.1f%%", pct);
            }
        };

        const std::string groupKey = "G:" + group.name;
        if (_expandedNodes.find(groupKey) == _expandedNodes.end()) _expandedNodes[groupKey] = true;
        if (expandCmd == TreeExpandCommand::ExpandAll) _expandedNodes[groupKey] = true;
        else if (expandCmd == TreeExpandCommand::CollapseAll) _expandedNodes[groupKey] = false;
        bool& groupExpanded = _expandedNodes[groupKey];

        ImGui::PushID(group.name.c_str());
        ImGui::TableNextRow();
        ImGui::TableNextColumn();

        const bool groupHovered = DrawHierarchyTreeCell(
            "##GroupRow",
            group.name.c_str(),
            0,
            !group.phases.empty(),
            groupExpanded,
            true,
            false,
            true
        );
        if (groupHovered) {
            Syn::UI::DrawTimingStatsTooltip(group.name.c_str(), "Group Summary", group.stats, globalTotalTime, windowCap, isCaptured);
        }

        renderMetricCells(group.totalTimeMs, true);

        if (groupExpanded && !group.phases.empty()) {
            for (size_t pIdx = 0; pIdx < group.phases.size(); ++pIdx) {
                const auto& phase = group.phases[pIdx];
                const bool hasPhaseName = !phase.name.empty();
                const bool isLastPhase = (pIdx + 1 == group.phases.size());

                bool dummyExpanded = true;
                bool* phaseExpandedPtr = &dummyExpanded;

                if (hasPhaseName) {
                    const std::string phaseKey = groupKey + "|P:" + phase.name;
                    if (_expandedNodes.find(phaseKey) == _expandedNodes.end()) _expandedNodes[phaseKey] = true;
                    if (expandCmd == TreeExpandCommand::ExpandAll) _expandedNodes[phaseKey] = true;
                    else if (expandCmd == TreeExpandCommand::CollapseAll) _expandedNodes[phaseKey] = false;
                    phaseExpandedPtr = &_expandedNodes[phaseKey];

                    ImGui::PushID(phase.name.c_str());
                    ImGui::TableNextRow();
                    ImGui::TableNextColumn();

                    const bool phaseHovered = DrawHierarchyTreeCell(
                        "##PhaseRow",
                        phase.name.c_str(),
                        1,
                        !phase.entries.empty(),
                        *phaseExpandedPtr,
                        isLastPhase,
                        false,
                        false
                    );
                    if (phaseHovered) {
                        Syn::UI::DrawTimingStatsTooltip(phase.name.c_str(), group.name.c_str(), phase.stats, globalTotalTime, windowCap, isCaptured);
                    }

                    renderMetricCells(phase.totalTimeMs, false);
                }

                if (*phaseExpandedPtr) {
                    const int entryDepth = hasPhaseName ? 2 : 1;
                    for (size_t eIdx = 0; eIdx < phase.entries.size(); ++eIdx) {
                        const auto& entry = phase.entries[eIdx];
                        const bool isLastEntry = (eIdx + 1 == phase.entries.size());

                        ImGui::PushID(static_cast<int>(eIdx));
                        ImGui::TableNextRow();
                        ImGui::TableNextColumn();

                        bool leafExpanded = false;
                        const bool entryHovered = DrawHierarchyTreeCell(
                            "##EntryRow",
                            entry.name.c_str(),
                            entryDepth,
                            false,
                            leafExpanded,
                            isLastEntry,
                            hasPhaseName && !isLastPhase,
                            false
                        );
                        if (entryHovered) {
                            Syn::UI::DrawTimingStatsTooltip(entry.name.c_str(), group.name.c_str(), entry.stats, globalTotalTime, windowCap, isCaptured);
                        }

                        renderMetricCells(entry.timeMs, false);
                        ImGui::PopID();
                    }
                }

                if (hasPhaseName) {
                    ImGui::PopID();
                }
            }
        }
        ImGui::PopID();
    }
}
