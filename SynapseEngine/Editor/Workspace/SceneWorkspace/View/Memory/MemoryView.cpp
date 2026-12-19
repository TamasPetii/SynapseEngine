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

#include "MemoryView.h"
#include "Editor/Manager/EditorIcons.h"
#include "Editor/Style/EditorTheme.h"
#include "Editor/Style/DrawPrimitives.h"
#include "Editor/Widgets/CardWidget.h"
#include "Editor/Widgets/Controls.h"
#include "Editor/Widgets/ProfilerWidgets.h"
#include "Editor/Widgets/PropertyGrid.h"
#include "Editor/Widgets/SurfaceWidgets.h"
#include "Editor/Widgets/ToggleWidget.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <imgui.h>

namespace Syn
{
    namespace
    {
        // Unified geometry matching TreeRowWidget (Scene Hierarchy), BenchmarkView, and StatisticsView
        constexpr float kTreeLeftPad    = 4.0f;
        constexpr float kTreeIndentStep = 18.0f;
        constexpr float kTreeChevronW   = 16.0f;
        constexpr float kTreeRowHeight  = 26.0f;

        void BeginStyledTooltip() {
            const auto& p = Syn::UI::GetTheme().palette;
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.0f, 8.0f));
            ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 7.0f);
            ImGui::PushStyleColor(ImGuiCol_PopupBg, p.bgPopup);
            ImGui::PushStyleColor(ImGuiCol_Border, p.borderControl);
        }

        void EndStyledTooltip() {
            ImGui::PopStyleColor(2);
            ImGui::PopStyleVar(2);
        }

        void AddTooltipRow(const char* label, const std::string& value, bool highlight = false) {
            const auto& theme = Syn::UI::GetTheme();
            const auto& p = theme.palette;
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::TextColored(p.textMuted, "%s", label);
            ImGui::TableSetColumnIndex(1);
            {
                Syn::UI::ScopedFont mono(theme.fonts.mono);
                ImGui::TextColored(highlight ? p.textPrimary : p.textSecondary, "%s", value.c_str());
            }
        }
    }

    std::string MemoryView::FormatBytes(uint64_t bytes) {
        constexpr double kKB = 1024.0;
        constexpr double kMB = 1024.0 * 1024.0;
        constexpr double kGB = 1024.0 * 1024.0 * 1024.0;

        if (bytes >= static_cast<uint64_t>(kGB)) {
            return std::format("{:.2f} GB", static_cast<double>(bytes) / kGB);
        }
        if (bytes >= static_cast<uint64_t>(kMB)) {
            return std::format("{:.1f} MB", static_cast<double>(bytes) / kMB);
        }
        if (bytes >= static_cast<uint64_t>(kKB)) {
            return std::format("{:.1f} KB", static_cast<double>(bytes) / kKB);
        }
        return std::format("{} B", bytes);
    }

    std::string MemoryView::FormatExactBytes(uint64_t bytes) {
        std::string digits = std::to_string(bytes);
        std::string out;
        out.reserve(digits.size() + digits.size() / 3 + 2);
        const size_t len = digits.size();
        for (size_t i = 0; i < len; ++i) {
            if (i > 0 && ((len - i) % 3 == 0)) {
                out.push_back(',');
            }
            out.push_back(digits[i]);
        }
        out += " B";
        return out;
    }

    std::string MemoryView::FormatPercent(uint64_t part, uint64_t whole) {
        if (whole == 0 || part == 0) {
            return "0.0%";
        }
        if (part >= whole) {
            return "100.0%";
        }
        const double pct = (static_cast<double>(part) / static_cast<double>(whole)) * 100.0;
        if (pct >= 99.95) {
            return "99.9%";
        }
        if (pct < 0.05) {
            return "<0.1%";
        }
        return std::format("{:.1f}%", pct);
    }

    void MemoryView::Draw(MemoryViewModel& vm) {
        const MemoryState& state = vm.GetState();

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));

        if (ImGui::Begin(SYN_ICON_MEMORY " Memory Monitor")) {
            auto getCardState = [this](const char* name) -> bool& {
                std::string key(name);
                if (_cardStates.find(key) == _cardStates.end()) _cardStates[key] = true;
                return _cardStates[key];
            };

            constexpr const char* CardOverviewTitle = "Memory Overview";
            if (Syn::UI::BeginCard(CardOverviewTitle, SYN_ICON_CHART_LINE, getCardState(CardOverviewTitle))) {
                RenderOverviewCard(vm, state);
            }
            Syn::UI::EndCard();

            constexpr const char* CardBreakdownTitle = "Memory Breakdown";
            if (Syn::UI::BeginCard(CardBreakdownTitle, SYN_ICON_DATABASE, getCardState(CardBreakdownTitle))) {
                const float spacing = ImGui::GetStyle().ItemSpacing.x;
                const float halfWidth = (ImGui::GetContentRegionAvail().x - spacing) * 0.5f;

                if (Syn::UI::ToggleButton(SYN_ICON_MICROCHIP " CPU Memory", state.activeTab == MemoryTab::CPU, ImVec2(halfWidth, 32.0f))) {
                    vm.Dispatch(MemorySwitchTabIntent{ MemoryTab::CPU });
                }
                ImGui::SameLine();
                if (Syn::UI::ToggleButton(SYN_ICON_DESKTOP " GPU Memory", state.activeTab == MemoryTab::GPU, ImVec2(halfWidth, 32.0f))) {
                    vm.Dispatch(MemorySwitchTabIntent{ MemoryTab::GPU });
                }

                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();

                TreeExpandCommand expandCmd = TreeExpandCommand::None;
                RenderFilterToolbar(vm, state, expandCmd);

                const bool isCpu = (state.activeTab == MemoryTab::CPU);
                const auto& groups = isCpu ? state.cpuGroups : state.gpuGroups;

                uint64_t totalRefBytes = 0;
                for (const auto& g : groups) {
                    totalRefBytes += g.totalBytes;
                }

                RenderMemoryTable(vm, groups, totalRefBytes, isCpu, expandCmd);
            }
            Syn::UI::EndCard();
        }

        ImGui::End();
        ImGui::PopStyleVar();
    }

    void MemoryView::RenderOverviewCard(MemoryViewModel& vm, const MemoryState& state) {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;
        const auto& s = state.summary;
        const bool isCpu = (state.activeTab == MemoryTab::CPU);

        // 1. Top controls bar (Pause, Refresh on left | Copy, Settings on right)
        const float rowH = ImGui::GetFrameHeight();
        if (Syn::UI::IconButton(
                "##MemPause",
                state.isPaused ? SYN_ICON_PLAY : SYN_ICON_PAUSE,
                state.isPaused ? "Resume updates" : "Pause updates",
                state.isPaused,
                ImVec2(rowH + 2.0f, rowH)))
        {
            vm.Dispatch(MemoryTogglePauseIntent{ !state.isPaused });
        }

        ImGui::SameLine(0.0f, 4.0f);
        if (Syn::UI::IconButton("##MemRefresh", SYN_ICON_SYNC, "Refresh memory snapshot now", false, ImVec2(rowH + 2.0f, rowH))) {
            vm.Dispatch(MemoryRefreshNowIntent{});
        }

        const bool showCopied = (ImGui::GetTime() < _copiedFeedbackUntil);
        const char* copyText  = showCopied ? (SYN_ICON_CHECK " Copied") : (SYN_ICON_COPY " Copy");
        const char* copyBtnId = showCopied ? (SYN_ICON_CHECK " Copied##MemCopyCsv") : (SYN_ICON_COPY " Copy##MemCopyCsv");
        const float copyBtnW  = ImGui::CalcTextSize(copyText).x + 20.0f;
        const float gearBtnW  = rowH + 2.0f;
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
            ImGui::SetTooltip("Copy full CPU + GPU memory breakdown (CSV)");
        }

        ImGui::SameLine(0.0f, 4.0f);
        if (Syn::UI::IconButton("##MemSettings", SYN_ICON_COG, "Memory Monitor Settings", false, ImVec2(gearBtnW, rowH))) {
            ImGui::OpenPopup("MemorySettingsPopup");
        }

        RenderSettingsPopup(vm, state);

        ImGui::Spacing();

        // 2. Live Memory History Graph matching Performance Overview
        std::string overlay;
        float budgetMB = 0.0f;
        const float* historyPtr = nullptr;

        if (isCpu) {
            historyPtr = state.cpuRamHistoryMB.data();
            const uint64_t ramUsed = (s.processWorkingSetBytes > 0) ? s.processWorkingSetBytes : s.trackedCpuTotalBytes;
            budgetMB = static_cast<float>(static_cast<double>(s.systemTotalRamBytes) / (1024.0 * 1024.0));
            if (s.systemTotalRamBytes > 0) {
                overlay = std::format("RAM: {}  |  Sys {}", FormatBytes(ramUsed), FormatBytes(s.systemTotalRamBytes));
            } else {
                overlay = std::format("RAM: {}", FormatBytes(ramUsed));
            }
        } else {
            historyPtr = state.gpuVramHistoryMB.data();
            const uint64_t vramUsed = (s.vramUsageBytes > 0) ? s.vramUsageBytes : s.vmaAllocatedBytes;
            const uint64_t vramCap  = (s.vramBudgetBytes > 0) ? s.vramBudgetBytes : s.vramTotalHeapBytes;
            budgetMB = static_cast<float>(static_cast<double>(vramCap) / (1024.0 * 1024.0));
            if (vramCap > 0) {
                overlay = std::format("VRAM: {} / {} ({})", FormatBytes(vramUsed), FormatBytes(vramCap), FormatPercent(vramUsed, vramCap));
            } else {
                overlay = std::format("VRAM: {}", FormatBytes(vramUsed));
            }
        }

        Syn::UI::DrawMemoryUsageGraph(
            historyPtr,
            MemoryState::HISTORY_SIZE,
            state.historyOffset,
            state.historyCount,
            budgetMB,
            overlay.c_str(),
            92.0f
        );

        ImGui::Spacing();

        // 3. Symmetrically centered RAM & VRAM headline row (matches Performance Profiler's CPU / GPU row)
        if (ImGui::BeginTable("##MemCpuGpuSummaryRow", 2, ImGuiTableFlags_SizingStretchSame)) {
            ImGui::TableNextRow();

            ImGui::TableSetColumnIndex(0);
            {
                const uint64_t ramValBytes = (s.processWorkingSetBytes > 0) ? s.processWorkingSetBytes : s.trackedCpuTotalBytes;
                const std::string ramVal = FormatBytes(ramValBytes);
                float labelW = 0.0f;
                float valW = 0.0f;
                {
                    Syn::UI::ScopedFont mono(theme.fonts.mono);
                    labelW = ImGui::CalcTextSize(SYN_ICON_MICROCHIP " RAM: ").x;
                    valW = ImGui::CalcTextSize(ramVal.c_str()).x;
                }
                const float colW = ImGui::GetColumnWidth();
                const float offset = std::max(0.0f, (colW - (labelW + valW)) * 0.5f);
                ImGui::SetCursorPosX(ImGui::GetCursorPosX() + offset);

                ImGui::BeginGroup();
                {
                    Syn::UI::ScopedFont mono(theme.fonts.mono);
                    ImGui::TextColored(p.textSecondary, SYN_ICON_MICROCHIP " RAM: ");
                    ImGui::SameLine(0.0f, 0.0f);
                    ImGui::TextColored(p.textPrimary, "%s", ramVal.c_str());
                }
                ImGui::EndGroup();
                if (ImGui::IsItemHovered()) {
                    DrawCpuOverviewTooltip(s);
                }
            }

            ImGui::TableSetColumnIndex(1);
            {
                const uint64_t vramValBytes = (s.vramUsageBytes > 0) ? s.vramUsageBytes : s.vmaAllocatedBytes;
                const std::string vramVal = FormatBytes(vramValBytes);
                float labelW = 0.0f;
                float valW = 0.0f;
                {
                    Syn::UI::ScopedFont mono(theme.fonts.mono);
                    labelW = ImGui::CalcTextSize(SYN_ICON_DESKTOP " VRAM: ").x;
                    valW = ImGui::CalcTextSize(vramVal.c_str()).x;
                }
                const float colW = ImGui::GetColumnWidth();
                const float offset = std::max(0.0f, (colW - (labelW + valW)) * 0.5f);
                ImGui::SetCursorPosX(ImGui::GetCursorPosX() + offset);

                ImGui::BeginGroup();
                {
                    Syn::UI::ScopedFont mono(theme.fonts.mono);
                    ImGui::TextColored(p.textSecondary, SYN_ICON_DESKTOP " VRAM: ");
                    ImGui::SameLine(0.0f, 0.0f);
                    ImGui::TextColored(p.textPrimary, "%s", vramVal.c_str());
                }
                ImGui::EndGroup();
                if (ImGui::IsItemHovered()) {
                    DrawGpuOverviewTooltip(s);
                }
            }

            ImGui::EndTable();
        }

        // 4. Compact PropertyGrid domain summary (matches StatisticsView & SettingsView typography/spacing)
        ImGui::Spacing();
        if (Syn::UI::BeginPropertyGrid("MemOverviewSummaryGrid")) {
            auto addMetricRow = [&](const char* label, const std::string& val, int indentLevel = 0) {
                Syn::UI::BeginProperty(label, indentLevel);
                Syn::UI::ScopedFont mono(theme.fonts.mono);
                ImGui::TextColored(p.textPrimary, "%s", val.c_str());
            };

            if (!isCpu) {
                Syn::UI::PropertySectionHeader("GPU Allocations");
                addMetricRow("VMA Active / Blocks",
                    std::format("{} / {}", FormatBytes(s.vmaAllocatedBytes), FormatBytes(s.vmaBlockBytes)),
                    1);
                addMetricRow("Images & Targets",
                    std::format("{} ({})", FormatBytes(s.trackedGpuImageBytes), s.trackedGpuImageCount),
                    1);
                addMetricRow("GPU Buffers",
                    std::format("{} ({})", FormatBytes(s.trackedGpuBufferBytes), s.trackedGpuBufferCount),
                    1);
            } else {
                Syn::UI::PropertySectionHeader("CPU Tracked Engine");
                addMetricRow("ECS Registry",
                    std::format("{} ({} pools)", FormatBytes(s.trackedCpuEcsBytes), s.activeComponentPoolCount),
                    1);
                addMetricRow("Resource Managers",
                    FormatBytes(s.trackedCpuManagerBytes),
                    1);
                addMetricRow("Scene Staging & Sync",
                    FormatBytes(s.trackedCpuSceneBytes),
                    1);
            }

            Syn::UI::EndPropertyGrid();
        }
    }

    void MemoryView::RenderSettingsPopup(MemoryViewModel& vm, const MemoryState& state) {
        const auto& p = Syn::UI::GetTheme().palette;
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12.0f, 10.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 8.0f);
        ImGui::PushStyleColor(ImGuiCol_PopupBg, p.bgPopup);
        ImGui::PushStyleColor(ImGuiCol_Border, p.borderControl);

        if (ImGui::BeginPopup("MemorySettingsPopup")) {
            constexpr float kPopupW = 240.0f;
            ImGui::PushItemWidth(kPopupW);

            Syn::UI::DrawSectionHeader("UI Refresh Rate");
            {
                const float intervals[] = { 0.25f, 0.5f, 1.0f, 2.0f, 5.0f };
                const char* labels[]    = { "0.25 s", "0.50 s", "1.00 s", "2.00 s", "5.00 s" };
                int currentIdx = 1;
                for (int i = 0; i < IM_ARRAYSIZE(intervals); ++i) {
                    if (std::abs(state.refreshIntervalSec - intervals[i]) < 0.05f) {
                        currentIdx = i;
                        break;
                    }
                }
                if (ImGui::Combo("##MemRefreshInterval", &currentIdx, labels, IM_ARRAYSIZE(labels))) {
                    vm.Dispatch(MemorySetRefreshIntervalIntent{ intervals[currentIdx] });
                }
            }

            ImGui::Spacing();
            Syn::UI::DrawSectionHeader("Display Filters");
            bool hideEmpty = state.hideEmptyEntries;
            if (Syn::UI::Checkbox("Hide 0 B Entries##MemHideZero", &hideEmpty)) {
                vm.Dispatch(MemorySetHideEmptyIntent{ hideEmpty });
            }

            ImGui::Spacing();
            Syn::UI::DrawSectionHeader("Export");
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

    void MemoryView::RenderFilterToolbar(MemoryViewModel& vm, const MemoryState& state, TreeExpandCommand& outExpandCmd) {
        const float barH = ImGui::GetFrameHeight();

        ImGui::BeginChild("##MemoryFilterBar", ImVec2(0.0f, barH), false, ImGuiWindowFlags_NoScrollbar);

        if (Syn::UI::IconButton("##MemExpandAll", SYN_ICON_EXPAND_ALL, "Expand All Groups")) {
            outExpandCmd = TreeExpandCommand::ExpandAll;
        }
        ImGui::SameLine(0.0f, 3.0f);
        if (Syn::UI::IconButton("##MemCollapseAll", SYN_ICON_COLLAPSE_ALL, "Collapse All Groups")) {
            outExpandCmd = TreeExpandCommand::CollapseAll;
        }

        ImGui::SameLine(0.0f, 5.0f);

        char searchBuffer[256] = {};
        const size_t copyLen = std::min(state.searchQuery.size(), sizeof(searchBuffer) - 1);
        std::copy_n(state.searchQuery.data(), copyLen, searchBuffer);
        searchBuffer[copyLen] = '\0';

        if (Syn::UI::SearchInput("##MemorySearch", "Filter allocations...", searchBuffer, IM_ARRAYSIZE(searchBuffer))) {
            vm.Dispatch(MemorySetSearchQueryIntent{ std::string(searchBuffer) });
        }

        ImGui::EndChild();
        ImGui::Spacing();
    }

    void MemoryView::RenderMemoryTable(
        MemoryViewModel& vm,
        const std::vector<MemoryBreakdownGroup>& groups,
        uint64_t totalReferenceBytes,
        bool isCpuTab,
        TreeExpandCommand expandCmd)
    {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;

        ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(8.0f, 2.0f));
        ImGui::PushStyleColor(ImGuiCol_TableHeaderBg, p.bgInset);

        const ImGuiWindowFlags insetFlags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;
        if (Syn::UI::BeginInsetPanel("MemoryTableContainer", ImVec2(0.0f, 0.0f), ImVec2(6.0f, 6.0f), insetFlags, true)) {
            if (groups.empty()) {
                ImGui::SetCursorPos(ImVec2(10.0f, 10.0f));
                ImGui::TextDisabled("No memory allocations match the current filters.");
                ImGui::Dummy(ImVec2(0.0f, 8.0f));
            } else {
                const ImGuiTableFlags flags =
                    ImGuiTableFlags_BordersInnerV |
                    ImGuiTableFlags_PadOuterX |
                    ImGuiTableFlags_Resizable |
                    ImGuiTableFlags_Sortable |
                    ImGuiTableFlags_NoSavedSettings;

                if (ImGui::BeginTable("MemoryBreakdownTable", 3, flags)) {
                    ImGui::TableSetupColumn("Resource", ImGuiTableColumnFlags_WidthStretch, 1.0f, 0);
                    ImGui::TableSetupColumn("Size", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_DefaultSort | ImGuiTableColumnFlags_PreferSortDescending, 96.0f, 1);
                    ImGui::TableSetupColumn("Share", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_PreferSortDescending, 72.0f, 2);

                    if (ImGuiTableSortSpecs* sortSpecs = ImGui::TableGetSortSpecs()) {
                        if (sortSpecs->SpecsDirty) {
                            sortSpecs->SpecsDirty = false;
                            if (sortSpecs->SpecsCount > 0) {
                                const ImGuiTableColumnSortSpecs& spec = sortSpecs->Specs[0];
                                const bool ascending = (spec.SortDirection == ImGuiSortDirection_Ascending);
                                if (spec.ColumnUserID == 0) {
                                    vm.Dispatch(MemorySetSortModeIntent{ ascending ? MemorySortMode::NameAsc : MemorySortMode::NameDesc });
                                } else {
                                    vm.Dispatch(MemorySetSortModeIntent{ ascending ? MemorySortMode::SizeAsc : MemorySortMode::SizeDesc });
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

                    for (const auto& group : groups) {
                        RenderGroupRow(group, totalReferenceBytes, isCpuTab, expandCmd);
                    }

                    ImGui::EndTable();
                }
            }
        }
        Syn::UI::EndInsetPanel();

        ImGui::PopStyleColor();
        ImGui::PopStyleVar();
    }

    bool MemoryView::DrawHierarchyTreeCell(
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

    void MemoryView::RenderGroupRow(
        const MemoryBreakdownGroup& group,
        uint64_t totalReferenceBytes,
        bool isCpuTab,
        TreeExpandCommand expandCmd)
    {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;

        auto renderMetricCells = [&](uint64_t bytes, bool isPrimary) {
            const float vOffset = std::max(0.0f, (kTreeRowHeight - ImGui::GetTextLineHeight()) * 0.5f);
            const std::string sizeStr = FormatBytes(bytes);
            const std::string pctStr  = FormatPercent(bytes, totalReferenceBytes);

            ImGui::TableNextColumn();
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() + vOffset);
            {
                Syn::UI::ScopedFont mono(theme.fonts.mono);
                ImGui::TextColored(isPrimary ? p.textPrimary : p.textSecondary, "%s", sizeStr.c_str());
            }

            ImGui::TableNextColumn();
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() + vOffset);
            {
                Syn::UI::ScopedFont mono(theme.fonts.mono);
                ImGui::TextColored(p.textMuted, "%s", pctStr.c_str());
            }
        };

        const std::string groupKey = (isCpuTab ? "CPU_G:" : "GPU_G:") + group.name;
        if (_expandedNodes.find(groupKey) == _expandedNodes.end()) _expandedNodes[groupKey] = true;
        if (expandCmd == TreeExpandCommand::ExpandAll) _expandedNodes[groupKey] = true;
        else if (expandCmd == TreeExpandCommand::CollapseAll) _expandedNodes[groupKey] = false;
        bool& groupExpanded = _expandedNodes[groupKey];

        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        const bool groupHovered = DrawHierarchyTreeCell(
            groupKey.c_str(),
            group.name.c_str(),
            0,
            !group.subGroups.empty(),
            groupExpanded,
            true,
            false,
            true
        );

        renderMetricCells(group.totalBytes, true);

        if (groupHovered) {
            const std::string sub = std::format("{} category groups", group.subGroups.size());
            DrawAllocationTooltip(group.name.c_str(), sub.c_str(), group.totalBytes, group.auxBytes, group.itemCount, totalReferenceBytes, isCpuTab);
        }

        if (!groupExpanded) return;

        for (size_t sIdx = 0; sIdx < group.subGroups.size(); ++sIdx) {
            const auto& sub = group.subGroups[sIdx];
            const bool isLastSub = (sIdx + 1 == group.subGroups.size());

            const std::string subKey = groupKey + "/S:" + sub.name;
            if (_expandedNodes.find(subKey) == _expandedNodes.end()) _expandedNodes[subKey] = false;
            if (expandCmd == TreeExpandCommand::ExpandAll) _expandedNodes[subKey] = true;
            else if (expandCmd == TreeExpandCommand::CollapseAll) _expandedNodes[subKey] = false;
            bool& subExpanded = _expandedNodes[subKey];

            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            const bool subHovered = DrawHierarchyTreeCell(
                subKey.c_str(),
                sub.name.c_str(),
                1,
                !sub.entries.empty(),
                subExpanded,
                isLastSub,
                false,
                false
            );

            renderMetricCells(sub.totalBytes, false);

            if (subHovered) {
                const std::string subtitle = std::format("{} entries in {}", sub.entries.size(), group.name);
                DrawAllocationTooltip(sub.name.c_str(), subtitle.c_str(), sub.totalBytes, sub.auxBytes, sub.itemCount, totalReferenceBytes, isCpuTab);
            }

            if (!subExpanded) continue;

            for (size_t eIdx = 0; eIdx < sub.entries.size(); ++eIdx) {
                const auto& entry = sub.entries[eIdx];
                const bool isLastEntry = (eIdx + 1 == sub.entries.size());

                const std::string entryId = std::format("{}/E:{}_{}", subKey, entry.name, eIdx);
                bool dummyExpanded = false;

                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                const bool entryHovered = DrawHierarchyTreeCell(
                    entryId.c_str(),
                    entry.name.c_str(),
                    2,
                    false,
                    dummyExpanded,
                    isLastEntry,
                    !isLastSub,
                    false
                );

                renderMetricCells(entry.bytes, false);

                if (entryHovered) {
                    DrawAllocationTooltip(
                        entry.name.c_str(),
                        entry.detail.empty() ? sub.name.c_str() : entry.detail.c_str(),
                        entry.bytes,
                        entry.auxBytes,
                        entry.count,
                        totalReferenceBytes,
                        isCpuTab
                    );
                }
            }
        }
    }

    void MemoryView::DrawCpuOverviewTooltip(const MemorySnapshotSummary& s) {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;

        BeginStyledTooltip();
        if (ImGui::BeginTooltip()) {
            {
                Syn::UI::ScopedFont titleFont(theme.fonts.semiBold);
                ImGui::TextColored(p.textPrimary, "Host CPU & Process Memory");
            }
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            if (ImGui::BeginTable("##CpuMemTip", 2, ImGuiTableFlags_SizingFixedFit)) {
                AddTooltipRow("Working Set (RSS)", FormatBytes(s.processWorkingSetBytes), true);
                AddTooltipRow("Private Commit", FormatBytes(s.processPrivateBytes));
                AddTooltipRow("Peak Working Set", FormatBytes(s.processPeakWorkingSetBytes));
                if (s.systemTotalRamBytes > 0) {
                    const uint64_t sysUsed = (s.systemTotalRamBytes > s.systemAvailableRamBytes)
                        ? (s.systemTotalRamBytes - s.systemAvailableRamBytes) : 0;
                    AddTooltipRow("System RAM", std::format("{} / {}", FormatBytes(sysUsed), FormatBytes(s.systemTotalRamBytes)));
                }
                ImGui::EndTable();
            }

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            if (ImGui::BeginTable("##CpuTrackedTip", 2, ImGuiTableFlags_SizingFixedFit)) {
                AddTooltipRow("Tracked Engine CPU", FormatBytes(s.trackedCpuTotalBytes), true);
                AddTooltipRow("  ECS Registry", std::format("{} ({} entities)", FormatBytes(s.trackedCpuEcsBytes), s.activeEntityCount));
                AddTooltipRow("  Resource Managers", FormatBytes(s.trackedCpuManagerBytes));
                AddTooltipRow("  Scene Staging", FormatBytes(s.trackedCpuSceneBytes));
                ImGui::EndTable();
            }

            ImGui::EndTooltip();
        }
        EndStyledTooltip();
    }

    void MemoryView::DrawGpuOverviewTooltip(const MemorySnapshotSummary& s) {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;

        BeginStyledTooltip();
        if (ImGui::BeginTooltip()) {
            {
                Syn::UI::ScopedFont titleFont(theme.fonts.semiBold);
                ImGui::TextColored(p.textPrimary, "GPU Video Memory (Vulkan / VMA)");
            }
            if (!s.gpuDeviceName.empty()) {
                ImGui::TextColored(p.textMuted, "%s", s.gpuDeviceName.c_str());
            }

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            if (ImGui::BeginTable("##GpuMemTip", 2, ImGuiTableFlags_SizingFixedFit)) {
                AddTooltipRow("OS VRAM Usage", FormatBytes(s.vramUsageBytes), true);
                if (s.vramBudgetBytes > 0) {
                    AddTooltipRow("OS VRAM Budget", std::format("{} ({})", FormatBytes(s.vramBudgetBytes), FormatPercent(s.vramUsageBytes, s.vramBudgetBytes)));
                }
                if (s.vramTotalHeapBytes > 0) {
                    AddTooltipRow("Physical VRAM", FormatBytes(s.vramTotalHeapBytes));
                }
                AddTooltipRow("VMA Active", std::format("{} ({} allocs)", FormatBytes(s.vmaAllocatedBytes), s.vmaAllocationCount), true);
                AddTooltipRow("VMA Blocks", std::format("{} ({} blocks)", FormatBytes(s.vmaBlockBytes), s.vmaBlockCount));
                if (s.vmaBlockBytes > s.vmaAllocatedBytes) {
                    const uint64_t unused = s.vmaBlockBytes - s.vmaAllocatedBytes;
                    AddTooltipRow("VMA Unused / Slack", std::format("{} ({})", FormatBytes(unused), FormatPercent(unused, s.vmaBlockBytes)));
                }
                AddTooltipRow("Tracked Images", std::format("{} ({})", FormatBytes(s.trackedGpuImageBytes), s.trackedGpuImageCount));
                AddTooltipRow("Tracked Buffers", std::format("{} ({})", FormatBytes(s.trackedGpuBufferBytes), s.trackedGpuBufferCount));
                if (s.trackedGpuHostMappedBufferBytes > 0) {
                    AddTooltipRow("  Host-Mapped Mirrors", FormatBytes(s.trackedGpuHostMappedBufferBytes));
                }
                ImGui::EndTable();
            }

            if (!s.gpuHeaps.empty()) {
                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();

                if (ImGui::BeginTable("##GpuHeapsTip", 2, ImGuiTableFlags_SizingFixedFit)) {
                    for (const auto& h : s.gpuHeaps) {
                        const std::string label = std::format("Heap {} ({})", h.heapIndex, h.isDeviceLocal ? "VRAM" : "Host");
                        const std::string val = std::format("{} / {} (VMA {})",
                            FormatBytes(h.usageBytes),
                            FormatBytes(h.budgetBytes > 0 ? h.budgetBytes : h.heapSizeBytes),
                            FormatBytes(h.vmaAllocatedBytes));
                        AddTooltipRow(label.c_str(), val);
                    }
                    ImGui::EndTable();
                }
            }

            ImGui::EndTooltip();
        }
        EndStyledTooltip();
    }

    void MemoryView::DrawAllocationTooltip(
        const char* title,
        const char* subtitle,
        uint64_t bytes,
        uint64_t auxBytes,
        uint32_t count,
        uint64_t totalRefBytes,
        bool isCpuTab)
    {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;

        BeginStyledTooltip();
        if (ImGui::BeginTooltip()) {
            {
                Syn::UI::ScopedFont titleFont(theme.fonts.semiBold);
                ImGui::TextColored(p.textPrimary, "%s", title ? title : "");
            }
            if (subtitle && subtitle[0] != '\0') {
                ImGui::TextColored(p.textMuted, "%s", subtitle);
            }

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            if (ImGui::BeginTable("##AllocTipGrid", 2, ImGuiTableFlags_SizingFixedFit)) {
                AddTooltipRow("Allocated", std::format("{} ({})", FormatBytes(bytes), FormatExactBytes(bytes)), true);
                AddTooltipRow("Share of Domain", FormatPercent(bytes, totalRefBytes));

                if (auxBytes > 0) {
                    if (isCpuTab) {
                        const uint64_t primaryBytes = (bytes > auxBytes) ? (bytes - auxBytes) : 0;
                        AddTooltipRow("Dense / Primary Data", std::format("{} ({})", FormatBytes(primaryBytes), FormatPercent(primaryBytes, bytes)));
                        AddTooltipRow("Sparse / Aux Data", std::format("{} ({})", FormatBytes(auxBytes), FormatPercent(auxBytes, bytes)));
                    } else {
                        const uint64_t deviceBytes = (bytes > auxBytes) ? (bytes - auxBytes) : 0;
                        AddTooltipRow("Device-Local GPU", FormatBytes(deviceBytes));
                        AddTooltipRow("Host-Mapped Mirror", FormatBytes(auxBytes));
                    }
                }

                if (count > 0) {
                    AddTooltipRow(isCpuTab ? "Items / Entities" : "Allocations / Copies", std::to_string(count));
                }

                ImGui::EndTable();
            }

            ImGui::EndTooltip();
        }
        EndStyledTooltip();
    }
}
