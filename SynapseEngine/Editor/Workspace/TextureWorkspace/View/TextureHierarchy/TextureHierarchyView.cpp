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

#include "TextureHierarchyView.h"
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

        const char* GetSortModeLabel(TextureSortMode mode) {
            switch (mode) {
                case TextureSortMode::NameAsc:        return "Name (A - Z)";
                case TextureSortMode::NameDesc:       return "Name (Z - A)";
                case TextureSortMode::IdAsc:          return "ID (Ascending)";
                case TextureSortMode::IdDesc:         return "ID (Descending)";
                case TextureSortMode::ResolutionDesc: return "Resolution (Largest)";
                case TextureSortMode::MemoryDesc:     return "VRAM (Largest)";
                default:                              return "Name (A - Z)";
            }
        }
    }

    void TextureHierarchyView::Draw(TextureHierarchyViewModel& vm) {
        const TextureHierarchyState& state = vm.GetState();

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));
        const ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;

        if (ImGui::Begin(SYN_ICON_IMAGE " Textures", nullptr, windowFlags)) {
            auto getCardState = [this](const char* name) -> bool& {
                std::string key(name);
                if (_cardStates.find(key) == _cardStates.end()) _cardStates[key] = true;
                return _cardStates[key];
            };

            const float mainContentBottomY = ImGui::GetWindowPos().y + ImGui::GetWindowContentRegionMax().y;

            RenderTopBar(vm, state);

            ImGui::Spacing();

            constexpr const char* CardTexturesTitle = "Textures";
            if (Syn::UI::BeginCard(CardTexturesTitle, SYN_ICON_IMAGE, getCardState(CardTexturesTitle))) {
                const float gridHeight = std::max(80.0f, mainContentBottomY - ImGui::GetCursorScreenPos().y - 12.0f);
                const ImGuiWindowFlags insetFlags = (state.viewMode == TextureViewMode::List)
                    ? (ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse)
                    : ImGuiWindowFlags_None;

                if (Syn::UI::BeginInsetPanel("TextureGridScroll", ImVec2(0.0f, gridHeight), ImVec2(8.0f, 8.0f), insetFlags)) {
                    if (state.filteredNodes.empty()) {
                        const auto& p = Syn::UI::GetTheme().palette;
                        const bool hasSearch = !state.searchQuery.empty();
                        const char* msg = hasSearch ? "No matching textures." : "No textures loaded.";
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
                                vm.Dispatch(TextureSetSearchQueryIntent{ "" });
                            }
                        }
                    } else if (state.viewMode == TextureViewMode::Grid) {
                        RenderTextureGrid(vm, state);
                    } else {
                        RenderTextureList(vm, state);
                    }

                    // Click empty space inside panel to deselect
                    if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && ImGui::IsWindowHovered() && !ImGui::IsAnyItemHovered()) {
                        vm.Dispatch(TextureSelectIntent{ INVALID_TEXTURE_ID });
                    }

                    // Right-click empty space context menu
                    BeginStyledPopup();
                    if (ImGui::BeginPopupContextWindow("##TextureListEmptyCtx",
                        ImGuiPopupFlags_MouseButtonRight | ImGuiPopupFlags_NoOpenOverItems)) {
                        if (ImGui::MenuItem(SYN_ICON_SYNC "  Refresh")) {
                            vm.Dispatch(TextureRefreshIntent{});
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

    void TextureHierarchyView::RenderTopBar(TextureHierarchyViewModel& vm, const TextureHierarchyState& state) {
        const float barH = ImGui::GetFrameHeight();
        const ImVec2 btnSize(barH + 2.0f, barH);
        constexpr float kGap = 3.0f;

        ImGui::BeginChild("##TextureTopBar", ImVec2(0.0f, barH), false,
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

        if (Syn::UI::IconButton("##TexRefresh", SYN_ICON_SYNC, "Refresh texture list", false, btnSize)) {
            vm.Dispatch(TextureRefreshIntent{});
        }

        ImGui::SameLine(0.0f, 6.0f);

        const float rightButtonsW = (btnSize.x * 2.0f) + kGap;
        const float searchW = std::max(60.0f, ImGui::GetContentRegionAvail().x - rightButtonsW - 6.0f);

        char searchBuffer[256];
        std::strncpy(searchBuffer, state.searchQuery.c_str(), sizeof(searchBuffer));
        searchBuffer[sizeof(searchBuffer) - 1] = '\0';

        if (Syn::UI::SearchInput("##SearchTextures", "Search textures...", searchBuffer, sizeof(searchBuffer), searchW)) {
            vm.Dispatch(TextureSetSearchQueryIntent{ std::string(searchBuffer) });
        }

        ImGui::SameLine(0.0f, 6.0f);
        const bool isList = (state.viewMode == TextureViewMode::List);
        if (Syn::UI::IconButton("##TexViewMode",
            isList ? SYN_ICON_TH : SYN_ICON_LIST,
            isList ? "Switch to Grid View" : "Switch to List View",
            false, btnSize)) {
            vm.Dispatch(TextureSetViewModeIntent{ isList ? TextureViewMode::Grid : TextureViewMode::List });
        }

        ImGui::SameLine(0.0f, kGap);
        if (Syn::UI::IconButton("##TexSettings", SYN_ICON_COG, "Texture List Settings", false, btnSize)) {
            ImGui::OpenPopup("TextureHierarchySettingsPopup");
        }
        RenderSettingsPopup(vm, state);

        ImGui::EndChild();
    }

    void TextureHierarchyView::RenderSettingsPopup(TextureHierarchyViewModel& vm, const TextureHierarchyState& state) {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;

        BeginStyledPopup();
        ImGui::SetNextWindowSizeConstraints(ImVec2(255.0f, 0.0f), ImVec2(320.0f, 360.0f));
        if (ImGui::BeginPopup("TextureHierarchySettingsPopup")) {
            {
                Syn::UI::ScopedFont titleFont(theme.fonts.semiBold);
                ImGui::TextColored(p.textPrimary, "Texture List Settings");
            }
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            ImGui::TextColored(p.textSecondary, "Thumbnail Size");
            float thumbSize = state.thumbnailSize;
            ImGui::SetNextItemWidth(-1.0f);
            if (Syn::UI::SliderFloat("##TexThumbSize", &thumbSize, 56.0f, 160.0f, "%.0f px")) {
                vm.Dispatch(TextureSetThumbnailSizeIntent{ thumbSize });
            }

            ImGui::Spacing();

            ImGui::TextColored(p.textSecondary, "View Mode");
            const float halfW = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
            if (Syn::UI::ToggleButton(SYN_ICON_TH " Grid", state.viewMode == TextureViewMode::Grid, ImVec2(halfW, 28.0f))) {
                vm.Dispatch(TextureSetViewModeIntent{ TextureViewMode::Grid });
            }
            ImGui::SameLine();
            if (Syn::UI::ToggleButton(SYN_ICON_LIST " List", state.viewMode == TextureViewMode::List, ImVec2(halfW, 28.0f))) {
                vm.Dispatch(TextureSetViewModeIntent{ TextureViewMode::List });
            }

            ImGui::Spacing();

            ImGui::TextColored(p.textSecondary, "Sort By");
            ImGui::SetNextItemWidth(-1.0f);
            if (ImGui::BeginCombo("##TexSortMode", GetSortModeLabel(state.sortMode))) {
                constexpr TextureSortMode kModes[] = {
                    TextureSortMode::NameAsc,
                    TextureSortMode::NameDesc,
                    TextureSortMode::ResolutionDesc,
                    TextureSortMode::MemoryDesc,
                    TextureSortMode::IdAsc,
                    TextureSortMode::IdDesc
                };
                for (TextureSortMode mode : kModes) {
                    const bool isSel = (state.sortMode == mode);
                    if (ImGui::Selectable(GetSortModeLabel(mode), isSel)) {
                        vm.Dispatch(TextureSetSortModeIntent{ mode });
                    }
                    if (isSel) ImGui::SetItemDefaultFocus();
                }
                ImGui::EndCombo();
            }

            ImGui::EndPopup();
        }
        EndStyledPopup();
    }

    void TextureHierarchyView::RenderTextureGrid(TextureHierarchyViewModel& vm, const TextureHierarchyState& state) {
        const auto& entries = state.filteredNodes;
        const auto& p = Syn::UI::GetTheme().palette;

        Syn::UI::ItemCardContainer("TextureGrid", static_cast<int>(entries.size()), state.thumbnailSize,
            [&](int index) {
                const TextureNode& entry = entries[index];

                Syn::UI::ItemCardDesc desc;
                desc.id = entry.path.empty() ? entry.name.c_str() : entry.path.c_str();
                desc.title = entry.name.c_str();

                if (entry.handle != InvalidTextureHandle) {
                    desc.texture = entry.handle;
                } else {
                    desc.texture = InvalidTextureHandle;
                    desc.glyph = SYN_ICON_IMAGE;
                    desc.glyphColor = p.textMuted;
                }

                desc.selected = (state.selectedTexture == entry.id);

                desc.events.onClick = [&vm, &entry]() {
                    vm.Dispatch(TextureSelectIntent{ entry.id });
                };

                desc.events.onDragDropSource = [&entry]() {
                    ImGui::SetDragDropPayload("TEXTURE_ID", &entry.id, sizeof(uint32_t));
                    ImGui::TextUnformatted(entry.name.c_str());
                };

                desc.events.onContextMenu = [this, &vm, &entry]() {
                    DrawTextureContextMenu(vm, entry);
                };

                desc.events.onTooltip = [this, &entry]() {
                    DrawTextureTooltip(entry);
                };

                Syn::UI::ItemCard(desc, state.thumbnailSize);
            }, 10.0f);
    }

    void TextureHierarchyView::RenderTextureList(TextureHierarchyViewModel& vm, const TextureHierarchyState& state) {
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
        if (ImGui::BeginTable("##TextureListTable", 4, flags, outerSize)) {
            ImGui::TableSetupScrollFreeze(0, 1);
            ImGui::TableSetupColumn("Name",       ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_DefaultSort, 0.50f, 0);
            ImGui::TableSetupColumn("Resolution", ImGuiTableColumnFlags_WidthStretch, 0.20f, 1);
            ImGui::TableSetupColumn("VRAM",       ImGuiTableColumnFlags_WidthStretch, 0.16f, 2);
            ImGui::TableSetupColumn("ID",         ImGuiTableColumnFlags_WidthStretch, 0.14f, 3);

            if (ImGuiTableSortSpecs* sortSpecs = ImGui::TableGetSortSpecs()) {
                if (sortSpecs->SpecsDirty) {
                    sortSpecs->SpecsDirty = false;
                    if (sortSpecs->SpecsCount > 0) {
                        const ImGuiTableColumnSortSpecs& spec = sortSpecs->Specs[0];
                        const bool asc = (spec.SortDirection == ImGuiSortDirection_Ascending);
                        switch (spec.ColumnUserID) {
                            case 0: vm.Dispatch(TextureSetSortModeIntent{ asc ? TextureSortMode::NameAsc : TextureSortMode::NameDesc }); break;
                            case 1: vm.Dispatch(TextureSetSortModeIntent{ TextureSortMode::ResolutionDesc }); break;
                            case 2: vm.Dispatch(TextureSetSortModeIntent{ TextureSortMode::MemoryDesc }); break;
                            case 3: vm.Dispatch(TextureSetSortModeIntent{ asc ? TextureSortMode::IdAsc : TextureSortMode::IdDesc }); break;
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
                    const TextureNode& entry = entries[i];
                    const bool isSelected = (state.selectedTexture == entry.id);

                    ImGui::TableNextRow(ImGuiTableRowFlags_None, kRowH);
                    ImGui::PushID(static_cast<int>(entry.id));

                    ImGui::TableSetColumnIndex(0);
                    const float col0X = ImGui::GetCursorPosX();
                    const float rowY = ImGui::GetCursorPosY();
                    const float textOffsetY = std::max(0.0f, (kRowH - ImGui::GetTextLineHeight()) * 0.5f);

                    ImGui::PushStyleColor(ImGuiCol_Header, Syn::UI::WithAlpha(p.accent, 0.24f));
                    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, p.bgSurfaceHover);
                    ImGui::PushStyleColor(ImGuiCol_HeaderActive, Syn::UI::WithAlpha(p.accentActive, 0.30f));

                    const bool clicked = ImGui::Selectable("##TexRowSel", isSelected,
                        ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap,
                        ImVec2(0.0f, kRowH));
                    const bool hovered = ImGui::IsItemHovered();
                    const bool rightClicked = hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Right);

                    ImGui::PopStyleColor(3);

                    if (clicked || rightClicked) {
                        vm.Dispatch(TextureSelectIntent{ entry.id });
                    }

                    if (ImGui::BeginDragDropSource()) {
                        ImGui::SetDragDropPayload("TEXTURE_ID", &entry.id, sizeof(uint32_t));
                        ImGui::TextUnformatted(entry.name.c_str());
                        ImGui::EndDragDropSource();
                    }

                    BeginStyledPopup();
                    if (ImGui::BeginPopupContextItem("##TexRowCtx")) {
                        DrawTextureContextMenu(vm, entry);
                        ImGui::EndPopup();
                    }
                    EndStyledPopup();

                    if (hovered) {
                        DrawTextureTooltip(entry);
                    }

                    // Rounded thumbnail + filename
                    ImGui::SetCursorPos(ImVec2(col0X + 2.0f, rowY + (kRowH - kThumbSize) * 0.5f));
                    const ImVec2 tMin = ImGui::GetCursorScreenPos();
                    const ImVec2 tMax(tMin.x + kThumbSize, tMin.y + kThumbSize);
                    ImDrawList* dl = ImGui::GetWindowDrawList();
                    if (entry.handle != InvalidTextureHandle) {
                        dl->AddImageRounded(entry.handle, tMin, tMax, ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f), IM_COL32_WHITE, 3.0f);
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
                        ImGui::TextColored(p.textSecondary, "%ux%u", entry.width, entry.height);
                    }

                    ImGui::TableSetColumnIndex(2);
                    ImGui::SetCursorPosY(rowY + textOffsetY);
                    {
                        Syn::UI::ScopedFont mono(theme.fonts.mono);
                        ImGui::TextColored(p.textMuted, "%s", FormatByteSize(entry.gpuMemoryBytes).c_str());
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

    void TextureHierarchyView::DrawTextureTooltip(const TextureNode& node) const {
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

            if (ImGui::BeginTable("##TexTipMeta", 2, ImGuiTableFlags_SizingFixedFit)) {
                AddTooltipRow("ID", std::format("#{}", node.id), true);
                if (node.width > 0 && node.height > 0) {
                    AddTooltipRow("Resolution", std::format("{} x {}", node.width, node.height));
                }
                AddTooltipRow("Mip Levels", std::format("{}", node.mipLevels));
                AddTooltipRow("VRAM", FormatByteSize(node.gpuMemoryBytes));
                if (!node.path.empty() && node.path != node.name) {
                    AddTooltipRow("Path", node.path);
                }
                ImGui::EndTable();
            }

            ImGui::EndTooltip();
        }
        EndStyledPopup();
    }

    void TextureHierarchyView::DrawTextureContextMenu(TextureHierarchyViewModel& vm, const TextureNode& node) const {
        if (ImGui::MenuItem(SYN_ICON_IMAGE "  Select")) {
            vm.Dispatch(TextureSelectIntent{ node.id });
        }
        if (ImGui::MenuItem(SYN_ICON_COPY "  Copy Name")) {
            ImGui::SetClipboardText(node.name.c_str());
        }
        if (!node.path.empty() && ImGui::MenuItem(SYN_ICON_COPY "  Copy Path")) {
            ImGui::SetClipboardText(node.path.c_str());
        }
        ImGui::Separator();
        if (ImGui::MenuItem(SYN_ICON_SYNC "  Refresh")) {
            vm.Dispatch(TextureRefreshIntent{});
        }
    }
}
