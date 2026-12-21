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

#include "AudioHierarchyView.h"
#include "Editor/Manager/EditorIcons.h"
#include "Editor/Style/EditorTheme.h"
#include "Editor/Style/DrawPrimitives.h"
#include "Editor/Widgets/CardWidget.h"
#include "Editor/Widgets/Controls.h"
#include "Editor/Widgets/ItemCardWidget.h"
#include "Editor/Widgets/ItemCardContainerWidget.h"
#include "Editor/Widgets/SurfaceWidgets.h"
#include "Editor/Widgets/ToggleWidget.h"

#include <imgui.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <format>

namespace Syn {
    namespace {
        void BeginStyledPopup() {
            const auto& p = Syn::UI::GetTheme().palette;
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.0f, 9.0f));
            ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 7.0f);
            ImGui::PushStyleColor(ImGuiCol_PopupBg, p.bgPopup);
            ImGui::PushStyleColor(ImGuiCol_Border, p.borderControl);
        }

        void EndStyledPopup() {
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

        std::string FormatByteSize(uint64_t bytes) {
            if (bytes == 0) return "-";
            constexpr double kKB = 1024.0;
            constexpr double kMB = kKB * 1024.0;
            constexpr double kGB = kMB * 1024.0;
            if (bytes >= static_cast<uint64_t>(kGB)) return std::format("{:.2f} GB", static_cast<double>(bytes) / kGB);
            if (bytes >= static_cast<uint64_t>(kMB)) return std::format("{:.2f} MB", static_cast<double>(bytes) / kMB);
            if (bytes >= static_cast<uint64_t>(kKB)) return std::format("{:.1f} KB", static_cast<double>(bytes) / kKB);
            return std::format("{} B", bytes);
        }

        std::string FormatDuration(float seconds) {
            if (seconds <= 0.0f) return "0:00";
            const int totalSec = static_cast<int>(std::floor(seconds));
            const int mins = totalSec / 60;
            const int secs = totalSec % 60;
            const int tenths = static_cast<int>(std::floor((seconds - static_cast<float>(totalSec)) * 10.0f));
            if (mins > 0) {
                return std::format("{}:{:02d}", mins, secs);
            }
            return std::format("{}.{}s", secs, tenths);
        }

        std::string FormatSampleRate(uint32_t hz) {
            if (hz == 0) return "-";
            if (hz >= 1000) return std::format("{:.1f} kHz", static_cast<double>(hz) / 1000.0);
            return std::format("{} Hz", hz);
        }

        std::string FormatChannels(uint32_t ch) {
            if (ch == 1) return "Mono";
            if (ch == 2) return "Stereo";
            if (ch == 0) return "-";
            return std::format("{} ch", ch);
        }

        const char* GetSortModeLabel(AudioSortMode mode) {
            switch (mode) {
                case AudioSortMode::NameAsc:        return "Name (A - Z)";
                case AudioSortMode::NameDesc:       return "Name (Z - A)";
                case AudioSortMode::DurationDesc:   return "Duration (Longest)";
                case AudioSortMode::SampleRateDesc: return "Sample Rate (Highest)";
                case AudioSortMode::MemoryDesc:     return "RAM (Largest)";
                case AudioSortMode::IdAsc:          return "ID (Ascending)";
                case AudioSortMode::IdDesc:         return "ID (Descending)";
                default:                            return "Name (A - Z)";
            }
        }
    }

    void AudioHierarchyView::Draw(AudioHierarchyViewModel& vm) {
        const AudioHierarchyState& state = vm.GetState();

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));
        const ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;

        if (ImGui::Begin(SYN_ICON_AUDIO " Audio Resources", nullptr, windowFlags)) {
            auto getCardState = [this](const char* name) -> bool& {
                std::string key(name);
                if (_cardStates.find(key) == _cardStates.end()) _cardStates[key] = true;
                return _cardStates[key];
            };

            const float mainContentBottomY = ImGui::GetWindowPos().y + ImGui::GetWindowContentRegionMax().y;

            RenderTopBar(vm, state);

            ImGui::Spacing();

            constexpr const char* CardAudioTitle = "Audio Clips";
            if (Syn::UI::BeginCard(CardAudioTitle, SYN_ICON_AUDIO, getCardState(CardAudioTitle))) {
                const float gridHeight = std::max(80.0f, mainContentBottomY - ImGui::GetCursorScreenPos().y - 12.0f);
                const ImGuiWindowFlags insetFlags = (state.viewMode == AudioViewMode::List)
                    ? (ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse)
                    : ImGuiWindowFlags_None;

                if (Syn::UI::BeginInsetPanel("AudioGridScroll", ImVec2(0.0f, gridHeight), ImVec2(8.0f, 8.0f), insetFlags)) {
                    if (state.filteredNodes.empty()) {
                        const auto& p = Syn::UI::GetTheme().palette;
                        const bool hasSearch = !state.searchQuery.empty();
                        const char* msg = hasSearch ? "No matching audio clips." : "No audio clips loaded.";
                        const ImVec2 textSize = ImGui::CalcTextSize(msg);
                        const ImVec2 avail = ImGui::GetContentRegionAvail();
                        ImGui::SetCursorPos(ImVec2(
                            std::max(12.0f, (avail.x - textSize.x) * 0.5f),
                            std::max(18.0f, (avail.y - textSize.y) * 0.42f)
                        ));
                        ImGui::TextColored(p.textMuted, "%s", msg);

                        if (hasSearch) {
                            const char* clearLbl = "Clear Search";
                            const float btnW = ImGui::CalcTextSize(clearLbl).x + 24.0f;
                            ImGui::SetCursorPosX(std::max(12.0f, (avail.x - btnW) * 0.5f));
                            if (Syn::UI::BeveledButton(clearLbl, ImVec2(btnW, 0.0f))) {
                                vm.Dispatch(AudioHierarchySetSearchIntent{ "" });
                            }
                        }
                    } else if (state.viewMode == AudioViewMode::Grid) {
                        RenderAudioGrid(vm, state);
                    } else {
                        RenderAudioList(vm, state);
                    }

                    // Click empty space inside panel to deselect
                    if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && ImGui::IsWindowHovered() && !ImGui::IsAnyItemHovered()) {
                        vm.Dispatch(AudioHierarchySelectIntent{ INVALID_AUDIO_ID });
                    }

                    // Right-click empty space context menu
                    BeginStyledPopup();
                    if (ImGui::BeginPopupContextWindow("##AudioListEmptyCtx",
                        ImGuiPopupFlags_MouseButtonRight | ImGuiPopupFlags_NoOpenOverItems)) {
                        if (ImGui::MenuItem(SYN_ICON_SYNC "  Refresh")) {
                            vm.Dispatch(AudioHierarchyRefreshIntent{});
                        }
                        ImGui::EndPopup();
                    }
                    EndStyledPopup();
                }
                Syn::UI::EndInsetPanel();
            }
            Syn::UI::EndCard();
        }
        ImGui::End();
        ImGui::PopStyleVar();
    }

    void AudioHierarchyView::RenderTopBar(AudioHierarchyViewModel& vm, const AudioHierarchyState& state) {
        const float barH = ImGui::GetFrameHeight();
        const ImVec2 btnSize(barH + 2.0f, barH);
        constexpr float kGap = 3.0f;

        ImGui::BeginChild("##AudioTopBar", ImVec2(0.0f, barH), false,
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

        if (Syn::UI::IconButton("##AudioRefresh", SYN_ICON_SYNC, "Refresh audio list", false, btnSize)) {
            vm.Dispatch(AudioHierarchyRefreshIntent{});
        }

        ImGui::SameLine(0.0f, 6.0f);

        const float rightButtonsW = (btnSize.x * 2.0f) + kGap;
        const float searchW = std::max(60.0f, ImGui::GetContentRegionAvail().x - rightButtonsW - 6.0f);

        char searchBuffer[256];
        std::strncpy(searchBuffer, state.searchQuery.c_str(), sizeof(searchBuffer));
        searchBuffer[sizeof(searchBuffer) - 1] = '\0';

        if (Syn::UI::SearchInput("##SearchAudios", "Search audio clips...", searchBuffer, sizeof(searchBuffer), searchW)) {
            vm.Dispatch(AudioHierarchySetSearchIntent{ std::string(searchBuffer) });
        }

        ImGui::SameLine(0.0f, 6.0f);
        const bool isList = (state.viewMode == AudioViewMode::List);
        if (Syn::UI::IconButton("##AudioViewMode",
            isList ? SYN_ICON_TH : SYN_ICON_LIST,
            isList ? "Switch to Grid View" : "Switch to List View",
            false, btnSize)) {
            vm.Dispatch(AudioHierarchySetViewModeIntent{ isList ? AudioViewMode::Grid : AudioViewMode::List });
        }

        ImGui::SameLine(0.0f, kGap);
        if (Syn::UI::IconButton("##AudioSettings", SYN_ICON_COG, "Audio List Settings", false, btnSize)) {
            ImGui::OpenPopup("AudioHierarchySettingsPopup");
        }
        RenderSettingsPopup(vm, state);

        ImGui::EndChild();
    }

    void AudioHierarchyView::RenderSettingsPopup(AudioHierarchyViewModel& vm, const AudioHierarchyState& state) {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;

        BeginStyledPopup();
        ImGui::SetNextWindowSizeConstraints(ImVec2(255.0f, 0.0f), ImVec2(320.0f, 360.0f));
        if (ImGui::BeginPopup("AudioHierarchySettingsPopup")) {
            {
                Syn::UI::ScopedFont titleFont(theme.fonts.semiBold);
                ImGui::TextColored(p.textPrimary, "Audio List Settings");
            }
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            ImGui::TextColored(p.textSecondary, "Thumbnail Size");
            float thumbSize = state.thumbnailSize;
            ImGui::SetNextItemWidth(-1.0f);
            if (Syn::UI::SliderFloat("##AudioThumbSize", &thumbSize, 56.0f, 160.0f, "%.0f px")) {
                vm.Dispatch(AudioHierarchySetThumbnailSizeIntent{ thumbSize });
            }

            ImGui::Spacing();

            ImGui::TextColored(p.textSecondary, "View Mode");
            const float halfW = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
            if (Syn::UI::ToggleButton(SYN_ICON_TH " Grid", state.viewMode == AudioViewMode::Grid, ImVec2(halfW, 28.0f))) {
                vm.Dispatch(AudioHierarchySetViewModeIntent{ AudioViewMode::Grid });
            }
            ImGui::SameLine();
            if (Syn::UI::ToggleButton(SYN_ICON_LIST " List", state.viewMode == AudioViewMode::List, ImVec2(halfW, 28.0f))) {
                vm.Dispatch(AudioHierarchySetViewModeIntent{ AudioViewMode::List });
            }

            ImGui::Spacing();

            ImGui::TextColored(p.textSecondary, "Sort By");
            ImGui::SetNextItemWidth(-1.0f);
            if (ImGui::BeginCombo("##AudioSortMode", GetSortModeLabel(state.sortMode))) {
                constexpr AudioSortMode kModes[] = {
                    AudioSortMode::NameAsc,
                    AudioSortMode::NameDesc,
                    AudioSortMode::DurationDesc,
                    AudioSortMode::SampleRateDesc,
                    AudioSortMode::MemoryDesc,
                    AudioSortMode::IdAsc,
                    AudioSortMode::IdDesc
                };
                for (AudioSortMode mode : kModes) {
                    const bool isSel = (state.sortMode == mode);
                    if (ImGui::Selectable(GetSortModeLabel(mode), isSel)) {
                        vm.Dispatch(AudioHierarchySetSortModeIntent{ mode });
                    }
                    if (isSel) ImGui::SetItemDefaultFocus();
                }
                ImGui::EndCombo();
            }

            ImGui::EndPopup();
        }
        EndStyledPopup();
    }

    void AudioHierarchyView::RenderAudioGrid(AudioHierarchyViewModel& vm, const AudioHierarchyState& state) {
        const auto& entries = state.filteredNodes;
        const auto& p = Syn::UI::GetTheme().palette;

        Syn::UI::ItemCardContainer("AudioGrid", static_cast<int>(entries.size()), state.thumbnailSize,
            [&](int index) {
                const AudioHierarchyNode& entry = entries[index];

                Syn::UI::ItemCardDesc desc;
                desc.id = entry.path.empty() ? entry.name.c_str() : entry.path.c_str();
                desc.title = entry.name.c_str();

                if (entry.hasPreview && state.atlasHandle != InvalidTextureHandle) {
                    desc.texture = state.atlasHandle;
                    desc.uv0 = ImVec2(entry.uv0.x, entry.uv0.y);
                    desc.uv1 = ImVec2(entry.uv1.x, entry.uv1.y);
                } else {
                    desc.texture = InvalidTextureHandle;
                    desc.glyph = SYN_ICON_WAVEFORM;
                    desc.glyphColor = p.accentText;
                }

                desc.selected = (state.selectedAudioId == entry.id);

                desc.events.onClick = [&vm, &entry]() {
                    vm.Dispatch(AudioHierarchySelectIntent{ entry.id });
                };

                desc.events.onDoubleClick = [&vm, &entry]() {
                    vm.Dispatch(AudioHierarchyPlayIntent{ entry.id });
                };

                desc.events.onDragDropSource = [&entry]() {
                    ImGui::SetDragDropPayload("AUDIO_ID", &entry.id, sizeof(uint32_t));
                    ImGui::TextUnformatted(entry.name.c_str());
                };

                desc.events.onContextMenu = [this, &vm, &entry]() {
                    DrawAudioContextMenu(vm, entry);
                };

                desc.events.onTooltip = [this, &entry]() {
                    DrawAudioTooltip(entry);
                };

                Syn::UI::ItemCard(desc, state.thumbnailSize);
            }, 10.0f);
    }

    void AudioHierarchyView::RenderAudioList(AudioHierarchyViewModel& vm, const AudioHierarchyState& state) {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;
        const auto& entries = state.filteredNodes;

        const ImGuiTableFlags flags =
            ImGuiTableFlags_BordersInnerV |
            ImGuiTableFlags_PadOuterX |
            ImGuiTableFlags_Resizable |
            ImGuiTableFlags_Sortable |
            ImGuiTableFlags_ScrollY |
            ImGuiTableFlags_SizingStretchProp |
            ImGuiTableFlags_NoSavedSettings;

        ImGui::PushStyleColor(ImGuiCol_TableHeaderBg, p.bgInset);
        ImGui::PushStyleColor(ImGuiCol_TableBorderLight, p.borderSubtle);
        ImGui::PushStyleColor(ImGuiCol_TableBorderStrong, p.borderDark);
        ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(8.0f, 3.0f));

        const ImVec2 outerSize(0.0f, std::max(40.0f, ImGui::GetContentRegionAvail().y));
        if (ImGui::BeginTable("##AudioListTable", 4, flags, outerSize)) {
            ImGui::TableSetupScrollFreeze(0, 1);
            ImGui::TableSetupColumn("Name",     ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_DefaultSort, 0.50f, 0);
            ImGui::TableSetupColumn("Duration", ImGuiTableColumnFlags_WidthStretch, 0.18f, 1);
            ImGui::TableSetupColumn("Rate",     ImGuiTableColumnFlags_WidthStretch, 0.18f, 2);
            ImGui::TableSetupColumn("RAM",      ImGuiTableColumnFlags_WidthStretch, 0.14f, 3);

            if (ImGuiTableSortSpecs* sortSpecs = ImGui::TableGetSortSpecs()) {
                if (sortSpecs->SpecsDirty) {
                    sortSpecs->SpecsDirty = false;
                    if (sortSpecs->SpecsCount > 0) {
                        const ImGuiTableColumnSortSpecs& spec = sortSpecs->Specs[0];
                        const bool asc = (spec.SortDirection == ImGuiSortDirection_Ascending);
                        switch (spec.ColumnUserID) {
                            case 0: vm.Dispatch(AudioHierarchySetSortModeIntent{ asc ? AudioSortMode::NameAsc : AudioSortMode::NameDesc }); break;
                            case 1: vm.Dispatch(AudioHierarchySetSortModeIntent{ AudioSortMode::DurationDesc }); break;
                            case 2: vm.Dispatch(AudioHierarchySetSortModeIntent{ AudioSortMode::SampleRateDesc }); break;
                            case 3: vm.Dispatch(AudioHierarchySetSortModeIntent{ AudioSortMode::MemoryDesc }); break;
                            default: break;
                        }
                    }
                }
            }

            ImGui::TableNextRow(ImGuiTableRowFlags_Headers);
            for (int col = 0; col < 4; ++col) {
                ImGui::TableSetColumnIndex(col);
                Syn::UI::ScopedFont headerFont(theme.fonts.semiBold);
                ImGui::PushStyleColor(ImGuiCol_Text, p.textSecondary);
                ImGui::TableHeader(ImGui::TableGetColumnName(col));
                ImGui::PopStyleColor();
            }

            constexpr float kRowH = 26.0f;
            constexpr float kThumbSize = 22.0f;

            ImGuiListClipper clipper;
            clipper.Begin(static_cast<int>(entries.size()));
            while (clipper.Step()) {
                for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i) {
                    const AudioHierarchyNode& entry = entries[i];
                    const bool isSelected = (state.selectedAudioId == entry.id);

                    ImGui::TableNextRow(ImGuiTableRowFlags_None, kRowH);
                    ImGui::PushID(static_cast<int>(entry.id));

                    ImGui::TableSetColumnIndex(0);
                    const float col0X = ImGui::GetCursorPosX();
                    const float rowY = ImGui::GetCursorPosY();
                    const float textOffsetY = std::max(0.0f, (kRowH - ImGui::GetTextLineHeight()) * 0.5f);

                    ImGui::PushStyleColor(ImGuiCol_Header, Syn::UI::WithAlpha(p.accent, 0.24f));
                    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, p.bgSurfaceHover);
                    ImGui::PushStyleColor(ImGuiCol_HeaderActive, Syn::UI::WithAlpha(p.accentActive, 0.30f));

                    const bool clicked = ImGui::Selectable("##AudioRowSel", isSelected,
                        ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap | ImGuiSelectableFlags_AllowDoubleClick,
                        ImVec2(0.0f, kRowH));
                    const bool hovered = ImGui::IsItemHovered();
                    const bool rightClicked = hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Right);
                    const bool doubleClicked = clicked && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left);

                    ImGui::PopStyleColor(3);

                    if (doubleClicked) {
                        vm.Dispatch(AudioHierarchyPlayIntent{ entry.id });
                    } else if (clicked || rightClicked) {
                        vm.Dispatch(AudioHierarchySelectIntent{ entry.id });
                    }

                    if (ImGui::BeginDragDropSource()) {
                        ImGui::SetDragDropPayload("AUDIO_ID", &entry.id, sizeof(uint32_t));
                        ImGui::TextUnformatted(entry.name.c_str());
                        ImGui::EndDragDropSource();
                    }

                    BeginStyledPopup();
                    if (ImGui::BeginPopupContextItem("##AudioRowCtx")) {
                        DrawAudioContextMenu(vm, entry);
                        ImGui::EndPopup();
                    }
                    EndStyledPopup();

                    if (hovered) {
                        DrawAudioTooltip(entry);
                    }

                    // Rounded mini waveform thumbnail + filename
                    ImGui::SetCursorPos(ImVec2(col0X + 2.0f, rowY + (kRowH - kThumbSize) * 0.5f));
                    const ImVec2 tMin = ImGui::GetCursorScreenPos();
                    const ImVec2 tMax(tMin.x + kThumbSize, tMin.y + kThumbSize);
                    ImDrawList* dl = ImGui::GetWindowDrawList();
                    if (entry.hasPreview && state.atlasHandle != InvalidTextureHandle) {
                        dl->AddImageRounded(state.atlasHandle, tMin, tMax,
                            ImVec2(entry.uv0.x, entry.uv0.y), ImVec2(entry.uv1.x, entry.uv1.y), IM_COL32_WHITE, 3.0f);
                        dl->AddRect(tMin, tMax, Syn::UI::ToU32(p.borderSubtle), 3.0f, 0, 1.0f);
                    } else {
                        Syn::UI::DrawInsetWell(dl, tMin, tMax, Syn::UI::ToU32(p.bgInset), Syn::UI::ToU32(p.borderDark), 3.0f);
                        const ImVec2 gs = ImGui::CalcTextSize(SYN_ICON_AUDIO);
                        dl->AddText(ImVec2(tMin.x + (kThumbSize - gs.x) * 0.5f, tMin.y + (kThumbSize - gs.y) * 0.5f),
                            Syn::UI::ToU32(p.textMuted), SYN_ICON_AUDIO);
                    }
                    ImGui::Dummy(ImVec2(kThumbSize, kThumbSize));
                    ImGui::SameLine(0.0f, 8.0f);
                    ImGui::SetCursorPosY(rowY + textOffsetY);
                    ImGui::TextColored(isSelected || hovered ? p.textPrimary : p.textSecondary, "%s", entry.name.c_str());

                    ImGui::TableSetColumnIndex(1);
                    ImGui::SetCursorPosY(rowY + textOffsetY);
                    {
                        Syn::UI::ScopedFont mono(theme.fonts.mono);
                        ImGui::TextColored(p.textSecondary, "%s", FormatDuration(entry.durationSeconds).c_str());
                    }

                    ImGui::TableSetColumnIndex(2);
                    ImGui::SetCursorPosY(rowY + textOffsetY);
                    {
                        Syn::UI::ScopedFont mono(theme.fonts.mono);
                        ImGui::TextColored(p.textMuted, "%s", FormatSampleRate(entry.sampleRate).c_str());
                    }

                    ImGui::TableSetColumnIndex(3);
                    ImGui::SetCursorPosY(rowY + textOffsetY);
                    {
                        Syn::UI::ScopedFont mono(theme.fonts.mono);
                        ImGui::TextColored(p.textMuted, "%s", FormatByteSize(entry.memoryBytes).c_str());
                    }

                    ImGui::PopID();
                }
            }

            ImGui::EndTable();
        }

        ImGui::PopStyleVar();
        ImGui::PopStyleColor(3);
    }

    void AudioHierarchyView::DrawAudioTooltip(const AudioHierarchyNode& node) const {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;

        BeginStyledPopup();
        if (ImGui::BeginTooltip()) {
            {
                Syn::UI::ScopedFont titleFont(theme.fonts.semiBold);
                ImGui::TextColored(p.textPrimary, "%s", node.name.c_str());
            }
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            if (ImGui::BeginTable("##AudioTipMeta", 2, ImGuiTableFlags_SizingFixedFit)) {
                AddTooltipRow("ID", std::format("#{}", node.id), true);
                AddTooltipRow("Format", node.extension);
                AddTooltipRow("Duration", FormatDuration(node.durationSeconds));
                AddTooltipRow("Sample Rate", FormatSampleRate(node.sampleRate));
                AddTooltipRow("Channels", FormatChannels(node.channels));
                AddTooltipRow("CPU RAM", FormatByteSize(node.memoryBytes));
                if (!node.path.empty() && node.path != node.name) {
                    AddTooltipRow("Path", node.path);
                }
                ImGui::EndTable();
            }

            ImGui::EndTooltip();
        }
        EndStyledPopup();
    }

    void AudioHierarchyView::DrawAudioContextMenu(AudioHierarchyViewModel& vm, const AudioHierarchyNode& node) const {
        if (ImGui::MenuItem(SYN_ICON_PLAY "  Play")) {
            vm.Dispatch(AudioHierarchyPlayIntent{ node.id });
        }
        if (ImGui::MenuItem(SYN_ICON_AUDIO "  Select")) {
            vm.Dispatch(AudioHierarchySelectIntent{ node.id });
        }
        ImGui::Separator();
        if (ImGui::MenuItem(SYN_ICON_COPY "  Copy Name")) {
            ImGui::SetClipboardText(node.name.c_str());
        }
        if (!node.path.empty() && ImGui::MenuItem(SYN_ICON_COPY "  Copy Path")) {
            ImGui::SetClipboardText(node.path.c_str());
        }
        ImGui::Separator();
        if (ImGui::MenuItem(SYN_ICON_SYNC "  Refresh")) {
            vm.Dispatch(AudioHierarchyRefreshIntent{});
        }
    }
}