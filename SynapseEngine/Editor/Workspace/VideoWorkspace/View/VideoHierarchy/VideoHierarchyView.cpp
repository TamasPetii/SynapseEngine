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

#include "VideoHierarchyView.h"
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
            if (seconds <= 0.0f) return "-";
            const int totalSec = static_cast<int>(std::floor(seconds));
            const int mins = totalSec / 60;
            const int secs = totalSec % 60;
            return std::format("{}:{:02d}", mins, secs);
        }

        const char* GetSortModeLabel(VideoSortMode mode) {
            switch (mode) {
                case VideoSortMode::NameAsc:        return "Name (A - Z)";
                case VideoSortMode::NameDesc:       return "Name (Z - A)";
                case VideoSortMode::ResolutionDesc: return "Resolution (Largest)";
                case VideoSortMode::DurationDesc:   return "Duration (Longest)";
                case VideoSortMode::FrameRateDesc:  return "Frame Rate (Highest)";
                case VideoSortMode::MemoryDesc:     return "VRAM (Largest)";
                case VideoSortMode::IdAsc:          return "ID (Ascending)";
                case VideoSortMode::IdDesc:         return "ID (Descending)";
                default:                            return "Name (A - Z)";
            }
        }
    }

    void VideoHierarchyView::Draw(VideoHierarchyViewModel& vm) {
        const VideoHierarchyState& state = vm.GetState();

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));
        const ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;

        if (ImGui::Begin(SYN_ICON_VIDEO " Video Resources", nullptr, windowFlags)) {
            auto getCardState = [this](const char* name) -> bool& {
                std::string key(name);
                if (_cardStates.find(key) == _cardStates.end()) _cardStates[key] = true;
                return _cardStates[key];
            };

            const float mainContentBottomY = ImGui::GetWindowPos().y + ImGui::GetWindowContentRegionMax().y;

            RenderTopBar(vm, state);
            RenderUrlModal(vm);

            ImGui::Spacing();

            constexpr const char* CardVideoTitle = "Video Clips";
            if (Syn::UI::BeginCard(CardVideoTitle, SYN_ICON_FILM, getCardState(CardVideoTitle))) {
                const float gridHeight = std::max(80.0f, mainContentBottomY - ImGui::GetCursorScreenPos().y - 12.0f);
                const ImGuiWindowFlags insetFlags = (state.viewMode == VideoViewMode::List)
                    ? (ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse)
                    : ImGuiWindowFlags_None;

                if (Syn::UI::BeginInsetPanel("VideoGridScroll", ImVec2(0.0f, gridHeight), ImVec2(8.0f, 8.0f), insetFlags)) {
                    if (state.filteredNodes.empty()) {
                        const auto& p = Syn::UI::GetTheme().palette;
                        const bool hasSearch = !state.searchQuery.empty();
                        const char* msg = hasSearch ? "No matching video clips." : "No video clips loaded.";
                        const ImVec2 textSize = ImGui::CalcTextSize(msg);
                        const ImVec2 avail = ImGui::GetContentRegionAvail();
                        ImGui::SetCursorPos(ImVec2(
                            std::max(12.0f, (avail.x - textSize.x) * 0.5f),
                            std::max(18.0f, (avail.y - textSize.y) * 0.40f)
                        ));
                        ImGui::TextColored(p.textMuted, "%s", msg);

                        const char* actionLbl = hasSearch ? "Clear Search" : (SYN_ICON_PLUS " Load Video");
                        const float btnW = ImGui::CalcTextSize(actionLbl).x + 26.0f;
                        ImGui::SetCursorPosX(std::max(12.0f, (avail.x - btnW) * 0.5f));
                        if (Syn::UI::BeveledButton(actionLbl, ImVec2(btnW, 0.0f))) {
                            if (hasSearch) {
                                vm.Dispatch(VideoHierarchySetSearchIntent{ "" });
                            } else {
                                vm.Dispatch(VideoHierarchyOpenFileDialogIntent{});
                            }
                        }
                    } else if (state.viewMode == VideoViewMode::Grid) {
                        RenderVideoGrid(vm, state);
                    } else {
                        RenderVideoList(vm, state);
                    }

                    // Click empty space inside panel to deselect
                    if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && ImGui::IsWindowHovered() && !ImGui::IsAnyItemHovered()) {
                        vm.Dispatch(VideoHierarchySelectIntent{ INVALID_VIDEO_ID });
                    }

                    // Right-click empty space context menu
                    BeginStyledPopup();
                    if (ImGui::BeginPopupContextWindow("##VideoListEmptyCtx",
                        ImGuiPopupFlags_MouseButtonRight | ImGuiPopupFlags_NoOpenOverItems)) {
                        if (ImGui::MenuItem(SYN_ICON_FILE_VIDEO "  Load Video File...")) {
                            vm.Dispatch(VideoHierarchyOpenFileDialogIntent{});
                        }
                        if (ImGui::MenuItem(SYN_ICON_GLOBE "  Open Stream URL...")) {
                            _openUrlPopupNextFrame = true;
                        }
                        ImGui::Separator();
                        if (ImGui::MenuItem(SYN_ICON_SYNC "  Refresh")) {
                            vm.Dispatch(VideoHierarchyRefreshIntent{});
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

    void VideoHierarchyView::RenderTopBar(VideoHierarchyViewModel& vm, const VideoHierarchyState& state) {
        const float barH = ImGui::GetFrameHeight();
        const ImVec2 btnSize(barH + 2.0f, barH);
        constexpr float kGap = 3.0f;

        ImGui::BeginChild("##VideoTopBar", ImVec2(0.0f, barH), false,
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

        if (Syn::UI::IconButton("##VideoAdd", SYN_ICON_PLUS, "Load video file or stream URL", false, btnSize)) {
            ImGui::OpenPopup("VideoLoadMenuPopup");
        }
        RenderLoadMenuPopup(vm);

        ImGui::SameLine(0.0f, kGap);
        if (Syn::UI::IconButton("##VideoRefresh", SYN_ICON_SYNC, "Refresh video list", false, btnSize)) {
            vm.Dispatch(VideoHierarchyRefreshIntent{});
        }

        ImGui::SameLine(0.0f, 6.0f);

        const float rightButtonsW = (btnSize.x * 2.0f) + kGap;
        const float searchW = std::max(60.0f, ImGui::GetContentRegionAvail().x - rightButtonsW - 6.0f);

        char searchBuffer[256];
        std::strncpy(searchBuffer, state.searchQuery.c_str(), sizeof(searchBuffer));
        searchBuffer[sizeof(searchBuffer) - 1] = '\0';

        if (Syn::UI::SearchInput("##SearchVideos", "Search video clips...", searchBuffer, sizeof(searchBuffer), searchW)) {
            vm.Dispatch(VideoHierarchySetSearchIntent{ std::string(searchBuffer) });
        }

        ImGui::SameLine(0.0f, 6.0f);
        const bool isList = (state.viewMode == VideoViewMode::List);
        if (Syn::UI::IconButton("##VideoViewMode",
            isList ? SYN_ICON_TH : SYN_ICON_LIST,
            isList ? "Switch to Grid View" : "Switch to List View",
            false, btnSize)) {
            vm.Dispatch(VideoHierarchySetViewModeIntent{ isList ? VideoViewMode::Grid : VideoViewMode::List });
        }

        ImGui::SameLine(0.0f, kGap);
        if (Syn::UI::IconButton("##VideoSettings", SYN_ICON_COG, "Video List Settings", false, btnSize)) {
            ImGui::OpenPopup("VideoHierarchySettingsPopup");
        }
        RenderSettingsPopup(vm, state);

        ImGui::EndChild();
    }

    void VideoHierarchyView::RenderLoadMenuPopup(VideoHierarchyViewModel& vm) {
        BeginStyledPopup();
        if (ImGui::BeginPopup("VideoLoadMenuPopup")) {
            if (ImGui::MenuItem(SYN_ICON_FILE_VIDEO "  Load Video File...")) {
                vm.Dispatch(VideoHierarchyOpenFileDialogIntent{});
            }
            if (ImGui::MenuItem(SYN_ICON_GLOBE "  Open Stream URL...")) {
                _openUrlPopupNextFrame = true;
            }
            ImGui::EndPopup();
        }
        EndStyledPopup();
    }

    void VideoHierarchyView::RenderUrlModal(VideoHierarchyViewModel& vm) {
        if (_openUrlPopupNextFrame) {
            ImGui::OpenPopup("Open Video Stream URL");
            _openUrlPopupNextFrame = false;
        }

        const auto& p = Syn::UI::GetTheme().palette;
        BeginStyledPopup();
        ImGui::SetNextWindowSize(ImVec2(420.0f, 0.0f), ImGuiCond_Appearing);
        if (ImGui::BeginPopupModal("Open Video Stream URL", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::TextColored(p.textSecondary, "Enter video stream URL (HTTP / RTSP / HLS):");
            ImGui::Spacing();

            ImGui::SetNextItemWidth(-1.0f);
            const bool enterPressed = ImGui::InputTextWithHint("##VideoUrlInput", "https://example.com/video.mp4",
                _urlBuffer, sizeof(_urlBuffer), ImGuiInputTextFlags_EnterReturnsTrue);

            ImGui::Spacing();
            const float btnW = 92.0f;
            ImGui::SetCursorPosX(std::max(0.0f, ImGui::GetContentRegionAvail().x - (btnW * 2.0f + 6.0f)));
            if (Syn::UI::BeveledButton("Cancel", ImVec2(btnW, 0.0f))) {
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine(0.0f, 6.0f);
            const bool hasText = (_urlBuffer[0] != '\0');
            ImGui::BeginDisabled(!hasText);
            if (Syn::UI::BeveledButton("Load", ImVec2(btnW, 0.0f)) || (enterPressed && hasText)) {
                vm.Dispatch(VideoHierarchyLoadUrlIntent{ std::string(_urlBuffer) });
                _urlBuffer[0] = '\0';
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndDisabled();

            ImGui::EndPopup();
        }
        EndStyledPopup();
    }

    void VideoHierarchyView::RenderSettingsPopup(VideoHierarchyViewModel& vm, const VideoHierarchyState& state) {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;

        BeginStyledPopup();
        ImGui::SetNextWindowSizeConstraints(ImVec2(255.0f, 0.0f), ImVec2(320.0f, 360.0f));
        if (ImGui::BeginPopup("VideoHierarchySettingsPopup")) {
            {
                Syn::UI::ScopedFont titleFont(theme.fonts.semiBold);
                ImGui::TextColored(p.textPrimary, "Video List Settings");
            }
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            ImGui::TextColored(p.textSecondary, "Thumbnail Size");
            float thumbSize = state.thumbnailSize;
            ImGui::SetNextItemWidth(-1.0f);
            if (Syn::UI::SliderFloat("##VideoThumbSize", &thumbSize, 56.0f, 160.0f, "%.0f px")) {
                vm.Dispatch(VideoHierarchySetThumbnailSizeIntent{ thumbSize });
            }

            ImGui::Spacing();

            ImGui::TextColored(p.textSecondary, "View Mode");
            const float halfW = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
            if (Syn::UI::ToggleButton(SYN_ICON_TH " Grid", state.viewMode == VideoViewMode::Grid, ImVec2(halfW, 28.0f))) {
                vm.Dispatch(VideoHierarchySetViewModeIntent{ VideoViewMode::Grid });
            }
            ImGui::SameLine();
            if (Syn::UI::ToggleButton(SYN_ICON_LIST " List", state.viewMode == VideoViewMode::List, ImVec2(halfW, 28.0f))) {
                vm.Dispatch(VideoHierarchySetViewModeIntent{ VideoViewMode::List });
            }

            ImGui::Spacing();

            ImGui::TextColored(p.textSecondary, "Sort By");
            ImGui::SetNextItemWidth(-1.0f);
            if (ImGui::BeginCombo("##VideoSortMode", GetSortModeLabel(state.sortMode))) {
                constexpr VideoSortMode kModes[] = {
                    VideoSortMode::NameAsc,
                    VideoSortMode::NameDesc,
                    VideoSortMode::ResolutionDesc,
                    VideoSortMode::DurationDesc,
                    VideoSortMode::FrameRateDesc,
                    VideoSortMode::MemoryDesc,
                    VideoSortMode::IdAsc,
                    VideoSortMode::IdDesc
                };
                for (VideoSortMode mode : kModes) {
                    const bool isSel = (state.sortMode == mode);
                    if (ImGui::Selectable(GetSortModeLabel(mode), isSel)) {
                        vm.Dispatch(VideoHierarchySetSortModeIntent{ mode });
                    }
                    if (isSel) ImGui::SetItemDefaultFocus();
                }
                ImGui::EndCombo();
            }

            ImGui::EndPopup();
        }
        EndStyledPopup();
    }

    void VideoHierarchyView::RenderVideoGrid(VideoHierarchyViewModel& vm, const VideoHierarchyState& state) {
        const auto& entries = state.filteredNodes;
        const auto& p = Syn::UI::GetTheme().palette;

        Syn::UI::ItemCardContainer("VideoGrid", static_cast<int>(entries.size()), state.thumbnailSize,
            [&](int index) {
                const VideoHierarchyNode& entry = entries[index];

                Syn::UI::ItemCardDesc desc;
                desc.id = entry.path.empty() ? entry.name.c_str() : entry.path.c_str();
                desc.title = entry.name.c_str();

                if (entry.handle != InvalidTextureHandle) {
                    desc.texture = entry.handle;
                } else {
                    desc.texture = InvalidTextureHandle;
                    desc.glyph = SYN_ICON_VIDEO;
                    desc.glyphColor = p.accentText;
                }

                desc.selected = (state.selectedVideoId == entry.id);

                desc.events.onClick = [&vm, &entry]() {
                    vm.Dispatch(VideoHierarchySelectIntent{ entry.id });
                };

                desc.events.onDoubleClick = [&vm, &entry]() {
                    vm.Dispatch(VideoHierarchyPlayIntent{ entry.id });
                };

                desc.events.onDragDropSource = [&entry]() {
                    ImGui::SetDragDropPayload("VIDEO_ID", &entry.id, sizeof(uint32_t));
                    ImGui::TextUnformatted(entry.name.c_str());
                };

                desc.events.onContextMenu = [this, &vm, &entry]() {
                    DrawVideoContextMenu(vm, entry);
                };

                desc.events.onTooltip = [this, &entry]() {
                    DrawVideoTooltip(entry);
                };

                Syn::UI::ItemCard(desc, state.thumbnailSize);
            }, 10.0f);
    }

    void VideoHierarchyView::RenderVideoList(VideoHierarchyViewModel& vm, const VideoHierarchyState& state) {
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
        if (ImGui::BeginTable("##VideoListTable", 4, flags, outerSize)) {
            ImGui::TableSetupScrollFreeze(0, 1);
            ImGui::TableSetupColumn("Name",       ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_DefaultSort, 0.48f, 0);
            ImGui::TableSetupColumn("Resolution", ImGuiTableColumnFlags_WidthStretch, 0.22f, 1);
            ImGui::TableSetupColumn("FPS",        ImGuiTableColumnFlags_WidthStretch, 0.14f, 2);
            ImGui::TableSetupColumn("Duration",   ImGuiTableColumnFlags_WidthStretch, 0.16f, 3);

            if (ImGuiTableSortSpecs* sortSpecs = ImGui::TableGetSortSpecs()) {
                if (sortSpecs->SpecsDirty) {
                    sortSpecs->SpecsDirty = false;
                    if (sortSpecs->SpecsCount > 0) {
                        const ImGuiTableColumnSortSpecs& spec = sortSpecs->Specs[0];
                        const bool asc = (spec.SortDirection == ImGuiSortDirection_Ascending);
                        switch (spec.ColumnUserID) {
                            case 0: vm.Dispatch(VideoHierarchySetSortModeIntent{ asc ? VideoSortMode::NameAsc : VideoSortMode::NameDesc }); break;
                            case 1: vm.Dispatch(VideoHierarchySetSortModeIntent{ VideoSortMode::ResolutionDesc }); break;
                            case 2: vm.Dispatch(VideoHierarchySetSortModeIntent{ VideoSortMode::FrameRateDesc }); break;
                            case 3: vm.Dispatch(VideoHierarchySetSortModeIntent{ VideoSortMode::DurationDesc }); break;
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
            constexpr float kThumbW = 28.0f;
            constexpr float kThumbH = 20.0f;

            ImGuiListClipper clipper;
            clipper.Begin(static_cast<int>(entries.size()));
            while (clipper.Step()) {
                for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i) {
                    const VideoHierarchyNode& entry = entries[i];
                    const bool isSelected = (state.selectedVideoId == entry.id);

                    ImGui::TableNextRow(ImGuiTableRowFlags_None, kRowH);
                    ImGui::PushID(static_cast<int>(entry.id));

                    ImGui::TableSetColumnIndex(0);
                    const float col0X = ImGui::GetCursorPosX();
                    const float rowY = ImGui::GetCursorPosY();
                    const float textOffsetY = std::max(0.0f, (kRowH - ImGui::GetTextLineHeight()) * 0.5f);

                    ImGui::PushStyleColor(ImGuiCol_Header, Syn::UI::WithAlpha(p.accent, 0.24f));
                    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, p.bgSurfaceHover);
                    ImGui::PushStyleColor(ImGuiCol_HeaderActive, Syn::UI::WithAlpha(p.accentActive, 0.30f));

                    const bool clicked = ImGui::Selectable("##VideoRowSel", isSelected,
                        ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap | ImGuiSelectableFlags_AllowDoubleClick,
                        ImVec2(0.0f, kRowH));
                    const bool hovered = ImGui::IsItemHovered();
                    const bool rightClicked = hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Right);
                    const bool doubleClicked = clicked && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left);

                    ImGui::PopStyleColor(3);

                    if (doubleClicked) {
                        vm.Dispatch(VideoHierarchyPlayIntent{ entry.id });
                    } else if (clicked || rightClicked) {
                        vm.Dispatch(VideoHierarchySelectIntent{ entry.id });
                    }

                    if (ImGui::BeginDragDropSource()) {
                        ImGui::SetDragDropPayload("VIDEO_ID", &entry.id, sizeof(uint32_t));
                        ImGui::TextUnformatted(entry.name.c_str());
                        ImGui::EndDragDropSource();
                    }

                    BeginStyledPopup();
                    if (ImGui::BeginPopupContextItem("##VideoRowCtx")) {
                        DrawVideoContextMenu(vm, entry);
                        ImGui::EndPopup();
                    }
                    EndStyledPopup();

                    if (hovered) {
                        DrawVideoTooltip(entry);
                    }

                    // Rounded mini video frame thumbnail + filename
                    ImGui::SetCursorPos(ImVec2(col0X + 2.0f, rowY + (kRowH - kThumbH) * 0.5f));
                    const ImVec2 tMin = ImGui::GetCursorScreenPos();
                    const ImVec2 tMax(tMin.x + kThumbW, tMin.y + kThumbH);
                    ImDrawList* dl = ImGui::GetWindowDrawList();
                    if (entry.handle != InvalidTextureHandle) {
                        dl->AddImageRounded(entry.handle, tMin, tMax, ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f), IM_COL32_WHITE, 3.0f);
                        dl->AddRect(tMin, tMax, Syn::UI::ToU32(p.borderSubtle), 3.0f, 0, 1.0f);
                    } else {
                        Syn::UI::DrawInsetWell(dl, tMin, tMax, Syn::UI::ToU32(p.bgInset), Syn::UI::ToU32(p.borderDark), 3.0f);
                        const ImVec2 gs = ImGui::CalcTextSize(SYN_ICON_VIDEO);
                        dl->AddText(ImVec2(tMin.x + (kThumbW - gs.x) * 0.5f, tMin.y + (kThumbH - gs.y) * 0.5f),
                            Syn::UI::ToU32(p.textMuted), SYN_ICON_VIDEO);
                    }
                    ImGui::Dummy(ImVec2(kThumbW, kThumbH));
                    ImGui::SameLine(0.0f, 8.0f);
                    ImGui::SetCursorPosY(rowY + textOffsetY);
                    ImGui::TextColored(isSelected || hovered ? p.textPrimary : p.textSecondary, "%s", entry.name.c_str());

                    ImGui::TableSetColumnIndex(1);
                    ImGui::SetCursorPosY(rowY + textOffsetY);
                    {
                        Syn::UI::ScopedFont mono(theme.fonts.mono);
                        if (entry.width > 0 && entry.height > 0) {
                            ImGui::TextColored(p.textSecondary, "%ux%u", entry.width, entry.height);
                        } else {
                            ImGui::TextColored(p.textMuted, "-");
                        }
                    }

                    ImGui::TableSetColumnIndex(2);
                    ImGui::SetCursorPosY(rowY + textOffsetY);
                    {
                        Syn::UI::ScopedFont mono(theme.fonts.mono);
                        if (entry.frameRate > 0.0) {
                            ImGui::TextColored(p.textMuted, "%.1f", entry.frameRate);
                        } else {
                            ImGui::TextColored(p.textMuted, "-");
                        }
                    }

                    ImGui::TableSetColumnIndex(3);
                    ImGui::SetCursorPosY(rowY + textOffsetY);
                    {
                        Syn::UI::ScopedFont mono(theme.fonts.mono);
                        ImGui::TextColored(p.textMuted, "%s", FormatDuration(entry.durationSeconds).c_str());
                    }

                    ImGui::PopID();
                }
            }

            ImGui::EndTable();
        }

        ImGui::PopStyleVar();
        ImGui::PopStyleColor(3);
    }

    void VideoHierarchyView::DrawVideoTooltip(const VideoHierarchyNode& node) const {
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

            if (ImGui::BeginTable("##VideoTipMeta", 2, ImGuiTableFlags_SizingFixedFit)) {
                AddTooltipRow("ID", std::format("#{}", node.id), true);
                AddTooltipRow("Container", node.extension);
                if (node.width > 0 && node.height > 0) {
                    AddTooltipRow("Resolution", std::format("{} x {}", node.width, node.height));
                }
                if (node.frameRate > 0.0) {
                    AddTooltipRow("Frame Rate", std::format("{:.2f} fps", node.frameRate));
                }
                AddTooltipRow("Duration", FormatDuration(node.durationSeconds));
                AddTooltipRow("VRAM", FormatByteSize(node.gpuMemoryBytes));
                AddTooltipRow("Status", node.isPlaying ? "Playing" : "Paused");
                if (!node.path.empty() && node.path != node.name) {
                    AddTooltipRow("Source", node.path);
                }
                ImGui::EndTable();
            }

            ImGui::EndTooltip();
        }
        EndStyledPopup();
    }

    void VideoHierarchyView::DrawVideoContextMenu(VideoHierarchyViewModel& vm, const VideoHierarchyNode& node) const {
        if (node.isPlaying) {
            if (ImGui::MenuItem(SYN_ICON_PAUSE "  Pause")) {
                vm.Dispatch(VideoHierarchyPauseIntent{ node.id });
            }
        } else {
            if (ImGui::MenuItem(SYN_ICON_PLAY "  Play")) {
                vm.Dispatch(VideoHierarchyPlayIntent{ node.id });
            }
        }
        if (ImGui::MenuItem(SYN_ICON_VIDEO "  Select")) {
            vm.Dispatch(VideoHierarchySelectIntent{ node.id });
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
            vm.Dispatch(VideoHierarchyRefreshIntent{});
        }
    }
}
