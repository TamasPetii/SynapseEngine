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
#include "Editor/Widgets/CardWidget.h"
#include "Editor/Widgets/ToggleWidget.h"
#include "Editor/Widgets/SurfaceWidgets.h"
#include "Editor/Widgets/Controls.h"
#include <imgui.h>
#include <imgui_internal.h>
#include <format>

namespace Syn {

    void BenchmarkView::Draw(BenchmarkViewModel& vm) {
        const BenchmarkState& state = vm.GetState();

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8, 8));

        if (ImGui::Begin(SYN_ICON_TACHOMETER " Performance Profiler"))
        {
            auto getCardState = [this](const char* name) -> bool& {
                std::string key(name);
                if (_cardStates.find(key) == _cardStates.end()) _cardStates[key] = true;
                return _cardStates[key];
                };

            float mainContentBottomY = ImGui::GetWindowPos().y + ImGui::GetWindowContentRegionMax().y;

            constexpr const char* CardOverviewTitle = "Performance Overview";
            if (Syn::UI::BeginCard(CardOverviewTitle, SYN_ICON_TACHOMETER, getCardState(CardOverviewTitle))) {
                RenderTopBar(state);
            }
            Syn::UI::EndCard();


            constexpr const char* CardTasksTitle = "Task Timings";
            if (Syn::UI::BeginCard(CardTasksTitle, SYN_ICON_MICROCHIP, getCardState(CardTasksTitle))) {

                float spacing = ImGui::GetStyle().ItemSpacing.x;
                float halfWidth = (ImGui::GetContentRegionAvail().x - spacing) * 0.5f;

                ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4.0f);
                if (Syn::UI::ToggleButton(SYN_ICON_MICROCHIP " CPU Profiler", state.activeTab == ProfilerTab::CPU, ImVec2(halfWidth, 32.0f))) {
                    vm.Dispatch(BenchmarkSwitchTabIntent{ ProfilerTab::CPU });
                }
                ImGui::SameLine();
                if (Syn::UI::ToggleButton(SYN_ICON_DESKTOP " GPU Profiler", state.activeTab == ProfilerTab::GPU, ImVec2(halfWidth, 32.0f))) {
                    vm.Dispatch(BenchmarkSwitchTabIntent{ ProfilerTab::GPU });
                }
                ImGui::PopStyleVar();

                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();

                RenderFilterBar(vm, state);

                if (state.activeTab == ProfilerTab::CPU) {
                    RenderProfilerTable(vm, state.cpuTimings, state.totalCpuTimeMs, state, mainContentBottomY);
                }
                else {
                    RenderProfilerTable(vm, state.gpuTimings, state.totalGpuTimeMs, state, mainContentBottomY);
                }
            }
            Syn::UI::EndCard();

        }
        ImGui::End();
        ImGui::PopStyleVar();
    }

    void BenchmarkView::RenderTopBar(const BenchmarkState& state) {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;
        std::string overlay = std::format("Cur: {:.1f} FPS | Avg: {:.1f} FPS", state.currentFps, state.averageFps);

        ImGui::PushStyleColor(ImGuiCol_PlotLines, p.accentHover);
        ImGui::PushStyleColor(ImGuiCol_FrameBg, p.bgInset);

        float plotWidth = ImGui::GetContentRegionAvail().x;
        if (plotWidth <= 0.0f) {
            plotWidth = 1.0f;
        }

        ImGui::PlotLines("##FPSGraph",
            state.fpsHistory.data(),
            BenchmarkState::FPS_HISTORY_SIZE,
            state.fpsHistoryOffset,
            overlay.c_str(),
            0.0f, 1500.0f,
            ImVec2(plotWidth, 50.0f)
        );
        ImGui::PopStyleColor(2);

        ImGui::Spacing();
        {
            Syn::UI::ScopedFont mono(theme.fonts.mono);
            ImGui::TextColored(p.textSecondary, SYN_ICON_MICROCHIP " CPU Time: ");
            ImGui::SameLine(0.0f, 0.0f);
            ImGui::TextColored(p.textPrimary, "%.3f ms", state.totalCpuTimeMs);

            ImGui::SameLine(ImGui::GetWindowWidth() * 0.5f);
            ImGui::TextColored(p.textSecondary, SYN_ICON_DESKTOP " GPU Time: ");
            ImGui::SameLine(0.0f, 0.0f);
            ImGui::TextColored(p.textPrimary, "%.3f ms", state.totalGpuTimeMs);
        }
    }

    void BenchmarkView::RenderFilterBar(BenchmarkViewModel& vm, const BenchmarkState& state) {
        char searchBuffer[256];
        strncpy(searchBuffer, state.filters.searchQuery.c_str(), sizeof(searchBuffer));
        searchBuffer[sizeof(searchBuffer) - 1] = '\0';

        if (Syn::UI::SearchInput("##ProfilerSearch", "Filter tasks...", searchBuffer, IM_ARRAYSIZE(searchBuffer))) {
            vm.Dispatch(BenchmarkSetSearchQueryIntent{ std::string(searchBuffer) });
        }
        ImGui::Spacing();
    }

    void BenchmarkView::RenderProfilerTable(BenchmarkViewModel& vm, const std::vector<UiProfilerGroup>& timings, float totalTime, const BenchmarkState& state, float mainContentBottomY) {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;

        ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(6, 4));
        ImGui::PushStyleVar(ImGuiStyleVar_IndentSpacing, 16.0f);

        float currentY = ImGui::GetCursorScreenPos().y;
        float tableHeight = mainContentBottomY - currentY - 12.0f;

        if (tableHeight < 100.0f)
            tableHeight = 100.0f;

        if (Syn::UI::BeginInsetPanel("TableContainer", ImVec2(0, tableHeight))) {

            if (ImGui::BeginTable("ProfilerTable", 3, ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollY | ImGuiTableFlags_RowBg)) {

                ImGui::TableSetupScrollFreeze(0, 1);
                ImGui::TableSetupColumn("Pass", ImGuiTableColumnFlags_WidthStretch, 0.5f);
                ImGui::TableSetupColumn("Time (ms)", ImGuiTableColumnFlags_WidthFixed, 86.0f);
                ImGui::TableSetupColumn("Cost (%)", ImGuiTableColumnFlags_WidthStretch, 0.5f);

                ImGui::TableNextRow(ImGuiTableRowFlags_Headers);
                for (int i = 0; i < 3; ++i) {
                    ImGui::TableSetColumnIndex(i);
                    ImGui::PushID(i);

                    const char* columnName = ImGui::TableGetColumnName(i);
                    float cellWidth = ImGui::GetColumnWidth();
                    float textWidth = ImGui::CalcTextSize(columnName).x;
                    ImVec2 startPos = ImGui::GetCursorPos();

                    ImGui::TableHeader("");

                    ImGui::SetCursorPos(ImVec2(startPos.x + (cellWidth - textWidth) * 0.5f, startPos.y + 3.0f));
                    {
                        Syn::UI::ScopedFont headerFont(theme.fonts.semiBold);
                        ImGui::TextColored(p.textSecondary, "%s", columnName);
                    }

                    if (i == 0 && state.activeTab == ProfilerTab::CPU) {
                        ImGui::SetCursorPos(ImVec2(startPos.x + cellWidth - 26.0f, startPos.y + 1.0f));

                        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
                        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0, 0, 0, 0));
                        ImGui::PushStyleColor(ImGuiCol_Text, p.textMuted);
                        if (ImGui::Button(SYN_ICON_FILTER)) {
                            ImGui::OpenPopup("PhaseFilterPopup");
                        }
                        ImGui::PopStyleColor(3);

                        if (ImGui::BeginPopup("PhaseFilterPopup")) {
                            ImGui::TextDisabled("Filter Phases");
                            ImGui::Separator();

                            bool showUpdate = state.filters.showUpdate;
                            if (ImGui::Checkbox("Update", &showUpdate)) vm.Dispatch(BenchmarkTogglePhaseFilterIntent{ SystemPhaseNames::Update, showUpdate });

                            bool showUpload = state.filters.showUploadGPU;
                            if (ImGui::Checkbox("Upload GPU", &showUpload)) vm.Dispatch(BenchmarkTogglePhaseFilterIntent{ SystemPhaseNames::UploadGPU, showUpload });

                            bool showFinish = state.filters.showFinish;
                            if (ImGui::Checkbox("Finish", &showFinish)) vm.Dispatch(BenchmarkTogglePhaseFilterIntent{ SystemPhaseNames::Finish, showFinish });

                            ImGui::EndPopup();
                        }
                    }
                    ImGui::PopID();
                }

                for (const auto& group : timings) {
                    RenderGroupRow(group, totalTime, state);
                }

                ImGui::EndTable();
            }
        }
        Syn::UI::EndInsetPanel();

        ImGui::PopStyleVar(2);
    }

    void BenchmarkView::RenderGroupRow(const UiProfilerGroup& group, float globalTotalTime, const BenchmarkState& state) {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;

        ImGui::PushID(group.name.c_str());
        ImGui::TableNextRow();
        ImGui::TableNextColumn();

        ImGuiTreeNodeFlags groupFlags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanFullWidth | ImGuiTreeNodeFlags_DefaultOpen;
        if (group.phases.empty()) groupFlags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;

        bool groupExpanded = false;
        {
            Syn::UI::ScopedFont semiBold(theme.fonts.semiBold);
            ImGui::PushStyleColor(ImGuiCol_Text, p.warning);
            groupExpanded = ImGui::TreeNodeEx("GroupNode", groupFlags, "%s", group.name.c_str());
            ImGui::PopStyleColor();
        }

        ImGui::TableNextColumn();
        {
            Syn::UI::ScopedFont mono(theme.fonts.mono);
            ImGui::Text("%.3f ms", group.totalTimeMs);
        }

        ImGui::TableNextColumn();
        RenderProgressBar(group.totalTimeMs, globalTotalTime, state);

        if (groupExpanded && !group.phases.empty()) {
            for (const auto& phase : group.phases) {
                bool hasPhaseName = !phase.name.empty();
                bool phaseExpanded = true;

                if (hasPhaseName) {
                    ImGui::PushID(phase.name.c_str());
                    ImGui::TableNextRow();
                    ImGui::TableNextColumn();

                    ImGui::Indent(12.0f);
                    ImGui::PushStyleColor(ImGuiCol_Text, p.accentText);
                    phaseExpanded = ImGui::TreeNodeEx("PhaseNode", ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanFullWidth | ImGuiTreeNodeFlags_DefaultOpen, "%s", phase.name.c_str());
                    ImGui::PopStyleColor();
                    ImGui::Unindent(12.0f);

                    ImGui::TableNextColumn();
                    {
                        Syn::UI::ScopedFont mono(theme.fonts.mono);
                        ImGui::Text("%.3f ms", phase.totalTimeMs);
                    }

                    ImGui::TableNextColumn();
                    RenderProgressBar(phase.totalTimeMs, globalTotalTime, state);
                }

                if (phaseExpanded) {
                    for (const auto& entry : phase.entries) {
                        ImGui::TableNextRow();
                        ImGui::TableNextColumn();

                        float indentAmt = hasPhaseName ? 24.0f : 12.0f;
                        ImGui::Indent(indentAmt);
                        ImGui::TextColored(p.textSecondary, "%s", entry.name.c_str());
                        ImGui::Unindent(indentAmt);

                        ImGui::TableNextColumn();
                        {
                            Syn::UI::ScopedFont mono(theme.fonts.mono);
                            ImGuiColorBasedOnTime(entry.timeMs, state);
                            ImGui::Text("%.3f ms", entry.timeMs);
                            ImGui::PopStyleColor();
                        }

                        ImGui::TableNextColumn();
                        RenderProgressBar(entry.timeMs, globalTotalTime, state);
                    }
                    if (hasPhaseName) ImGui::TreePop();
                }
                if (hasPhaseName) ImGui::PopID();
            }
            ImGui::TreePop();
        }
        ImGui::PopID();
    }

    void BenchmarkView::RenderProgressBar(float timeMs, float referenceTimeMs, const BenchmarkState& state) {
        const auto& p = Syn::UI::GetTheme().palette;
        float fraction = referenceTimeMs > 0.0f ? (timeMs / referenceTimeMs) : 0.0f;

        ImVec4 barColor;
        if (timeMs >= state.criticalThresholdMs) {
            barColor = p.error;
        }
        else if (timeMs >= state.warningThresholdMs) {
            barColor = p.warning;
        }
        else {
            barColor = p.success;
        }

        Syn::UI::ProgressBar(fraction, ImVec2(-1.0f, 13.0f), &barColor);
    }

    void BenchmarkView::ImGuiColorBasedOnTime(float timeMs, const BenchmarkState& state) {
        const auto& p = Syn::UI::GetTheme().palette;
        if (timeMs >= state.criticalThresholdMs) {
            ImGui::PushStyleColor(ImGuiCol_Text, p.error);
        }
        else if (timeMs >= state.warningThresholdMs) {
            ImGui::PushStyleColor(ImGuiCol_Text, p.warning);
        }
        else {
            ImGui::PushStyleColor(ImGuiCol_Text, p.textPrimary);
        }
    }
}