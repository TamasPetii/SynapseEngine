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

#include "AnimationHierarchyView.h"
#include "Editor/Manager/EditorIcons.h"
#include "Editor/Style/EditorTheme.h"
#include "Editor/Style/DrawPrimitives.h"
#include "Editor/Widgets/CardWidget.h"
#include "Editor/Widgets/Controls.h"
#include "Editor/Widgets/ItemCardWidget.h"
#include "Editor/Widgets/ItemCardContainerWidget.h"
#include "Editor/Widgets/SurfaceWidgets.h"
#include "Editor/Widgets/ToggleWidget.h"
#include "Editor/Widgets/TreeRowWidget.h"

#include <imgui.h>
#include <algorithm>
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

        std::string FormatDuration(float seconds) {
            if (seconds <= 0.0f) return "0.00s";
            return std::format("{:.2f}s", seconds);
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

        const char* GetSortModeLabel(AnimationSortMode mode) {
            switch (mode) {
                case AnimationSortMode::NameAsc:      return "Name (A - Z)";
                case AnimationSortMode::NameDesc:     return "Name (Z - A)";
                case AnimationSortMode::DurationDesc: return "Duration (Longest)";
                case AnimationSortMode::FramesDesc:   return "Frames (Most)";
                case AnimationSortMode::BonesDesc:    return "Animated Bones (Most)";
                case AnimationSortMode::MemoryDesc:   return "VRAM (Largest)";
                case AnimationSortMode::IdAsc:        return "ID (Ascending)";
                case AnimationSortMode::IdDesc:       return "ID (Descending)";
                default:                              return "Name (A - Z)";
            }
        }
    }

    void AnimationHierarchyView::Draw(AnimationHierarchyViewModel& vm) {
        const AnimationHierarchyState& state = vm.GetState();
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));
        DrawAnimationsWindow(vm, state);
        DrawSkeletonHierarchyWindow(vm, state);
        ImGui::PopStyleVar();
    }

    void AnimationHierarchyView::DrawAnimationsWindow(AnimationHierarchyViewModel& vm, const AnimationHierarchyState& state) {
        const ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;
        if (ImGui::Begin(SYN_ICON_FILM " Animations", nullptr, windowFlags)) {
            auto& cardOpen = _cardStates.try_emplace("Animations", true).first->second;
            const float mainContentBottomY = ImGui::GetWindowPos().y + ImGui::GetWindowContentRegionMax().y;

            RenderAnimationsTopBar(vm, state);
            ImGui::Spacing();

            if (Syn::UI::BeginCard("Animations", SYN_ICON_FILM, cardOpen)) {
                const float gridHeight = std::max(80.0f, mainContentBottomY - ImGui::GetCursorScreenPos().y - 12.0f);
                const ImGuiWindowFlags insetFlags = (state.viewMode == AnimationViewMode::List)
                    ? (ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse)
                    : ImGuiWindowFlags_None;

                if (Syn::UI::BeginInsetPanel("AnimGridScroll", ImVec2(0.0f, gridHeight), ImVec2(8.0f, 8.0f), insetFlags)) {
                    if (state.filteredAnimations.empty()) {
                        const auto& p = Syn::UI::GetTheme().palette;
                        const bool hasSearch = !state.searchQuery.empty();
                        const char* msg = hasSearch ? "No matching animations." : "No animations loaded.";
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
                                vm.Dispatch(AnimationHierarchySetSearchIntent{ "" });
                            }
                        }
                    } else if (state.viewMode == AnimationViewMode::Grid) {
                        RenderAnimationGrid(vm, state);
                    } else {
                        RenderAnimationList(vm, state);
                    }

                    if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && ImGui::IsWindowHovered() && !ImGui::IsAnyItemHovered()) {
                        vm.Dispatch(AnimationHierarchySelectIntent{ INVALID_ANIMATION_ID, -1 });
                    }

                    BeginStyledPopup();
                    if (ImGui::BeginPopupContextWindow("##AnimListEmptyCtx",
                        ImGuiPopupFlags_MouseButtonRight | ImGuiPopupFlags_NoOpenOverItems)) {
                        if (ImGui::MenuItem(SYN_ICON_SYNC "  Refresh")) {
                            vm.Dispatch(AnimationHierarchyRefreshIntent{});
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
    }

    void AnimationHierarchyView::RenderAnimationsTopBar(AnimationHierarchyViewModel& vm, const AnimationHierarchyState& state) {
        const float barH = ImGui::GetFrameHeight();
        const ImVec2 btnSize(barH + 2.0f, barH);
        constexpr float kGap = 3.0f;

        ImGui::BeginChild("##AnimTopBar", ImVec2(0.0f, barH), false,
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

        if (Syn::UI::IconButton("##AnimRefresh", SYN_ICON_SYNC, "Refresh animation list", false, btnSize)) {
            vm.Dispatch(AnimationHierarchyRefreshIntent{});
        }

        ImGui::SameLine(0.0f, 6.0f);

        const float rightButtonsW = (btnSize.x * 2.0f) + kGap;
        const float searchW = std::max(60.0f, ImGui::GetContentRegionAvail().x - rightButtonsW - 6.0f);

        char searchBuffer[256];
        std::strncpy(searchBuffer, state.searchQuery.c_str(), sizeof(searchBuffer));
        searchBuffer[sizeof(searchBuffer) - 1] = '\0';

        if (Syn::UI::SearchInput("##SearchAnimations", "Search animations...", searchBuffer, sizeof(searchBuffer), searchW)) {
            vm.Dispatch(AnimationHierarchySetSearchIntent{ std::string(searchBuffer) });
        }

        ImGui::SameLine(0.0f, 6.0f);
        const bool isList = (state.viewMode == AnimationViewMode::List);
        if (Syn::UI::IconButton("##AnimViewMode",
            isList ? SYN_ICON_TH : SYN_ICON_LIST,
            isList ? "Switch to Grid View" : "Switch to List View",
            false, btnSize)) {
            vm.Dispatch(AnimationHierarchySetViewModeIntent{ isList ? AnimationViewMode::Grid : AnimationViewMode::List });
        }

        ImGui::SameLine(0.0f, kGap);
        if (Syn::UI::IconButton("##AnimSettings", SYN_ICON_COG, "Animation List Settings", false, btnSize)) {
            ImGui::OpenPopup("AnimationHierarchySettingsPopup");
        }
        RenderAnimationsSettingsPopup(vm, state);

        ImGui::EndChild();
    }

    void AnimationHierarchyView::RenderAnimationsSettingsPopup(AnimationHierarchyViewModel& vm, const AnimationHierarchyState& state) {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;

        BeginStyledPopup();
        ImGui::SetNextWindowSizeConstraints(ImVec2(255.0f, 0.0f), ImVec2(320.0f, 360.0f));
        if (ImGui::BeginPopup("AnimationHierarchySettingsPopup")) {
            {
                Syn::UI::ScopedFont titleFont(theme.fonts.semiBold);
                ImGui::TextColored(p.textPrimary, "Animation List Settings");
            }
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            ImGui::TextColored(p.textSecondary, "Thumbnail Size");
            float thumbSize = state.thumbnailSize;
            ImGui::SetNextItemWidth(-1.0f);
            if (Syn::UI::SliderFloat("##AnimThumbSize", &thumbSize, 56.0f, 160.0f, "%.0f px")) {
                vm.Dispatch(AnimationHierarchySetThumbnailSizeIntent{ thumbSize });
            }

            ImGui::Spacing();

            ImGui::TextColored(p.textSecondary, "View Mode");
            const float halfW = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
            if (Syn::UI::ToggleButton(SYN_ICON_TH " Grid", state.viewMode == AnimationViewMode::Grid, ImVec2(halfW, 28.0f))) {
                vm.Dispatch(AnimationHierarchySetViewModeIntent{ AnimationViewMode::Grid });
            }
            ImGui::SameLine();
            if (Syn::UI::ToggleButton(SYN_ICON_LIST " List", state.viewMode == AnimationViewMode::List, ImVec2(halfW, 28.0f))) {
                vm.Dispatch(AnimationHierarchySetViewModeIntent{ AnimationViewMode::List });
            }

            ImGui::Spacing();

            ImGui::TextColored(p.textSecondary, "Sort By");
            ImGui::SetNextItemWidth(-1.0f);
            if (ImGui::BeginCombo("##AnimSortMode", GetSortModeLabel(state.sortMode))) {
                constexpr AnimationSortMode kModes[] = {
                    AnimationSortMode::NameAsc,
                    AnimationSortMode::NameDesc,
                    AnimationSortMode::DurationDesc,
                    AnimationSortMode::FramesDesc,
                    AnimationSortMode::BonesDesc,
                    AnimationSortMode::MemoryDesc,
                    AnimationSortMode::IdAsc,
                    AnimationSortMode::IdDesc
                };
                for (AnimationSortMode mode : kModes) {
                    const bool isSel = (state.sortMode == mode);
                    if (ImGui::Selectable(GetSortModeLabel(mode), isSel)) {
                        vm.Dispatch(AnimationHierarchySetSortModeIntent{ mode });
                    }
                    if (isSel) ImGui::SetItemDefaultFocus();
                }
                ImGui::EndCombo();
            }

            ImGui::EndPopup();
        }
        EndStyledPopup();
    }

    void AnimationHierarchyView::RenderAnimationGrid(AnimationHierarchyViewModel& vm, const AnimationHierarchyState& state) {
        const auto& entries = state.filteredAnimations;
        const auto& p = Syn::UI::GetTheme().palette;

        Syn::UI::ItemCardContainer("AnimGrid", static_cast<int>(entries.size()), state.thumbnailSize,
            [&](int index) {
                const AnimationItem& entry = entries[index];
                const std::string idStr = std::to_string(entry.id);

                Syn::UI::ItemCardDesc desc;
                desc.id = idStr.c_str();
                desc.title = entry.name.c_str();

                if (entry.hasPreview && state.atlasHandle) {
                    desc.texture = state.atlasHandle;
                    desc.uv0 = ImVec2(entry.uv0.x, entry.uv0.y);
                    desc.uv1 = ImVec2(entry.uv1.x, entry.uv1.y);
                } else {
                    desc.texture = InvalidTextureHandle;
                    desc.glyph = SYN_ICON_FILM;
                    desc.glyphColor = p.textMuted;
                }

                desc.selected = (state.selectedAnimationId == entry.id);

                desc.events.onClick = [&vm, &entry]() {
                    vm.Dispatch(AnimationHierarchySelectIntent{ entry.id, -1 });
                };

                desc.events.onDragDropSource = [&entry]() {
                    ImGui::SetDragDropPayload("ANIMATION_ID", &entry.id, sizeof(uint32_t));
                    ImGui::TextUnformatted(entry.name.c_str());
                };

                desc.events.onContextMenu = [this, &vm, &entry]() {
                    DrawAnimationContextMenu(vm, entry);
                };

                desc.events.onTooltip = [this, &entry]() {
                    DrawAnimationTooltip(entry);
                };

                Syn::UI::ItemCard(desc, state.thumbnailSize);
            }, 10.0f);
    }

    void AnimationHierarchyView::RenderAnimationList(AnimationHierarchyViewModel& vm, const AnimationHierarchyState& state) {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;
        const auto& entries = state.filteredAnimations;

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
        if (ImGui::BeginTable("##AnimListTable", 4, flags, outerSize)) {
            ImGui::TableSetupScrollFreeze(0, 1);
            ImGui::TableSetupColumn("Name",     ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_DefaultSort, 0.50f, 0);
            ImGui::TableSetupColumn("Duration", ImGuiTableColumnFlags_WidthStretch, 0.20f, 1);
            ImGui::TableSetupColumn("Bones",    ImGuiTableColumnFlags_WidthStretch, 0.16f, 2);
            ImGui::TableSetupColumn("ID",       ImGuiTableColumnFlags_WidthStretch, 0.14f, 3);

            if (ImGuiTableSortSpecs* sortSpecs = ImGui::TableGetSortSpecs()) {
                if (sortSpecs->SpecsDirty) {
                    sortSpecs->SpecsDirty = false;
                    if (sortSpecs->SpecsCount > 0) {
                        const ImGuiTableColumnSortSpecs& spec = sortSpecs->Specs[0];
                        const bool asc = (spec.SortDirection == ImGuiSortDirection_Ascending);
                        switch (spec.ColumnUserID) {
                            case 0: vm.Dispatch(AnimationHierarchySetSortModeIntent{ asc ? AnimationSortMode::NameAsc : AnimationSortMode::NameDesc }); break;
                            case 1: vm.Dispatch(AnimationHierarchySetSortModeIntent{ AnimationSortMode::DurationDesc }); break;
                            case 2: vm.Dispatch(AnimationHierarchySetSortModeIntent{ AnimationSortMode::BonesDesc }); break;
                            case 3: vm.Dispatch(AnimationHierarchySetSortModeIntent{ asc ? AnimationSortMode::IdAsc : AnimationSortMode::IdDesc }); break;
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
                    const AnimationItem& entry = entries[i];
                    const bool isSelected = (state.selectedAnimationId == entry.id);

                    ImGui::TableNextRow(ImGuiTableRowFlags_None, kRowH);
                    ImGui::PushID(static_cast<int>(entry.id));

                    ImGui::TableSetColumnIndex(0);
                    const float col0X = ImGui::GetCursorPosX();
                    const float rowY = ImGui::GetCursorPosY();
                    const float textOffsetY = std::max(0.0f, (kRowH - ImGui::GetTextLineHeight()) * 0.5f);

                    ImGui::PushStyleColor(ImGuiCol_Header, Syn::UI::WithAlpha(p.accent, 0.24f));
                    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, p.bgSurfaceHover);
                    ImGui::PushStyleColor(ImGuiCol_HeaderActive, Syn::UI::WithAlpha(p.accentActive, 0.30f));

                    const bool clicked = ImGui::Selectable("##AnimRowSel", isSelected,
                        ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap,
                        ImVec2(0.0f, kRowH));
                    const bool hovered = ImGui::IsItemHovered();
                    const bool rightClicked = hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Right);

                    ImGui::PopStyleColor(3);

                    if (clicked || rightClicked) {
                        vm.Dispatch(AnimationHierarchySelectIntent{ entry.id, -1 });
                    }

                    if (ImGui::BeginDragDropSource()) {
                        ImGui::SetDragDropPayload("ANIMATION_ID", &entry.id, sizeof(uint32_t));
                        ImGui::TextUnformatted(entry.name.c_str());
                        ImGui::EndDragDropSource();
                    }

                    BeginStyledPopup();
                    if (ImGui::BeginPopupContextItem("##AnimRowCtx")) {
                        DrawAnimationContextMenu(vm, entry);
                        ImGui::EndPopup();
                    }
                    EndStyledPopup();

                    if (hovered) {
                        DrawAnimationTooltip(entry);
                    }

                    ImGui::SetCursorPos(ImVec2(col0X + 2.0f, rowY + (kRowH - kThumbSize) * 0.5f));
                    const ImVec2 tMin = ImGui::GetCursorScreenPos();
                    const ImVec2 tMax(tMin.x + kThumbSize, tMin.y + kThumbSize);
                    ImDrawList* dl = ImGui::GetWindowDrawList();
                    if (entry.hasPreview && state.atlasHandle) {
                        dl->AddImageRounded(state.atlasHandle, tMin, tMax,
                            ImVec2(entry.uv0.x, entry.uv0.y), ImVec2(entry.uv1.x, entry.uv1.y),
                            IM_COL32_WHITE, 3.0f);
                        dl->AddRect(tMin, tMax, Syn::UI::ToU32(p.borderSubtle), 3.0f, 0, 1.0f);
                    } else {
                        Syn::UI::DrawInsetWell(dl, tMin, tMax, Syn::UI::ToU32(p.bgInset), Syn::UI::ToU32(p.borderDark), 3.0f);
                    }
                    ImGui::Dummy(ImVec2(kThumbSize, kThumbSize));
                    ImGui::SameLine(0.0f, 8.0f);
                    ImGui::SetCursorPosY(rowY + textOffsetY);
                    ImGui::TextColored(isSelected || hovered ? p.textPrimary : p.textSecondary, "%s", entry.name.c_str());

                    ImGui::TableSetColumnIndex(1);
                    ImGui::SetCursorPosY(rowY + textOffsetY);
                    {
                        Syn::UI::ScopedFont mono(theme.fonts.mono);
                        ImGui::TextColored(p.textSecondary, "%s", FormatDuration(entry.durationInSeconds).c_str());
                    }

                    ImGui::TableSetColumnIndex(2);
                    ImGui::SetCursorPosY(rowY + textOffsetY);
                    {
                        Syn::UI::ScopedFont mono(theme.fonts.mono);
                        ImGui::TextColored(p.textSecondary, "%u", entry.trackCount);
                    }

                    ImGui::TableSetColumnIndex(3);
                    ImGui::SetCursorPosY(rowY + textOffsetY);
                    {
                        Syn::UI::ScopedFont mono(theme.fonts.mono);
                        ImGui::TextColored(p.textMuted, "#%u", entry.id);
                    }

                    ImGui::PopID();
                }
            }

            ImGui::EndTable();
        }

        ImGui::PopStyleVar();
        ImGui::PopStyleColor(3);
    }

    void AnimationHierarchyView::DrawAnimationTooltip(const AnimationItem& item) const {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;

        BeginStyledPopup();
        if (ImGui::BeginTooltip()) {
            {
                Syn::UI::ScopedFont titleFont(theme.fonts.semiBold);
                ImGui::TextColored(p.textPrimary, "%s", item.name.c_str());
            }
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            if (ImGui::BeginTable("##AnimTipMeta", 2, ImGuiTableFlags_SizingFixedFit)) {
                AddTooltipRow("ID", std::format("#{}", item.id), true);
                AddTooltipRow("Duration", FormatDuration(item.durationInSeconds));
                AddTooltipRow("Frames", std::format("{}", item.frameCount));
                if (item.sampleRate > 0.0f) {
                    AddTooltipRow("Sample Rate", std::format("{:.0f} fps", item.sampleRate));
                }
                AddTooltipRow("Animated Bones", std::format("{}", item.trackCount));
                AddTooltipRow("Skeleton Nodes", std::format("{}", item.nodeCount));
                AddTooltipRow("VRAM", FormatByteSize(item.gpuMemoryBytes));
                if (!item.path.empty() && item.path != item.name) {
                    AddTooltipRow("Path", item.path);
                }
                ImGui::EndTable();
            }

            ImGui::EndTooltip();
        }
        EndStyledPopup();
    }

    void AnimationHierarchyView::DrawAnimationContextMenu(AnimationHierarchyViewModel& vm, const AnimationItem& item) const {
        if (ImGui::MenuItem(SYN_ICON_FILM "  Select")) {
            vm.Dispatch(AnimationHierarchySelectIntent{ item.id, -1 });
        }
        if (ImGui::MenuItem(SYN_ICON_COPY "  Copy Name")) {
            ImGui::SetClipboardText(item.name.c_str());
        }
        if (!item.path.empty() && ImGui::MenuItem(SYN_ICON_COPY "  Copy Path")) {
            ImGui::SetClipboardText(item.path.c_str());
        }
        ImGui::Separator();
        if (ImGui::MenuItem(SYN_ICON_SYNC "  Refresh")) {
            vm.Dispatch(AnimationHierarchyRefreshIntent{});
        }
    }

    void AnimationHierarchyView::DrawSkeletonHierarchyWindow(AnimationHierarchyViewModel& vm, const AnimationHierarchyState& state) {
        const ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;
        if (ImGui::Begin(SYN_ICON_LIST " Animated Nodes", nullptr, windowFlags)) {
            auto& cardOpen = _cardStates.try_emplace("SkeletonNodes", true).first->second;
            const float mainContentBottomY = ImGui::GetWindowPos().y + ImGui::GetWindowContentRegionMax().y;

            RenderNodesTopBar(vm, state);

            if (Syn::UI::BeginCard("Skeleton Nodes", SYN_ICON_BONE, cardOpen)) {
                const float listHeight = std::max(100.0f, mainContentBottomY - ImGui::GetCursorScreenPos().y - 12.0f);

                if (Syn::UI::BeginInsetPanel("AnimNodesTreeScroll", ImVec2(0.0f, listHeight), ImVec2(6.0f, 6.0f), 0)) {
                    const auto& p = Syn::UI::GetTheme().palette;

                    if (state.selectedAnimationId == INVALID_ANIMATION_ID) {
                        const char* msg = "Select an animation to inspect its bone hierarchy.";
                        const ImVec2 ts = ImGui::CalcTextSize(msg);
                        const ImVec2 avail = ImGui::GetContentRegionAvail();
                        ImGui::SetCursorPos(ImVec2(
                            std::max(12.0f, (avail.x - ts.x) * 0.5f),
                            std::max(18.0f, (avail.y - ts.y) * 0.42f)
                        ));
                        ImGui::TextColored(p.textMuted, "%s", msg);
                    } else if (state.flatNodes.empty()) {
                        const char* msg = "No matching bones or nodes.";
                        const ImVec2 ts = ImGui::CalcTextSize(msg);
                        const ImVec2 avail = ImGui::GetContentRegionAvail();
                        ImGui::SetCursorPos(ImVec2(
                            std::max(12.0f, (avail.x - ts.x) * 0.5f),
                            std::max(18.0f, (avail.y - ts.y) * 0.42f)
                        ));
                        ImGui::TextColored(p.textMuted, "%s", msg);
                    } else {
                        constexpr float kRowHeight = 28.0f;
                        constexpr float kRowSpacing = 2.0f;
                        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, kRowSpacing));

                        ImGuiListClipper clipper;
                        clipper.Begin(static_cast<int>(state.flatNodes.size()), kRowHeight + kRowSpacing);
                        while (clipper.Step()) {
                            for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row) {
                                RenderNodeRow(vm, state, state.flatNodes, row);
                            }
                        }

                        ImGui::PopStyleVar();
                    }

                    if (state.selectedAnimationId != INVALID_ANIMATION_ID &&
                        ImGui::IsMouseClicked(ImGuiMouseButton_Left) &&
                        ImGui::IsWindowHovered() && !ImGui::IsAnyItemHovered()) {
                        vm.Dispatch(AnimationHierarchySelectIntent{ state.selectedAnimationId, -1 });
                    }
                }
                Syn::UI::EndInsetPanel();
            }
            Syn::UI::EndCard();
        }
        ImGui::End();
    }

    void AnimationHierarchyView::RenderNodesTopBar(AnimationHierarchyViewModel& vm, const AnimationHierarchyState& state) {
        const float barH = ImGui::GetFrameHeight();
        const ImVec2 btnSize(barH + 2.0f, barH);
        const bool disabled = (state.selectedAnimationId == INVALID_ANIMATION_ID);

        ImGui::BeginChild("##AnimNodesTopBar", ImVec2(0.0f, barH), false,
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

        ImGui::BeginDisabled(disabled);
        if (Syn::UI::IconButton("##ExpandAllAnimNodes", SYN_ICON_EXPAND_ALL, "Expand All", false, btnSize)) {
            vm.Dispatch(AnimationHierarchyExpandAllNodesIntent{});
        }
        ImGui::SameLine(0.0f, 3.0f);
        if (Syn::UI::IconButton("##CollapseAllAnimNodes", SYN_ICON_COLLAPSE_ALL, "Collapse All", false, btnSize)) {
            vm.Dispatch(AnimationHierarchyCollapseAllNodesIntent{});
        }
        ImGui::SameLine(0.0f, 6.0f);

        char searchBuffer[256];
        std::strncpy(searchBuffer, state.nodeSearchQuery.c_str(), sizeof(searchBuffer));
        searchBuffer[sizeof(searchBuffer) - 1] = '\0';

        if (Syn::UI::SearchInput("##SearchAnimNodes", "Search bones / nodes...", searchBuffer, sizeof(searchBuffer))) {
            vm.Dispatch(AnimationHierarchySetNodeSearchIntent{ std::string(searchBuffer) });
        }
        ImGui::EndDisabled();

        ImGui::EndChild();
        ImGui::Spacing();
    }

    void AnimationHierarchyView::RenderNodeRow(AnimationHierarchyViewModel& vm, const AnimationHierarchyState& state,
        const std::vector<AnimationHierarchyNode>& nodes, int rowIndex)
    {
        const auto& p = Syn::UI::GetTheme().palette;
        const AnimationHierarchyNode& node = nodes[rowIndex];

        bool isLastSibling = true;
        uint32_t ancestorContinueMask = 0;
        Syn::UI::ComputeTreeRowGuides(nodes, rowIndex, isLastSibling, ancestorContinueMask);

        const uint64_t rowId = (static_cast<uint64_t>(node.animationId) << 32) | static_cast<uint32_t>(node.descriptorIndex + 2);

        Syn::UI::TreeRowDesc desc;
        desc.id = rowId;
        desc.label = node.name.c_str();
        desc.icon = node.icon.c_str();
        if (node.isAnimatedNode) {
            desc.iconColor = &p.accentText;
        }
        desc.depth = node.depth;
        desc.isLastSibling = isLastSibling;
        desc.ancestorContinueMask = ancestorContinueMask;
        desc.hasChildren = node.hasChildren;
        desc.isExpanded = node.isExpanded;
        desc.isSelected = (state.selectedAnimationId == node.animationId && state.selectedDescriptorIndex == node.descriptorIndex);
        desc.showVisibilityToggle = false;
        desc.showLockToggle = false;

        desc.onContextMenu = [this, &vm, &node]() {
            DrawNodeContextMenu(vm, node);
        };

        const Syn::UI::TreeRowResult res = Syn::UI::DrawTreeRow(desc);

        if (res.toggleExpand) {
            vm.Dispatch(AnimationHierarchyToggleExpandIntent{ node.animationId, node.descriptorIndex, !node.isExpanded });
        }
        if (res.clicked) {
            vm.Dispatch(AnimationHierarchySelectIntent{ node.animationId, node.descriptorIndex });
        }
        if (res.hovered) {
            DrawNodeTooltip(state, node);
        }
    }

    void AnimationHierarchyView::DrawNodeTooltip(const AnimationHierarchyState& state, const AnimationHierarchyNode& node) const {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;

        BeginStyledPopup();
        if (ImGui::BeginTooltip()) {
            {
                Syn::UI::ScopedFont titleFont(theme.fonts.semiBold);
                ImGui::TextColored(p.textPrimary, "%s  %s", node.icon.c_str(), node.name.c_str());
            }
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            if (ImGui::BeginTable("##AnimNodeTip", 2, ImGuiTableFlags_SizingFixedFit)) {
                const char* kind = node.isRootAnimation
                    ? "Animation Root"
                    : (node.isAnimatedNode ? "Animated Bone" : "Static Skeleton Node");
                AddTooltipRow("Type", kind, true);

                if (node.isRootAnimation) {
                    AddTooltipRow("Duration", FormatDuration(state.selectedDurationSeconds));
                    AddTooltipRow("Frames", std::format("{}", state.selectedFrameCount));
                    if (state.selectedSampleRate > 0.0f) {
                        AddTooltipRow("Sample Rate", std::format("{:.0f} fps", state.selectedSampleRate));
                    }
                    AddTooltipRow("Animated Bones", std::format("{} / {}", state.totalAnimatedBones, state.totalSkeletonNodes));
                } else {
                    AddTooltipRow("Node Index", std::format("#{}", node.nodeIndex));
                    if (node.isAnimatedNode) {
                        AddTooltipRow("Track Index", std::format("#{}", node.trackIndex));
                        AddTooltipRow("Position Keys", std::format("{}", node.positionKeyCount));
                        AddTooltipRow("Rotation Keys", std::format("{}", node.rotationKeyCount));
                        AddTooltipRow("Scale Keys", std::format("{}", node.scaleKeyCount));
                    }
                }
                ImGui::EndTable();
            }

            ImGui::EndTooltip();
        }
        EndStyledPopup();
    }

    void AnimationHierarchyView::DrawNodeContextMenu(AnimationHierarchyViewModel& vm, const AnimationHierarchyNode& node) const {
        if (ImGui::MenuItem(SYN_ICON_BONE "  Select")) {
            vm.Dispatch(AnimationHierarchySelectIntent{ node.animationId, node.descriptorIndex });
        }
        if (ImGui::MenuItem(SYN_ICON_COPY "  Copy Name")) {
            ImGui::SetClipboardText(node.name.c_str());
        }
        ImGui::Separator();
        if (ImGui::MenuItem(SYN_ICON_EXPAND_ALL "  Expand All")) {
            vm.Dispatch(AnimationHierarchyExpandAllNodesIntent{});
        }
        if (ImGui::MenuItem(SYN_ICON_COLLAPSE_ALL "  Collapse All")) {
            vm.Dispatch(AnimationHierarchyCollapseAllNodesIntent{});
        }
    }
}
