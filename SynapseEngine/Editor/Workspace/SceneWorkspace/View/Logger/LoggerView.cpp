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

#include "LoggerView.h"
#include "Editor/Manager/EditorIcons.h"
#include "Editor/Style/EditorTheme.h"
#include "Editor/Style/DrawPrimitives.h"
#include "Editor/Widgets/CardWidget.h"
#include "Editor/Widgets/SurfaceWidgets.h"
#include "Editor/Widgets/Controls.h"
#include "Engine/Logger/LogUtils.h"

#include <imgui.h>
#include <imgui_internal.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <format>

namespace Syn {

    namespace {
        void BeginStyledPopup() {
            const auto& p = Syn::UI::GetTheme().palette;
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.0f, 8.0f));
            ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 7.0f);
            ImGui::PushStyleColor(ImGuiCol_PopupBg, p.bgPopup);
            ImGui::PushStyleColor(ImGuiCol_Border, p.borderControl);
        }

        void EndStyledPopup() {
            ImGui::PopStyleColor(2);
            ImGui::PopStyleVar(2);
        }

        void AddTooltipRow(const char* label, const std::string& value, const ImVec4* customColor = nullptr) {
            const auto& theme = Syn::UI::GetTheme();
            const auto& p = theme.palette;
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::TextColored(p.textMuted, "%s", label);
            ImGui::TableSetColumnIndex(1);
            {
                Syn::UI::ScopedFont mono(theme.fonts.mono);
                ImGui::TextColored(customColor ? *customColor : p.textSecondary, "%s", value.c_str());
            }
        }
    }

    void LoggerView::Draw(LoggerViewModel& vm) {
        const LoggerState& state = vm.GetState();

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));
        const ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;

        if (ImGui::Begin(SYN_ICON_TERMINAL " Output Log", nullptr, windowFlags)) {
            auto getCardState = [this](const char* name) -> bool& {
                std::string key(name);
                if (_cardStates.find(key) == _cardStates.end()) _cardStates[key] = true;
                return _cardStates[key];
            };

            const float mainContentBottomY = ImGui::GetWindowPos().y + ImGui::GetWindowContentRegionMax().y;

            RenderTopBar(vm, state);

            ImGui::Spacing();

            constexpr const char* CardLogTitle = "Engine Logs";
            if (Syn::UI::BeginCard(CardLogTitle, SYN_ICON_TERMINAL, getCardState(CardLogTitle))) {
                const LoggerEntry* selectedEntry = state.settings.showDetailPane ? vm.FindSelectedEntry() : nullptr;
                const float availH = std::max(80.0f, mainContentBottomY - ImGui::GetCursorScreenPos().y - 12.0f);

                if (selectedEntry && availH > 160.0f) {
                    const float detailH = std::clamp(availH * 0.30f, 76.0f, 130.0f);
                    const float tableH = std::max(72.0f, availH - detailH - 6.0f);
                    RenderLogTable(vm, state, tableH);
                    ImGui::Spacing();
                    RenderDetailPane(vm, *selectedEntry, detailH);
                } else {
                    RenderLogTable(vm, state, availH);
                }
            }
            Syn::UI::EndCard();
        }
        ImGui::End();
        ImGui::PopStyleVar();
    }

    void LoggerView::RenderTopBar(LoggerViewModel& vm, const LoggerState& state) {
        const float barH = ImGui::GetFrameHeight();
        const ImVec2 btnSize(barH + 2.0f, barH);
        constexpr float kGap = 3.0f;

        ImGui::BeginChild("##LoggerTopBar", ImVec2(0.0f, barH), false,
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

        // 1. Severity filter pills with live counts
        DrawLevelFilterPill(vm, "##LogInfo", SYN_ICON_INFO_CIRCLE, "Info",
            LogLevel::Info, state.filters.showInfo, state.counts.info);
        ImGui::SameLine(0.0f, kGap);

        DrawLevelFilterPill(vm, "##LogWarn", SYN_ICON_EXCLAMATION_TRIANGLE, "Warning",
            LogLevel::Warning, state.filters.showWarning, state.counts.warning);
        ImGui::SameLine(0.0f, kGap);

        DrawLevelFilterPill(vm, "##LogErr", SYN_ICON_TIMES_CIRCLE, "Error",
            LogLevel::Error, state.filters.showError, state.counts.error);
        ImGui::SameLine(0.0f, kGap);

        DrawLevelFilterPill(vm, "##LogCrit", SYN_ICON_BUG, "Critical",
            LogLevel::Critical, state.filters.showCritical, state.counts.critical);

        ImGui::SameLine(0.0f, 8.0f);

        // 2. Search bar sharing space with right-side toolbar icon buttons
        const float rightButtonsW = (btnSize.x * 6.0f) + (kGap * 5.0f);
        const float availForSearch = ImGui::GetContentRegionAvail().x - rightButtonsW - 8.0f;

        if (availForSearch >= 64.0f) {
            char searchBuffer[256];
            std::strncpy(searchBuffer, state.filters.searchQuery.c_str(), sizeof(searchBuffer));
            searchBuffer[sizeof(searchBuffer) - 1] = '\0';

            if (Syn::UI::SearchInput("##LogSearch", "Filter logs by message or source...",
                searchBuffer, sizeof(searchBuffer), availForSearch)) {
                vm.Dispatch(LoggerSetSearchQueryIntent{ std::string(searchBuffer) });
            }
            ImGui::SameLine(0.0f, 8.0f);
        }

        // 3. Action icons (Collapse, Auto-Scroll, Pause, Copy, Clear, Settings)
        if (Syn::UI::IconButton("##LogCollapse", SYN_ICON_LAYER_GROUP,
            state.settings.collapseDuplicates ? "Collapse Duplicates: ON" : "Collapse Duplicate Messages",
            state.settings.collapseDuplicates, btnSize)) {
            vm.Dispatch(LoggerSetCollapseDuplicatesIntent{ !state.settings.collapseDuplicates });
        }

        ImGui::SameLine(0.0f, kGap);
        if (Syn::UI::IconButton("##LogAutoScroll", SYN_ICON_ARROW_DOWN,
            state.settings.autoScroll ? "Auto-Scroll: ON" : "Auto-Scroll: OFF",
            state.settings.autoScroll, btnSize)) {
            vm.Dispatch(LoggerSetAutoScrollIntent{ !state.settings.autoScroll });
        }

        ImGui::SameLine(0.0f, kGap);
        const bool isPaused = state.settings.pauseUpdates;
        if (Syn::UI::IconButton("##LogPause", isPaused ? SYN_ICON_PLAY : SYN_ICON_PAUSE,
            isPaused ? "Resume incoming logs" : "Pause incoming logs",
            isPaused, btnSize)) {
            vm.Dispatch(LoggerSetPauseIntent{ !isPaused });
        }

        ImGui::SameLine(0.0f, kGap);
        const bool showCopied = (ImGui::GetTime() < _copiedFeedbackUntil);
        if (Syn::UI::IconButton("##LogCopyAll",
            showCopied ? SYN_ICON_CHECK : SYN_ICON_COPY,
            showCopied ? "Copied filtered logs!" : "Copy all filtered logs",
            showCopied, btnSize)) {
            const std::string text = vm.GenerateClipboardExport();
            ImGui::SetClipboardText(text.c_str());
            _copiedFeedbackUntil = ImGui::GetTime() + 1.6;
        }

        ImGui::SameLine(0.0f, kGap);
        if (Syn::UI::IconButton("##LogClear", SYN_ICON_TRASH, "Clear logs", false, btnSize)) {
            vm.Dispatch(LoggerClearIntent{});
            _lastScrolledVersion = 0;
        }

        ImGui::SameLine(0.0f, kGap);
        if (Syn::UI::IconButton("##LogSettings", SYN_ICON_COG, "Output Log Settings", false, btnSize)) {
            ImGui::OpenPopup("LoggerSettingsPopup");
        }
        RenderSettingsPopup(vm, state);

        ImGui::EndChild();
    }

    void LoggerView::DrawLevelFilterPill(LoggerViewModel& vm, const char* id, const char* icon,
        const char* name, LogLevel level, bool active, uint32_t count)
    {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;
        const float h = ImGui::GetFrameHeight();
        const float rounding = theme.metrics.controlRounding;

        const std::string countStr = (count > 9999) ? "9999+" : std::to_string(count);
        const float iconSlotW = 16.0f;
        float countW = 0.0f;
        {
            Syn::UI::ScopedFont mono(theme.fonts.mono);
            countW = ImGui::CalcTextSize(countStr.c_str()).x;
        }

        constexpr float kPadX = 7.0f;
        constexpr float kIconGap = 5.0f;
        const float totalW = kPadX + iconSlotW + kIconGap + countW + kPadX;

        const ImVec2 min = ImGui::GetCursorScreenPos();
        const ImVec2 max(min.x + totalW, min.y + h);

        const bool clicked = ImGui::InvisibleButton(id, ImVec2(totalW, h));
        const bool hovered = ImGui::IsItemHovered();
        const bool held = ImGui::IsItemActive();

        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec4 levelCol = GetColorForLevel(level);
        const ImVec4 activeIconCol = (level == LogLevel::Info) ? p.accentText : levelCol;

        if (active) {
            const ImVec4 bgTop = held ? p.bgControlActive : (hovered ? p.bgControlHover : p.bgControl);
            const ImVec4 bgBot = held ? p.bgInset : p.bgSurface;
            const ImVec4 borderCol = (level == LogLevel::Info)
                ? (hovered ? p.borderControl : p.borderDark)
                : Syn::UI::WithAlpha(levelCol, hovered ? 0.65f : 0.42f);

            Syn::UI::DrawBeveledPanel(dl, min, max,
                Syn::UI::ToU32(bgTop), Syn::UI::ToU32(bgBot), Syn::UI::ToU32(borderCol),
                rounding, ImDrawFlags_RoundCornersAll, !held);
        } else {
            Syn::UI::DrawInsetWell(dl, min, max,
                Syn::UI::ToU32(hovered ? p.bgInsetHover : p.bgInset),
                Syn::UI::ToU32(hovered ? p.borderControl : p.borderDark),
                rounding);
        }

        // Ink-centered severity icon
        const float iconStartX = min.x + kPadX;
        const ImVec2 rawIconSize = ImGui::CalcTextSize(icon);
        ImVec2 iconPos(
            iconStartX + (iconSlotW - rawIconSize.x) * 0.5f,
            min.y + (h - rawIconSize.y) * 0.5f
        );
        unsigned int cp = 0;
        const int bytes = ImTextCharFromUtf8(&cp, icon, nullptr);
        if (bytes > 0 && icon[bytes] == '\0' && cp != 0) {
            if (ImFontBaked* baked = ImGui::GetFontBaked()) {
                if (const ImFontGlyph* g = baked->FindGlyphNoFallback(static_cast<ImWchar>(cp))) {
                    iconPos.x = std::floor(iconStartX + iconSlotW * 0.5f - (g->X0 + g->X1) * 0.5f);
                    iconPos.y = std::floor(min.y + h * 0.5f - (g->Y0 + g->Y1) * 0.5f);
                }
            }
        }

        const ImVec4 iconCol = active ? activeIconCol : Syn::UI::WithAlpha(p.textMuted, 0.55f);
        dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), iconPos, Syn::UI::ToU32(iconCol), icon);

        // Monospace count
        {
            Syn::UI::ScopedFont mono(theme.fonts.mono);
            const ImVec2 cSize = ImGui::CalcTextSize(countStr.c_str());
            const ImVec4 textCol = active
                ? ((count > 0) ? p.textPrimary : p.textSecondary)
                : Syn::UI::WithAlpha(p.textMuted, 0.60f);
            dl->AddText(
                ImGui::GetFont(),
                ImGui::GetFontSize(),
                ImVec2(std::floor(iconStartX + iconSlotW + kIconGap), std::floor(min.y + (h - cSize.y) * 0.5f)),
                Syn::UI::ToU32(textCol),
                countStr.c_str()
            );
        }

        if (hovered) {
            ImGui::SetTooltip("%s %s logs (%u)", active ? "Hide" : "Show", name, count);
        }

        if (clicked) {
            vm.Dispatch(LoggerToggleLevelIntent{ level, !active });
        }
    }

    void LoggerView::RenderSettingsPopup(LoggerViewModel& vm, const LoggerState& state) {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;

        BeginStyledPopup();
        ImGui::SetNextWindowSizeConstraints(ImVec2(250.0f, 0.0f), ImVec2(320.0f, 440.0f));
        if (ImGui::BeginPopup("LoggerSettingsPopup")) {
            {
                Syn::UI::ScopedFont titleFont(theme.fonts.semiBold);
                ImGui::TextColored(p.textPrimary, "Output Log Settings");
            }
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            ImGui::TextColored(p.textMuted, "Visible Columns");
            ImGui::Spacing();

            bool showTime = state.settings.showTimestamp;
            if (Syn::UI::Checkbox("Timestamp", &showTime)) {
                vm.Dispatch(LoggerSetShowTimestampIntent{ showTime });
            }

            bool showLevel = state.settings.showLevel;
            if (Syn::UI::Checkbox("Level", &showLevel)) {
                vm.Dispatch(LoggerSetShowLevelIntent{ showLevel });
            }

            bool showSource = state.settings.showSource;
            if (Syn::UI::Checkbox("Source (File:Line)", &showSource)) {
                vm.Dispatch(LoggerSetShowSourceIntent{ showSource });
            }

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            ImGui::TextColored(p.textMuted, "Behavior");
            ImGui::Spacing();

            bool collapse = state.settings.collapseDuplicates;
            if (Syn::UI::Checkbox("Collapse Duplicate Messages", &collapse)) {
                vm.Dispatch(LoggerSetCollapseDuplicatesIntent{ collapse });
            }

            bool autoScroll = state.settings.autoScroll;
            if (Syn::UI::Checkbox("Auto-Scroll to Latest", &autoScroll)) {
                vm.Dispatch(LoggerSetAutoScrollIntent{ autoScroll });
            }

            bool showDetails = state.settings.showDetailPane;
            if (Syn::UI::Checkbox("Show Selected Log Details", &showDetails)) {
                vm.Dispatch(LoggerSetShowDetailPaneIntent{ showDetails });
            }

            bool pauseUpdates = state.settings.pauseUpdates;
            if (Syn::UI::Checkbox("Pause Incoming Logs", &pauseUpdates)) {
                vm.Dispatch(LoggerSetPauseIntent{ pauseUpdates });
            }

            bool caseSens = state.filters.caseSensitive;
            if (Syn::UI::Checkbox("Case-Sensitive Search", &caseSens)) {
                vm.Dispatch(LoggerSetCaseSensitiveIntent{ caseSens });
            }

            ImGui::EndPopup();
        }
        EndStyledPopup();
    }

    void LoggerView::RenderLogTable(LoggerViewModel& vm, const LoggerState& state, float tableHeight) {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;

        const bool showTime = state.settings.showTimestamp;
        const bool showLevel = state.settings.showLevel;
        const bool showSource = state.settings.showSource;
        const int columnCount = (showTime ? 1 : 0) + (showLevel ? 1 : 0) + (showSource ? 1 : 0) + 1;

        const ImGuiWindowFlags insetFlags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;
        if (Syn::UI::BeginInsetPanel("LogTableContainer", ImVec2(0.0f, tableHeight), ImVec2(6.0f, 6.0f), insetFlags)) {
            if (state.filteredLogs.empty()) {
                const bool hasFilters = !state.filters.searchQuery.empty() ||
                    !state.filters.showInfo || !state.filters.showWarning ||
                    !state.filters.showError || !state.filters.showCritical;
                const char* msg = (state.counts.total == 0)
                    ? "No engine logs recorded."
                    : "No logs match the current filters.";

                const ImVec2 textSize = ImGui::CalcTextSize(msg);
                const ImVec2 avail = ImGui::GetContentRegionAvail();
                ImGui::SetCursorPos(ImVec2(
                    std::max(12.0f, (avail.x - textSize.x) * 0.5f),
                    std::max(16.0f, (avail.y - textSize.y) * 0.42f)
                ));
                ImGui::TextColored(p.textMuted, "%s", msg);

                if (hasFilters && state.counts.total > 0) {
                    const char* resetLbl = "Reset Filters";
                    const float btnW = ImGui::CalcTextSize(resetLbl).x + 24.0f;
                    ImGui::SetCursorPosX(std::max(12.0f, (avail.x - btnW) * 0.5f));
                    if (Syn::UI::BeveledButton(resetLbl, ImVec2(btnW, 0.0f))) {
                        vm.Dispatch(LoggerSetSearchQueryIntent{ "" });
                        vm.Dispatch(LoggerToggleLevelIntent{ LogLevel::Info, true });
                        vm.Dispatch(LoggerToggleLevelIntent{ LogLevel::Warning, true });
                        vm.Dispatch(LoggerToggleLevelIntent{ LogLevel::Error, true });
                        vm.Dispatch(LoggerToggleLevelIntent{ LogLevel::Critical, true });
                    }
                }
            } else {
                const ImGuiTableFlags flags =
                    ImGuiTableFlags_BordersInnerV |
                    ImGuiTableFlags_PadOuterX |
                    ImGuiTableFlags_Resizable |
                    ImGuiTableFlags_ScrollY |
                    ImGuiTableFlags_SizingStretchProp |
                    ImGuiTableFlags_NoSavedSettings;

                ImGui::PushStyleColor(ImGuiCol_TableHeaderBg, p.bgInset);
                ImGui::PushStyleColor(ImGuiCol_TableBorderLight, p.borderSubtle);
                ImGui::PushStyleColor(ImGuiCol_TableBorderStrong, p.borderDark);
                ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(8.0f, 3.0f));

                // Unique table ID per column layout so ImGui column metrics stay clean when toggling columns
                const std::string tableId = std::format("##LogTable_{}{}{}",
                    showTime ? 1 : 0, showLevel ? 1 : 0, showSource ? 1 : 0);

                const ImVec2 tableOuterSize(0.0f, std::max(40.0f, ImGui::GetContentRegionAvail().y));
                if (ImGui::BeginTable(tableId.c_str(), columnCount, flags, tableOuterSize)) {
                    ImGui::TableSetupScrollFreeze(0, 1);

                    if (showTime)   ImGui::TableSetupColumn("Time", ImGuiTableColumnFlags_WidthFixed, 108.0f);
                    if (showLevel)  ImGui::TableSetupColumn("Level", ImGuiTableColumnFlags_WidthFixed, 68.0f);
                    if (showSource) ImGui::TableSetupColumn("Source", ImGuiTableColumnFlags_WidthFixed, 175.0f);
                    ImGui::TableSetupColumn("Message", ImGuiTableColumnFlags_WidthStretch, 1.0f);

                    ImGui::TableNextRow(ImGuiTableRowFlags_Headers);
                    for (int col = 0; col < columnCount; ++col) {
                        ImGui::TableSetColumnIndex(col);
                        Syn::UI::ScopedFont headerFont(theme.fonts.semiBold);
                        ImGui::PushStyleColor(ImGuiCol_Text, p.textSecondary);
                        ImGui::TableHeader(ImGui::TableGetColumnName(col));
                        ImGui::PopStyleColor();
                    }

                    const auto& logs = state.filteredLogs;
                    constexpr float kRowH = 22.0f;

                    ImGuiListClipper clipper;
                    clipper.Begin(static_cast<int>(logs.size()));
                    while (clipper.Step()) {
                        for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row) {
                            const LoggerEntry& entry = logs[row];
                            const bool isSelected = (state.selectedEntryId == entry.id);
                            const ImVec4 levelCol = GetColorForLevel(entry.level);

                            ImGui::TableNextRow(ImGuiTableRowFlags_None, kRowH);
                            ImGui::PushID(row);

                            int colIdx = 0;
                            ImGui::TableSetColumnIndex(colIdx);
                            const float firstColX = ImGui::GetCursorPosX();
                            const float rowStartY = ImGui::GetCursorPosY();
                            const float textOffsetY = std::max(0.0f, (kRowH - ImGui::GetTextLineHeight()) * 0.5f);

                            // Subtle level-tinted row highlight for warnings / errors / criticals
                            if (!isSelected && entry.level != LogLevel::Info) {
                                const float alpha = (entry.level == LogLevel::Critical) ? 0.12f
                                    : (entry.level == LogLevel::Error ? 0.08f : 0.05f);
                                ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, Syn::UI::WithAlphaU32(levelCol, alpha));
                            }

                            ImGui::PushStyleColor(ImGuiCol_Header, Syn::UI::WithAlpha(p.accent, 0.24f));
                            ImGui::PushStyleColor(ImGuiCol_HeaderHovered, p.bgSurfaceHover);
                            ImGui::PushStyleColor(ImGuiCol_HeaderActive, Syn::UI::WithAlpha(p.accentActive, 0.30f));

                            const bool clicked = ImGui::Selectable("##LogRowSel", isSelected,
                                ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap,
                                ImVec2(0.0f, kRowH));
                            const bool hovered = ImGui::IsItemHovered();
                            const bool rightClicked = hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Right);

                            ImGui::PopStyleColor(3);

                            if (clicked || rightClicked) {
                                const uint64_t nextSel = (clicked && isSelected) ? 0 : entry.id;
                                vm.Dispatch(LoggerSelectEntryIntent{ rightClicked ? entry.id : nextSel });
                            }

                            BeginStyledPopup();
                            if (ImGui::BeginPopupContextItem("##LogRowCtx")) {
                                DrawEntryContextMenu(vm, entry);
                                ImGui::EndPopup();
                            }
                            EndStyledPopup();

                            if (hovered) {
                                DrawEntryTooltip(entry);
                            }

                            // Render columns in order
                            bool isFirstCol = true;
                            auto moveToCol = [&]() {
                                if (isFirstCol) {
                                    ImGui::SetCursorPos(ImVec2(firstColX, rowStartY + textOffsetY));
                                    isFirstCol = false;
                                } else {
                                    ImGui::TableSetColumnIndex(++colIdx);
                                    ImGui::SetCursorPosY(rowStartY + textOffsetY);
                                }
                            };

                            if (showTime) {
                                moveToCol();
                                Syn::UI::ScopedFont mono(theme.fonts.mono);
                                ImGui::TextColored(p.textMuted, "%s", entry.timeShort.c_str());
                            }

                            if (showLevel) {
                                moveToCol();
                                const ImVec4 tagCol = (entry.level == LogLevel::Info) ? p.textSecondary : levelCol;
                                Syn::UI::ScopedFont mono(theme.fonts.mono);
                                ImGui::TextColored(tagCol, "%s", GetShortLevelTag(entry.level));
                            }

                            if (showSource) {
                                moveToCol();
                                Syn::UI::ScopedFont mono(theme.fonts.mono);
                                ImGui::TextColored(p.textMuted, "%s", entry.sourceShort.c_str());
                            }

                            // Message column (always visible)
                            moveToCol();
                            if (entry.duplicateCount > 1) {
                                const std::string badge = std::format("x{}", entry.duplicateCount);
                                ImDrawList* dl = ImGui::GetWindowDrawList();
                                const ImVec2 bPos = ImGui::GetCursorScreenPos();
                                float pillW = 0.0f;
                                float pillH = ImGui::GetTextLineHeight();
                                {
                                    Syn::UI::ScopedFont mono(theme.fonts.mono);
                                    const ImVec2 ts = ImGui::CalcTextSize(badge.c_str());
                                    pillW = ts.x + 10.0f;
                                    const ImVec2 pMin(bPos.x, bPos.y);
                                    const ImVec2 pMax(bPos.x + pillW, bPos.y + pillH);
                                    dl->AddRectFilled(pMin, pMax, Syn::UI::ToU32(p.bgControl), 4.0f);
                                    dl->AddRect(pMin, pMax, Syn::UI::ToU32(p.borderSubtle), 4.0f, 0, 1.0f);
                                    dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(),
                                        ImVec2(std::floor(pMin.x + 5.0f), std::floor(pMin.y + (pillH - ts.y) * 0.5f)),
                                        Syn::UI::ToU32(p.textPrimary), badge.c_str());
                                }
                                ImGui::Dummy(ImVec2(pillW, pillH));
                                ImGui::SameLine(0.0f, 6.0f);
                                ImGui::SetCursorPosY(rowStartY + textOffsetY);
                            }

                            {
                                Syn::UI::ScopedFont mono(theme.fonts.mono);
                                const ImVec4 msgCol = (entry.level == LogLevel::Info)
                                    ? (isSelected || hovered ? p.textPrimary : ImVec4(0.865f, 0.850f, 0.830f, 1.0f))
                                    : levelCol;
                                ImGui::TextColored(msgCol, "%s", entry.singleLineMessage.c_str());
                            }

                            ImGui::PopID();
                        }
                    }

                    // Reliable auto-scroll whenever new log entries arrive
                    if (state.settings.autoScroll && state.version != _lastScrolledVersion) {
                        ImGui::SetScrollHereY(1.0f);
                        _lastScrolledVersion = state.version;
                    }

                    ImGui::EndTable();
                }

                ImGui::PopStyleVar();
                ImGui::PopStyleColor(3);
            }
        }
        Syn::UI::EndInsetPanel();
    }

    void LoggerView::RenderDetailPane(LoggerViewModel& vm, const LoggerEntry& entry, float detailHeight) {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;
        const ImVec4 levelCol = GetColorForLevel(entry.level);

        const ImGuiWindowFlags insetFlags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;
        if (Syn::UI::BeginInsetPanel("LogDetailPane", ImVec2(0.0f, detailHeight), ImVec2(10.0f, 7.0f), insetFlags)) {
            constexpr float kHeaderH = 22.0f;
            constexpr float kIconSlotW = 16.0f;
            const ImVec2 headerMin = ImGui::GetCursorScreenPos();
            const float headerStartY = ImGui::GetCursorPosY();
            ImDrawList* dl = ImGui::GetWindowDrawList();

            // Ink-centered severity icon aligned dead-center with header midline
            const char* icon = GetIconForLevel(entry.level);
            const ImVec2 rawIconSize = ImGui::CalcTextSize(icon);
            ImVec2 iconPos(
                headerMin.x + (kIconSlotW - rawIconSize.x) * 0.5f,
                headerMin.y + (kHeaderH - rawIconSize.y) * 0.5f
            );
            unsigned int cp = 0;
            const int bytes = ImTextCharFromUtf8(&cp, icon, nullptr);
            if (bytes > 0 && icon[bytes] == '\0' && cp != 0) {
                if (ImFontBaked* baked = ImGui::GetFontBaked()) {
                    if (const ImFontGlyph* g = baked->FindGlyphNoFallback(static_cast<ImWchar>(cp))) {
                        iconPos.x = std::floor(headerMin.x + kIconSlotW * 0.5f - (g->X0 + g->X1) * 0.5f);
                        iconPos.y = std::floor(headerMin.y + kHeaderH * 0.5f - (g->Y0 + g->Y1) * 0.5f);
                    }
                }
            }
            dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), iconPos, Syn::UI::ToU32(levelCol), icon);
            ImGui::Dummy(ImVec2(kIconSlotW, kHeaderH));

            ImGui::SameLine(0.0f, 6.0f);
            {
                Syn::UI::ScopedFont mono(theme.fonts.mono);
                const float monoOffsetY = std::max(0.0f, (kHeaderH - ImGui::GetTextLineHeight()) * 0.5f);

                ImGui::SetCursorPosY(headerStartY + monoOffsetY);
                ImGui::TextColored(levelCol, "%s", GetShortLevelTag(entry.level));
                ImGui::SameLine(0.0f, 10.0f);
                ImGui::SetCursorPosY(headerStartY + monoOffsetY);
                ImGui::TextColored(p.textMuted, "%s", entry.timeFull.c_str());
                ImGui::SameLine(0.0f, 10.0f);
                ImGui::SetCursorPosY(headerStartY + monoOffsetY);
                ImGui::TextColored(p.textSecondary, "%s", entry.sourceShort.c_str());
                if (entry.duplicateCount > 1) {
                    ImGui::SameLine(0.0f, 8.0f);
                    ImGui::SetCursorPosY(headerStartY + monoOffsetY);
                    ImGui::TextColored(p.accentText, "(x%u)", entry.duplicateCount);
                }
            }

            const ImVec2 smallBtn(kHeaderH, kHeaderH);
            const float rightX = ImGui::GetWindowContentRegionMax().x - (smallBtn.x * 2.0f + 4.0f);
            if (rightX > ImGui::GetCursorPosX() + 8.0f) {
                ImGui::SameLine();
                ImGui::SetCursorPosX(rightX);
            } else {
                ImGui::SameLine(0.0f, 6.0f);
            }
            ImGui::SetCursorPosY(headerStartY);

            if (Syn::UI::IconButton("##DetailCopy", SYN_ICON_COPY, "Copy message", false, smallBtn)) {
                ImGui::SetClipboardText(entry.fullMessage.c_str());
            }
            ImGui::SameLine(0.0f, 4.0f);
            ImGui::SetCursorPosY(headerStartY);
            if (Syn::UI::IconButton("##DetailClose", SYN_ICON_TIMES, "Close details", false, smallBtn)) {
                vm.Dispatch(LoggerSelectEntryIntent{ 0 });
            }

            ImGui::Separator();

            const float bodyH = std::max(24.0f, ImGui::GetContentRegionAvail().y);
            if (ImGui::BeginChild("##LogDetailBody", ImVec2(0.0f, bodyH), false)) {
                Syn::UI::ScopedFont mono(theme.fonts.mono);
                ImGui::PushTextWrapPos(0.0f);
                ImGui::TextColored(p.textPrimary, "%s", entry.fullMessage.c_str());
                ImGui::PopTextWrapPos();
            }
            ImGui::EndChild();
        }
        Syn::UI::EndInsetPanel();
    }

    void LoggerView::DrawEntryTooltip(const LoggerEntry& entry) const {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;
        const ImVec4 levelCol = GetColorForLevel(entry.level);

        BeginStyledPopup();
        ImGui::SetNextWindowSizeConstraints(ImVec2(240.0f, 0.0f), ImVec2(540.0f, 360.0f));
        if (ImGui::BeginTooltip()) {
            {
                Syn::UI::ScopedFont titleFont(theme.fonts.semiBold);
                ImGui::TextColored(levelCol, "%s  %s", GetIconForLevel(entry.level), GetShortLevelTag(entry.level));
            }
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            if (ImGui::BeginTable("##LogTipMeta", 2, ImGuiTableFlags_SizingFixedFit)) {
                AddTooltipRow("Time", entry.timeFull);
                AddTooltipRow("Source", entry.sourceShort, &p.textPrimary);
                if (entry.duplicateCount > 1) {
                    AddTooltipRow("Occurrences", std::to_string(entry.duplicateCount), &p.accentText);
                }
                ImGui::EndTable();
            }

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            {
                Syn::UI::ScopedFont mono(theme.fonts.mono);
                ImGui::PushTextWrapPos(510.0f);
                ImGui::TextColored(p.textPrimary, "%s", entry.fullMessage.c_str());
                ImGui::PopTextWrapPos();
            }

            ImGui::EndTooltip();
        }
        EndStyledPopup();
    }

    void LoggerView::DrawEntryContextMenu(LoggerViewModel& vm, const LoggerEntry& entry) const {
        if (ImGui::MenuItem(SYN_ICON_COPY "  Copy Message")) {
            ImGui::SetClipboardText(entry.fullMessage.c_str());
        }
        if (ImGui::MenuItem(SYN_ICON_COPY "  Copy Full Entry")) {
            const std::string full = std::format("[{}] [{}] [{}] {}",
                entry.timeFull, LogUtils::LevelToString(entry.level), entry.sourceShort, entry.fullMessage);
            ImGui::SetClipboardText(full.c_str());
        }
        if (ImGui::MenuItem(SYN_ICON_COPY "  Copy Source")) {
            ImGui::SetClipboardText(entry.sourceShort.c_str());
        }
        ImGui::Separator();
        if (ImGui::MenuItem(SYN_ICON_FILTER "  Filter by Source")) {
            const size_t colon = entry.sourceShort.find(':');
            const std::string fileOnly = (colon == std::string::npos) ? entry.sourceShort : entry.sourceShort.substr(0, colon);
            vm.Dispatch(LoggerSetSearchQueryIntent{ fileOnly });
        }
        ImGui::Separator();
        if (ImGui::MenuItem(SYN_ICON_TRASH "  Clear All Logs")) {
            vm.Dispatch(LoggerClearIntent{});
        }
    }

    ImVec4 LoggerView::GetColorForLevel(LogLevel level) {
        const auto& p = Syn::UI::GetTheme().palette;
        switch (level) {
            case LogLevel::Info:     return p.textPrimary;
            case LogLevel::Warning:  return p.warning;
            case LogLevel::Error:    return p.error;
            case LogLevel::Critical: return p.critical;
            default:                 return p.textPrimary;
        }
    }

    const char* LoggerView::GetIconForLevel(LogLevel level) {
        switch (level) {
            case LogLevel::Info:     return SYN_ICON_INFO_CIRCLE;
            case LogLevel::Warning:  return SYN_ICON_EXCLAMATION_TRIANGLE;
            case LogLevel::Error:    return SYN_ICON_TIMES_CIRCLE;
            case LogLevel::Critical: return SYN_ICON_BUG;
            default:                 return SYN_ICON_INFO_CIRCLE;
        }
    }

    const char* LoggerView::GetShortLevelTag(LogLevel level) {
        switch (level) {
            case LogLevel::Info:     return "INFO";
            case LogLevel::Warning:  return "WARN";
            case LogLevel::Error:    return "ERR";
            case LogLevel::Critical: return "CRIT";
            default:                 return "INFO";
        }
    }
}
