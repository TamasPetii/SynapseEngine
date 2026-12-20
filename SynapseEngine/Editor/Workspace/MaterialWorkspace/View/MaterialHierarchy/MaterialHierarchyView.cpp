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

#include "MaterialHierarchyView.h"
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

        const char* GetSortModeLabel(MaterialSortMode mode) {
            switch (mode) {
                case MaterialSortMode::NameAsc:  return "Name (A - Z)";
                case MaterialSortMode::NameDesc: return "Name (Z - A)";
                case MaterialSortMode::IdAsc:    return "ID (Ascending)";
                case MaterialSortMode::IdDesc:   return "ID (Descending)";
                default:                         return "Name (A - Z)";
            }
        }
    }

    void MaterialHierarchyView::Draw(MaterialHierarchyViewModel& vm) {
        const MaterialHierarchyState& state = vm.GetState();

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));
        const ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;

        if (ImGui::Begin(SYN_ICON_BRUSH " Materials", nullptr, windowFlags)) {
            auto getCardState = [this](const char* name) -> bool& {
                std::string key(name);
                if (_cardStates.find(key) == _cardStates.end()) _cardStates[key] = true;
                return _cardStates[key];
            };

            const float mainContentBottomY = ImGui::GetWindowPos().y + ImGui::GetWindowContentRegionMax().y;

            RenderTopBar(vm, state);

            ImGui::Spacing();

            constexpr const char* CardMaterialsTitle = "Materials";
            if (Syn::UI::BeginCard(CardMaterialsTitle, SYN_ICON_BRUSH, getCardState(CardMaterialsTitle))) {
                const float gridHeight = std::max(80.0f, mainContentBottomY - ImGui::GetCursorScreenPos().y - 12.0f);
                const ImGuiWindowFlags insetFlags = (state.viewMode == MaterialViewMode::List)
                    ? (ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse)
                    : ImGuiWindowFlags_None;

                if (Syn::UI::BeginInsetPanel("MaterialGridScroll", ImVec2(0.0f, gridHeight), ImVec2(8.0f, 8.0f), insetFlags)) {
                    if (state.filteredNodes.empty()) {
                        const auto& p = Syn::UI::GetTheme().palette;
                        const bool hasSearch = !state.searchQuery.empty();
                        const char* msg = hasSearch ? "No matching materials." : "No materials loaded.";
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
                                vm.Dispatch(MaterialSetSearchQueryIntent{ "" });
                            }
                        }
                    } else if (state.viewMode == MaterialViewMode::Grid) {
                        RenderMaterialGrid(vm, state);
                    } else {
                        RenderMaterialList(vm, state);
                    }

                    // Click empty space inside panel to deselect
                    if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && ImGui::IsWindowHovered() && !ImGui::IsAnyItemHovered()) {
                        vm.Dispatch(MaterialSelectIntent{ INVALID_MATERIAL_ID });
                    }

                    // Right-click empty space context menu
                    BeginStyledPopup();
                    if (ImGui::BeginPopupContextWindow("##MaterialListEmptyCtx",
                        ImGuiPopupFlags_MouseButtonRight | ImGuiPopupFlags_NoOpenOverItems)) {
                        if (ImGui::MenuItem(SYN_ICON_PLUS "  New Material...")) {
                            std::strncpy(_newMaterialName, "NewMaterial", sizeof(_newMaterialName));
                            _newMaterialName[sizeof(_newMaterialName) - 1] = '\0';
                            _openCreatePopup = true;
                        }
                        if (ImGui::MenuItem(SYN_ICON_SYNC "  Refresh")) {
                            vm.Dispatch(MaterialRefreshIntent{});
                        }
                        ImGui::EndPopup();
                    }
                    EndStyledPopup();
                }
                Syn::UI::EndInsetPanel();
            }
            Syn::UI::EndCard();

            RenderCreateMaterialPopup(vm);
        }
        ImGui::End();
        ImGui::PopStyleVar();
    }

    void MaterialHierarchyView::RenderTopBar(MaterialHierarchyViewModel& vm, const MaterialHierarchyState& state) {
        const float barH = ImGui::GetFrameHeight();
        const ImVec2 btnSize(barH + 2.0f, barH);
        constexpr float kGap = 3.0f;

        ImGui::BeginChild("##MaterialTopBar", ImVec2(0.0f, barH), false,
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

        if (Syn::UI::BeveledButton(SYN_ICON_PLUS " Add", ImVec2(0.0f, barH))) {
            std::strncpy(_newMaterialName, "NewMaterial", sizeof(_newMaterialName));
            _newMaterialName[sizeof(_newMaterialName) - 1] = '\0';
            _openCreatePopup = true;
        }
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Create a new material");
        }

        ImGui::SameLine(0.0f, kGap + 2.0f);
        if (Syn::UI::IconButton("##MatRefresh", SYN_ICON_SYNC, "Refresh material list", false, btnSize)) {
            vm.Dispatch(MaterialRefreshIntent{});
        }

        ImGui::SameLine(0.0f, 6.0f);

        const float rightButtonsW = (btnSize.x * 2.0f) + kGap;
        const float searchW = std::max(60.0f, ImGui::GetContentRegionAvail().x - rightButtonsW - 6.0f);

        char searchBuffer[256];
        std::strncpy(searchBuffer, state.searchQuery.c_str(), sizeof(searchBuffer));
        searchBuffer[sizeof(searchBuffer) - 1] = '\0';

        if (Syn::UI::SearchInput("##SearchMaterials", "Search materials...", searchBuffer, sizeof(searchBuffer), searchW)) {
            vm.Dispatch(MaterialSetSearchQueryIntent{ std::string(searchBuffer) });
        }

        ImGui::SameLine(0.0f, 6.0f);
        const bool isList = (state.viewMode == MaterialViewMode::List);
        if (Syn::UI::IconButton("##MatViewMode",
            isList ? SYN_ICON_TH : SYN_ICON_LIST,
            isList ? "Switch to Grid View" : "Switch to List View",
            false, btnSize)) {
            vm.Dispatch(MaterialSetViewModeIntent{ isList ? MaterialViewMode::Grid : MaterialViewMode::List });
        }

        ImGui::SameLine(0.0f, kGap);
        if (Syn::UI::IconButton("##MatSettings", SYN_ICON_COG, "Material List Settings", false, btnSize)) {
            ImGui::OpenPopup("MaterialHierarchySettingsPopup");
        }
        RenderSettingsPopup(vm, state);

        ImGui::EndChild();
    }

    void MaterialHierarchyView::RenderSettingsPopup(MaterialHierarchyViewModel& vm, const MaterialHierarchyState& state) {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;

        BeginStyledPopup();
        ImGui::SetNextWindowSizeConstraints(ImVec2(255.0f, 0.0f), ImVec2(320.0f, 360.0f));
        if (ImGui::BeginPopup("MaterialHierarchySettingsPopup")) {
            {
                Syn::UI::ScopedFont titleFont(theme.fonts.semiBold);
                ImGui::TextColored(p.textPrimary, "Material List Settings");
            }
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            ImGui::TextColored(p.textSecondary, "Thumbnail Size");
            float thumbSize = state.thumbnailSize;
            ImGui::SetNextItemWidth(-1.0f);
            if (Syn::UI::SliderFloat("##MatThumbSize", &thumbSize, 56.0f, 160.0f, "%.0f px")) {
                vm.Dispatch(MaterialSetThumbnailSizeIntent{ thumbSize });
            }

            ImGui::Spacing();

            ImGui::TextColored(p.textSecondary, "View Mode");
            const float halfW = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
            if (Syn::UI::ToggleButton(SYN_ICON_TH " Grid", state.viewMode == MaterialViewMode::Grid, ImVec2(halfW, 28.0f))) {
                vm.Dispatch(MaterialSetViewModeIntent{ MaterialViewMode::Grid });
            }
            ImGui::SameLine();
            if (Syn::UI::ToggleButton(SYN_ICON_LIST " List", state.viewMode == MaterialViewMode::List, ImVec2(halfW, 28.0f))) {
                vm.Dispatch(MaterialSetViewModeIntent{ MaterialViewMode::List });
            }

            ImGui::Spacing();

            ImGui::TextColored(p.textSecondary, "Sort By");
            ImGui::SetNextItemWidth(-1.0f);
            if (ImGui::BeginCombo("##MatSortMode", GetSortModeLabel(state.sortMode))) {
                constexpr MaterialSortMode kModes[] = {
                    MaterialSortMode::NameAsc,
                    MaterialSortMode::NameDesc,
                    MaterialSortMode::IdAsc,
                    MaterialSortMode::IdDesc
                };
                for (MaterialSortMode mode : kModes) {
                    const bool isSel = (state.sortMode == mode);
                    if (ImGui::Selectable(GetSortModeLabel(mode), isSel)) {
                        vm.Dispatch(MaterialSetSortModeIntent{ mode });
                    }
                    if (isSel) ImGui::SetItemDefaultFocus();
                }
                ImGui::EndCombo();
            }

            ImGui::EndPopup();
        }
        EndStyledPopup();
    }

    void MaterialHierarchyView::RenderCreateMaterialPopup(MaterialHierarchyViewModel& vm) {
        if (_openCreatePopup) {
            ImGui::OpenPopup("CreateMaterialModal");
            _openCreatePopup = false;
        }

        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;

        BeginStyledPopup();
        ImGui::SetNextWindowSize(ImVec2(300.0f, 0.0f), ImGuiCond_Appearing);
        if (ImGui::BeginPopupModal("CreateMaterialModal", nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar)) {
            {
                Syn::UI::ScopedFont titleFont(theme.fonts.semiBold);
                ImGui::TextColored(p.textPrimary, SYN_ICON_BRUSH "  New Material");
            }
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            if (ImGui::IsWindowAppearing()) {
                ImGui::SetKeyboardFocusHere();
            }
            ImGui::SetNextItemWidth(-1.0f);
            const bool enterPressed = ImGui::InputTextWithHint("##NewMatName", "Material name...", _newMaterialName, sizeof(_newMaterialName),
                ImGuiInputTextFlags_EnterReturnsTrue);

            ImGui::Spacing();

            const bool validName = (_newMaterialName[0] != '\0');
            const float halfW = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;

            ImGui::BeginDisabled(!validName);
            if (Syn::UI::BeveledButton("Create", ImVec2(halfW, 0.0f), true) || (enterPressed && validName)) {
                vm.Dispatch(MaterialCreateIntent{ std::string(_newMaterialName) });
                _newMaterialName[0] = '\0';
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndDisabled();

            ImGui::SameLine();
            if (Syn::UI::BeveledButton("Cancel", ImVec2(halfW, 0.0f), false) || ImGui::IsKeyPressed(ImGuiKey_Escape)) {
                _newMaterialName[0] = '\0';
                ImGui::CloseCurrentPopup();
            }

            ImGui::EndPopup();
        }
        EndStyledPopup();
    }

    void MaterialHierarchyView::RenderMaterialGrid(MaterialHierarchyViewModel& vm, const MaterialHierarchyState& state) {
        const auto& entries = state.filteredNodes;
        const auto& p = Syn::UI::GetTheme().palette;

        Syn::UI::ItemCardContainer("MaterialGrid", static_cast<int>(entries.size()), state.thumbnailSize,
            [&](int index) {
                const MaterialNode& entry = entries[index];

                Syn::UI::ItemCardDesc desc;
                desc.id = entry.path.c_str();
                desc.title = entry.name.c_str();

                if (entry.hasPreview && state.atlasHandle) {
                    desc.texture = state.atlasHandle;
                    desc.uv0 = ImVec2(entry.uv0.x, entry.uv0.y);
                    desc.uv1 = ImVec2(entry.uv1.x, entry.uv1.y);
                } else {
                    desc.texture = InvalidTextureHandle;
                    desc.glyph = SYN_ICON_BRUSH;
                    desc.glyphColor = p.textMuted;
                }

                desc.selected = (state.selectedMaterial == entry.id);

                desc.events.onClick = [&vm, &entry]() {
                    vm.Dispatch(MaterialSelectIntent{ entry.id });
                };

                desc.events.onDragDropSource = [&entry]() {
                    ImGui::SetDragDropPayload("MATERIAL_ID", &entry.id, sizeof(uint32_t));
                    ImGui::TextUnformatted(entry.name.c_str());
                };

                desc.events.onContextMenu = [this, &vm, &entry]() {
                    DrawMaterialContextMenu(vm, entry);
                };

                desc.events.onTooltip = [this, &entry]() {
                    DrawMaterialTooltip(entry);
                };

                Syn::UI::ItemCard(desc, state.thumbnailSize);
            }, 10.0f);
    }

    void MaterialHierarchyView::RenderMaterialList(MaterialHierarchyViewModel& vm, const MaterialHierarchyState& state) {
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
        if (ImGui::BeginTable("##MaterialListTable", 2, flags, outerSize)) {
            ImGui::TableSetupScrollFreeze(0, 1);
            ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_DefaultSort, 0.78f, 0);
            ImGui::TableSetupColumn("ID", ImGuiTableColumnFlags_WidthStretch, 0.22f, 1);

            if (ImGuiTableSortSpecs* sortSpecs = ImGui::TableGetSortSpecs()) {
                if (sortSpecs->SpecsDirty) {
                    sortSpecs->SpecsDirty = false;
                    if (sortSpecs->SpecsCount > 0) {
                        const ImGuiTableColumnSortSpecs& spec = sortSpecs->Specs[0];
                        const bool asc = (spec.SortDirection == ImGuiSortDirection_Ascending);
                        if (spec.ColumnUserID == 0) {
                            vm.Dispatch(MaterialSetSortModeIntent{ asc ? MaterialSortMode::NameAsc : MaterialSortMode::NameDesc });
                        } else {
                            vm.Dispatch(MaterialSetSortModeIntent{ asc ? MaterialSortMode::IdAsc : MaterialSortMode::IdDesc });
                        }
                    }
                }
            }

            ImGui::TableNextRow(ImGuiTableRowFlags_Headers);
            for (int col = 0; col < 2; ++col) {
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
                    const MaterialNode& entry = entries[i];
                    const bool isSelected = (state.selectedMaterial == entry.id);

                    ImGui::TableNextRow(ImGuiTableRowFlags_None, kRowH);
                    ImGui::PushID(static_cast<int>(entry.id));

                    ImGui::TableSetColumnIndex(0);
                    const float col0X = ImGui::GetCursorPosX();
                    const float rowY = ImGui::GetCursorPosY();
                    const float textOffsetY = std::max(0.0f, (kRowH - ImGui::GetTextLineHeight()) * 0.5f);

                    ImGui::PushStyleColor(ImGuiCol_Header, Syn::UI::WithAlpha(p.accent, 0.24f));
                    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, p.bgSurfaceHover);
                    ImGui::PushStyleColor(ImGuiCol_HeaderActive, Syn::UI::WithAlpha(p.accentActive, 0.30f));

                    const bool clicked = ImGui::Selectable("##MatRowSel", isSelected,
                        ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap,
                        ImVec2(0.0f, kRowH));
                    const bool hovered = ImGui::IsItemHovered();
                    const bool rightClicked = hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Right);

                    ImGui::PopStyleColor(3);

                    if (clicked || rightClicked) {
                        vm.Dispatch(MaterialSelectIntent{ entry.id });
                    }

                    if (ImGui::BeginDragDropSource()) {
                        ImGui::SetDragDropPayload("MATERIAL_ID", &entry.id, sizeof(uint32_t));
                        ImGui::TextUnformatted(entry.name.c_str());
                        ImGui::EndDragDropSource();
                    }

                    BeginStyledPopup();
                    if (ImGui::BeginPopupContextItem("##MatRowCtx")) {
                        DrawMaterialContextMenu(vm, entry);
                        ImGui::EndPopup();
                    }
                    EndStyledPopup();

                    if (hovered) {
                        DrawMaterialTooltip(entry);
                    }

                    // Small rounded preview swatch + name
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

    void MaterialHierarchyView::DrawMaterialTooltip(const MaterialNode& node) const {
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

            if (ImGui::BeginTable("##MatTipMeta", 2, ImGuiTableFlags_SizingFixedFit)) {
                AddTooltipRow("ID", std::format("#{}", node.id), true);
                if (!node.path.empty() && node.path != node.name) {
                    AddTooltipRow("Path", node.path);
                }
                ImGui::EndTable();
            }

            ImGui::EndTooltip();
        }
        EndStyledPopup();
    }

    void MaterialHierarchyView::DrawMaterialContextMenu(MaterialHierarchyViewModel& vm, const MaterialNode& node) const {
        if (ImGui::MenuItem(SYN_ICON_BRUSH "  Select")) {
            vm.Dispatch(MaterialSelectIntent{ node.id });
        }
        if (ImGui::MenuItem(SYN_ICON_COPY "  Duplicate Material")) {
            vm.Dispatch(MaterialDuplicateIntent{ node.id });
        }
        if (ImGui::MenuItem(SYN_ICON_COPY "  Copy Name")) {
            ImGui::SetClipboardText(node.name.c_str());
        }
        ImGui::Separator();
        if (ImGui::MenuItem(SYN_ICON_SYNC "  Refresh")) {
            vm.Dispatch(MaterialRefreshIntent{});
        }
    }
}
