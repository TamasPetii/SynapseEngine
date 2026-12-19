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
#include "Editor/Widgets/CardWidget.h"
#include "Editor/Widgets/SurfaceWidgets.h"
#include "Editor/Widgets/Controls.h"
#include "Engine/Logger/LogUtils.h"
#include <imgui.h>
#include <filesystem>
#include <algorithm>

namespace Syn {

    void LoggerView::Draw(LoggerViewModel& vm)
    {
        const LoggerState& state = vm.GetState();

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8, 8));
        ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;

        if (ImGui::Begin(SYN_ICON_TERMINAL " Output Log", nullptr, windowFlags))
        {
            auto getCardState = [this](const char* name) -> bool& {
                std::string key(name);
                if (_cardStates.find(key) == _cardStates.end()) _cardStates[key] = true;
                return _cardStates[key];
                };

            float windowBottomY = ImGui::GetWindowPos().y + ImGui::GetWindowSize().y - ImGui::GetStyle().WindowPadding.y;

            constexpr const char* CardLogTitle = "Engine Logs";
            if (Syn::UI::BeginCard(CardLogTitle, SYN_ICON_LIST, getCardState(CardLogTitle))) {

                RenderTopBar(vm, state);

                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();

                float currentY = ImGui::GetCursorScreenPos().y;
                float tableHeight = windowBottomY - currentY - 8.0f;
                if (tableHeight < 100.0f) tableHeight = 100.0f;

                RenderLogTable(state, tableHeight);
            }
            Syn::UI::EndCard();
        }
        ImGui::End();
        ImGui::PopStyleVar();
    }

    void LoggerView::RenderTopBar(LoggerViewModel& vm, const LoggerState& state)
    {
        auto DrawFilterToggle = [&](const char* label, LogLevel level, bool& currentVal) {
            const auto& p = Syn::UI::GetTheme().palette;
            ImGui::PushStyleColor(ImGuiCol_Text, currentVal ? GetColorForLevel(level) : p.textMuted);
            ImGui::PushStyleColor(ImGuiCol_Button, currentVal ? Syn::UI::WithAlpha(GetColorForLevel(level), 0.10f) : ImVec4(0, 0, 0, 0));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(1, 1, 1, 0.08f));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(1, 1, 1, 0.15f));
            ImGui::PushStyleColor(ImGuiCol_Border, currentVal ? Syn::UI::WithAlpha(GetColorForLevel(level), 0.35f) : ImVec4(0, 0, 0, 0));

            if (ImGui::Button(label)) {
                bool newVal = !currentVal;
                vm.Dispatch(LoggerToggleLevelIntent{ level, newVal });
            }

            ImGui::PopStyleColor(5);
            };

        bool showInfo = state.filters.showInfo;
        bool showWarn = state.filters.showWarning;
        bool showError = state.filters.showError;
        bool showCrit = state.filters.showCritical;

        DrawFilterToggle("Info", LogLevel::Info, showInfo); ImGui::SameLine();
        DrawFilterToggle("Warn", LogLevel::Warning, showWarn); ImGui::SameLine();
        DrawFilterToggle("Error", LogLevel::Error, showError); ImGui::SameLine();
        DrawFilterToggle("Crit", LogLevel::Critical, showCrit);

        ImGui::SameLine(0, 12.0f);

        char searchBuffer[256];
        strncpy(searchBuffer, state.filters.searchQuery.c_str(), sizeof(searchBuffer));
        searchBuffer[sizeof(searchBuffer) - 1] = '\0';

        float rightItemsTotalWidth = ImGui::CalcTextSize("Auto-Scroll").x + ImGui::CalcTextSize(SYN_ICON_TRASH " Clear").x + 86.0f;
        float searchWidth = std::max(80.0f, ImGui::GetContentRegionAvail().x - rightItemsTotalWidth);

        if (Syn::UI::SearchInput("##LogSearch", "Filter logs by message or file...", searchBuffer, IM_ARRAYSIZE(searchBuffer), searchWidth)) {
            vm.Dispatch(LoggerSetSearchQueryIntent{ std::string(searchBuffer) });
        }

        ImGui::SameLine();

        bool autoScroll = state.autoScroll;
        if (Syn::UI::Checkbox("Auto-Scroll", &autoScroll)) vm.Dispatch(LoggerSetAutoScrollIntent{ autoScroll });

        ImGui::SameLine();
        if (Syn::UI::BeveledButton(SYN_ICON_TRASH " Clear")) vm.Dispatch(LoggerClearIntent{});
    }

    void LoggerView::RenderLogTable(const LoggerState& state, float tableHeight) {
        const auto& theme = Syn::UI::GetTheme();
        ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(6, 4));

        if (Syn::UI::BeginInsetPanel("LogTableContainer", ImVec2(0, tableHeight))) {

            if (state.filteredLogs.empty()) {
                ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 8.0f);
                ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 8.0f);
                ImGui::TextDisabled("No logs match the current filters.");
            }
            else {
                ImGuiTableFlags flags = ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollY | ImGuiTableFlags_ScrollX | ImGuiTableFlags_PadOuterX | ImGuiTableFlags_RowBg;

                if (ImGui::BeginTable("LogTable", 4, flags)) {
                    ImGui::TableSetupScrollFreeze(0, 1);
                    ImGui::TableSetupColumn("Time", ImGuiTableColumnFlags_WidthFixed, 130.0f);
                    ImGui::TableSetupColumn("Level", ImGuiTableColumnFlags_WidthFixed, 60.0f);
                    ImGui::TableSetupColumn("Source", ImGuiTableColumnFlags_WidthFixed, 150.0f);
                    ImGui::TableSetupColumn("Message", ImGuiTableColumnFlags_WidthStretch);

                    ImGui::TableNextRow(ImGuiTableRowFlags_Headers);
                    for (int column = 0; column < 4; column++) {
                        ImGui::TableSetColumnIndex(column);
                        const char* columnName = ImGui::TableGetColumnName(column);
                        Syn::UI::ScopedFont headerFont(theme.fonts.semiBold);
                        ImGui::PushStyleColor(ImGuiCol_Text, theme.palette.textSecondary);
                        ImGui::TableHeader(columnName);
                        ImGui::PopStyleColor();
                    }

                    {
                        Syn::UI::ScopedFont monoFont(theme.fonts.mono);

                        ImGuiListClipper clipper;
                        clipper.Begin(static_cast<int>(state.filteredLogs.size()));

                        while (clipper.Step()) {
                            for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; row++) {
                                const auto& log = state.filteredLogs[row];

                                ImGui::TableNextRow();
                                ImGui::PushStyleColor(ImGuiCol_Text, GetColorForLevel(log.level));

                                ImGui::TableNextColumn();
                                ImGui::TextUnformatted(LogUtils::FormatTime(log.time).c_str());

                                ImGui::TableNextColumn();
                                ImGui::TextUnformatted(LogUtils::LevelToString(log.level).data());

                                ImGui::TableNextColumn();
                                std::string filenameStr = std::filesystem::path(std::string(log.file)).filename().string();
                                ImGui::Text("%s:%d", filenameStr.c_str(), log.line);

                                ImGui::TableNextColumn();

                                std::string singleLineMsg = std::string(log.message.data(), log.message.length());
                                std::replace(singleLineMsg.begin(), singleLineMsg.end(), '\n', ' ');

                                ImGui::TextUnformatted(singleLineMsg.c_str());

                                if (ImGui::IsItemHovered() && log.message.find('\n') != std::string::npos) {
                                    ImGui::BeginTooltip();
                                    ImGui::TextUnformatted(log.message.data());
                                    ImGui::EndTooltip();
                                }

                                ImGui::PopStyleColor();
                            }
                        }
                    }

                    if (state.autoScroll && ImGui::GetScrollY() >= ImGui::GetScrollMaxY()) {
                        ImGui::SetScrollHereY(1.0f);
                    }

                    ImGui::EndTable();
                }
            }
        }
        Syn::UI::EndInsetPanel();
        ImGui::PopStyleVar();
    }

    ImVec4 LoggerView::GetColorForLevel(LogLevel level) const {
        const auto& p = Syn::UI::GetTheme().palette;
        switch (level) {
        case LogLevel::Info:     return p.textPrimary;
        case LogLevel::Warning:  return p.warning;
        case LogLevel::Error:    return p.error;
        case LogLevel::Critical: return p.critical;
        default:                 return p.textPrimary;
        }
    }
}