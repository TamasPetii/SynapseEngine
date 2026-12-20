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

#include "ModelHierarchyView.h"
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

        std::string FormatCount(uint64_t count) {
            if (count >= 1'000'000ULL) return std::format("{:.2f}M", static_cast<double>(count) / 1'000'000.0);
            if (count >= 1'000ULL)     return std::format("{:.1f}K", static_cast<double>(count) / 1'000.0);
            return std::format("{}", count);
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

        const char* GetSortModeLabel(ModelSortMode mode) {
            switch (mode) {
                case ModelSortMode::NameAsc:       return "Name (A - Z)";
                case ModelSortMode::NameDesc:      return "Name (Z - A)";
                case ModelSortMode::TrianglesDesc: return "Triangles (Most)";
                case ModelSortMode::MeshesDesc:    return "Meshes (Most)";
                case ModelSortMode::MemoryDesc:    return "VRAM (Largest)";
                case ModelSortMode::IdAsc:         return "ID (Ascending)";
                case ModelSortMode::IdDesc:        return "ID (Descending)";
                default:                           return "Name (A - Z)";
            }
        }
    }

    void ModelHierarchyView::Draw(ModelHierarchyViewModel& vm) {
        const ModelHierarchyState& state = vm.GetState();
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));
        DrawModelsWindow(vm, state);
        DrawInternalHierarchyWindow(vm, state);
        ImGui::PopStyleVar();
    }

    void ModelHierarchyView::DrawModelsWindow(ModelHierarchyViewModel& vm, const ModelHierarchyState& state) {
        const ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;
        if (ImGui::Begin(SYN_ICON_CUBE " Models", nullptr, windowFlags)) {
            auto& cardOpen = _cardStates.try_emplace("Models", true).first->second;
            const float mainContentBottomY = ImGui::GetWindowPos().y + ImGui::GetWindowContentRegionMax().y;

            RenderModelsTopBar(vm, state);
            ImGui::Spacing();

            if (Syn::UI::BeginCard("Models", SYN_ICON_CUBE, cardOpen)) {
                const float gridHeight = std::max(80.0f, mainContentBottomY - ImGui::GetCursorScreenPos().y - 12.0f);
                const ImGuiWindowFlags insetFlags = (state.viewMode == ModelViewMode::List)
                    ? (ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse)
                    : ImGuiWindowFlags_None;

                if (Syn::UI::BeginInsetPanel("ModelGridScroll", ImVec2(0.0f, gridHeight), ImVec2(8.0f, 8.0f), insetFlags)) {
                    if (state.filteredModels.empty()) {
                        const auto& p = Syn::UI::GetTheme().palette;
                        const bool hasSearch = !state.searchQuery.empty();
                        const char* msg = hasSearch ? "No matching models." : "No models loaded.";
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
                                vm.Dispatch(ModelHierarchySetSearchIntent{ "" });
                            }
                        }
                    } else if (state.viewMode == ModelViewMode::Grid) {
                        RenderModelGrid(vm, state);
                    } else {
                        RenderModelList(vm, state);
                    }

                    if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && ImGui::IsWindowHovered() && !ImGui::IsAnyItemHovered()) {
                        vm.Dispatch(ModelHierarchySelectIntent{ INVALID_MODEL_ID, INVALID_NODE_INDEX });
                    }

                    BeginStyledPopup();
                    if (ImGui::BeginPopupContextWindow("##ModelListEmptyCtx",
                        ImGuiPopupFlags_MouseButtonRight | ImGuiPopupFlags_NoOpenOverItems)) {
                        if (ImGui::MenuItem(SYN_ICON_SYNC "  Refresh")) {
                            vm.Dispatch(ModelHierarchyRefreshIntent{});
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

    void ModelHierarchyView::RenderModelsTopBar(ModelHierarchyViewModel& vm, const ModelHierarchyState& state) {
        const float barH = ImGui::GetFrameHeight();
        const ImVec2 btnSize(barH + 2.0f, barH);
        constexpr float kGap = 3.0f;

        ImGui::BeginChild("##ModelTopBar", ImVec2(0.0f, barH), false,
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

        if (Syn::UI::IconButton("##ModelRefresh", SYN_ICON_SYNC, "Refresh model list", false, btnSize)) {
            vm.Dispatch(ModelHierarchyRefreshIntent{});
        }

        ImGui::SameLine(0.0f, 6.0f);

        const float rightButtonsW = (btnSize.x * 2.0f) + kGap;
        const float searchW = std::max(60.0f, ImGui::GetContentRegionAvail().x - rightButtonsW - 6.0f);

        char searchBuffer[256];
        std::strncpy(searchBuffer, state.searchQuery.c_str(), sizeof(searchBuffer));
        searchBuffer[sizeof(searchBuffer) - 1] = '\0';

        if (Syn::UI::SearchInput("##SearchModels", "Search models...", searchBuffer, sizeof(searchBuffer), searchW)) {
            vm.Dispatch(ModelHierarchySetSearchIntent{ std::string(searchBuffer) });
        }

        ImGui::SameLine(0.0f, 6.0f);
        const bool isList = (state.viewMode == ModelViewMode::List);
        if (Syn::UI::IconButton("##ModelViewMode",
            isList ? SYN_ICON_TH : SYN_ICON_LIST,
            isList ? "Switch to Grid View" : "Switch to List View",
            false, btnSize)) {
            vm.Dispatch(ModelHierarchySetViewModeIntent{ isList ? ModelViewMode::Grid : ModelViewMode::List });
        }

        ImGui::SameLine(0.0f, kGap);
        if (Syn::UI::IconButton("##ModelSettings", SYN_ICON_COG, "Model List Settings", false, btnSize)) {
            ImGui::OpenPopup("ModelHierarchySettingsPopup");
        }
        RenderModelsSettingsPopup(vm, state);

        ImGui::EndChild();
    }

    void ModelHierarchyView::RenderModelsSettingsPopup(ModelHierarchyViewModel& vm, const ModelHierarchyState& state) {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;

        BeginStyledPopup();
        ImGui::SetNextWindowSizeConstraints(ImVec2(255.0f, 0.0f), ImVec2(320.0f, 360.0f));
        if (ImGui::BeginPopup("ModelHierarchySettingsPopup")) {
            {
                Syn::UI::ScopedFont titleFont(theme.fonts.semiBold);
                ImGui::TextColored(p.textPrimary, "Model List Settings");
            }
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            ImGui::TextColored(p.textSecondary, "Thumbnail Size");
            float thumbSize = state.thumbnailSize;
            ImGui::SetNextItemWidth(-1.0f);
            if (Syn::UI::SliderFloat("##ModelThumbSize", &thumbSize, 56.0f, 160.0f, "%.0f px")) {
                vm.Dispatch(ModelHierarchySetThumbnailSizeIntent{ thumbSize });
            }

            ImGui::Spacing();

            ImGui::TextColored(p.textSecondary, "View Mode");
            const float halfW = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
            if (Syn::UI::ToggleButton(SYN_ICON_TH " Grid", state.viewMode == ModelViewMode::Grid, ImVec2(halfW, 28.0f))) {
                vm.Dispatch(ModelHierarchySetViewModeIntent{ ModelViewMode::Grid });
            }
            ImGui::SameLine();
            if (Syn::UI::ToggleButton(SYN_ICON_LIST " List", state.viewMode == ModelViewMode::List, ImVec2(halfW, 28.0f))) {
                vm.Dispatch(ModelHierarchySetViewModeIntent{ ModelViewMode::List });
            }

            ImGui::Spacing();

            ImGui::TextColored(p.textSecondary, "Sort By");
            ImGui::SetNextItemWidth(-1.0f);
            if (ImGui::BeginCombo("##ModelSortMode", GetSortModeLabel(state.sortMode))) {
                constexpr ModelSortMode kModes[] = {
                    ModelSortMode::NameAsc,
                    ModelSortMode::NameDesc,
                    ModelSortMode::TrianglesDesc,
                    ModelSortMode::MeshesDesc,
                    ModelSortMode::MemoryDesc,
                    ModelSortMode::IdAsc,
                    ModelSortMode::IdDesc
                };
                for (ModelSortMode mode : kModes) {
                    const bool isSel = (state.sortMode == mode);
                    if (ImGui::Selectable(GetSortModeLabel(mode), isSel)) {
                        vm.Dispatch(ModelHierarchySetSortModeIntent{ mode });
                    }
                    if (isSel) ImGui::SetItemDefaultFocus();
                }
                ImGui::EndCombo();
            }

            ImGui::EndPopup();
        }
        EndStyledPopup();
    }

    void ModelHierarchyView::RenderModelGrid(ModelHierarchyViewModel& vm, const ModelHierarchyState& state) {
        const auto& entries = state.filteredModels;
        const auto& p = Syn::UI::GetTheme().palette;

        Syn::UI::ItemCardContainer("ModelGrid", static_cast<int>(entries.size()), state.thumbnailSize,
            [&](int index) {
                const ModelNode& entry = entries[index];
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
                    desc.glyph = SYN_ICON_CUBE;
                    desc.glyphColor = p.textMuted;
                }

                desc.selected = (state.selectedModelId == entry.id);

                desc.events.onClick = [&vm, &entry]() {
                    vm.Dispatch(ModelHierarchySelectIntent{ entry.id, INVALID_NODE_INDEX });
                };

                desc.events.onDragDropSource = [&entry]() {
                    ImGui::SetDragDropPayload("MODEL_ID", &entry.id, sizeof(uint32_t));
                    ImGui::TextUnformatted(entry.name.c_str());
                };

                desc.events.onContextMenu = [this, &vm, &entry]() {
                    DrawModelContextMenu(vm, entry);
                };

                desc.events.onTooltip = [this, &entry]() {
                    DrawModelTooltip(entry);
                };

                Syn::UI::ItemCard(desc, state.thumbnailSize);
            }, 10.0f);
    }

    void ModelHierarchyView::RenderModelList(ModelHierarchyViewModel& vm, const ModelHierarchyState& state) {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;
        const auto& entries = state.filteredModels;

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
        if (ImGui::BeginTable("##ModelListTable", 4, flags, outerSize)) {
            ImGui::TableSetupScrollFreeze(0, 1);
            ImGui::TableSetupColumn("Name",      ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_DefaultSort, 0.52f, 0);
            ImGui::TableSetupColumn("Meshes",    ImGuiTableColumnFlags_WidthStretch, 0.16f, 1);
            ImGui::TableSetupColumn("Triangles", ImGuiTableColumnFlags_WidthStretch, 0.18f, 2);
            ImGui::TableSetupColumn("ID",        ImGuiTableColumnFlags_WidthStretch, 0.14f, 3);

            if (ImGuiTableSortSpecs* sortSpecs = ImGui::TableGetSortSpecs()) {
                if (sortSpecs->SpecsDirty) {
                    sortSpecs->SpecsDirty = false;
                    if (sortSpecs->SpecsCount > 0) {
                        const ImGuiTableColumnSortSpecs& spec = sortSpecs->Specs[0];
                        const bool asc = (spec.SortDirection == ImGuiSortDirection_Ascending);
                        switch (spec.ColumnUserID) {
                            case 0: vm.Dispatch(ModelHierarchySetSortModeIntent{ asc ? ModelSortMode::NameAsc : ModelSortMode::NameDesc }); break;
                            case 1: vm.Dispatch(ModelHierarchySetSortModeIntent{ ModelSortMode::MeshesDesc }); break;
                            case 2: vm.Dispatch(ModelHierarchySetSortModeIntent{ ModelSortMode::TrianglesDesc }); break;
                            case 3: vm.Dispatch(ModelHierarchySetSortModeIntent{ asc ? ModelSortMode::IdAsc : ModelSortMode::IdDesc }); break;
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
                    const ModelNode& entry = entries[i];
                    const bool isSelected = (state.selectedModelId == entry.id);

                    ImGui::TableNextRow(ImGuiTableRowFlags_None, kRowH);
                    ImGui::PushID(static_cast<int>(entry.id));

                    ImGui::TableSetColumnIndex(0);
                    const float col0X = ImGui::GetCursorPosX();
                    const float rowY = ImGui::GetCursorPosY();
                    const float textOffsetY = std::max(0.0f, (kRowH - ImGui::GetTextLineHeight()) * 0.5f);

                    ImGui::PushStyleColor(ImGuiCol_Header, Syn::UI::WithAlpha(p.accent, 0.24f));
                    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, p.bgSurfaceHover);
                    ImGui::PushStyleColor(ImGuiCol_HeaderActive, Syn::UI::WithAlpha(p.accentActive, 0.30f));

                    const bool clicked = ImGui::Selectable("##ModelRowSel", isSelected,
                        ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap,
                        ImVec2(0.0f, kRowH));
                    const bool hovered = ImGui::IsItemHovered();
                    const bool rightClicked = hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Right);

                    ImGui::PopStyleColor(3);

                    if (clicked || rightClicked) {
                        vm.Dispatch(ModelHierarchySelectIntent{ entry.id, INVALID_NODE_INDEX });
                    }

                    if (ImGui::BeginDragDropSource()) {
                        ImGui::SetDragDropPayload("MODEL_ID", &entry.id, sizeof(uint32_t));
                        ImGui::TextUnformatted(entry.name.c_str());
                        ImGui::EndDragDropSource();
                    }

                    BeginStyledPopup();
                    if (ImGui::BeginPopupContextItem("##ModelRowCtx")) {
                        DrawModelContextMenu(vm, entry);
                        ImGui::EndPopup();
                    }
                    EndStyledPopup();

                    if (hovered) {
                        DrawModelTooltip(entry);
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
                        ImGui::TextColored(p.textSecondary, "%u", entry.meshCount);
                    }

                    ImGui::TableSetColumnIndex(2);
                    ImGui::SetCursorPosY(rowY + textOffsetY);
                    {
                        Syn::UI::ScopedFont mono(theme.fonts.mono);
                        ImGui::TextColored(p.textSecondary, "%s", FormatCount(entry.triangleCount).c_str());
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

    void ModelHierarchyView::DrawModelTooltip(const ModelNode& node) const {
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

            if (ImGui::BeginTable("##ModelTipMeta", 2, ImGuiTableFlags_SizingFixedFit)) {
                AddTooltipRow("ID", std::format("#{}", node.id), true);
                AddTooltipRow("Meshes", std::format("{}", node.meshCount));
                AddTooltipRow("Nodes", std::format("{}", node.nodeCount));
                AddTooltipRow("Vertices", FormatCount(node.vertexCount));
                AddTooltipRow("Triangles", FormatCount(node.triangleCount));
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

    void ModelHierarchyView::DrawModelContextMenu(ModelHierarchyViewModel& vm, const ModelNode& node) const {
        if (ImGui::MenuItem(SYN_ICON_CUBE "  Select")) {
            vm.Dispatch(ModelHierarchySelectIntent{ node.id, INVALID_NODE_INDEX });
        }
        if (ImGui::MenuItem(SYN_ICON_COPY "  Copy Name")) {
            ImGui::SetClipboardText(node.name.c_str());
        }
        if (!node.path.empty() && ImGui::MenuItem(SYN_ICON_COPY "  Copy Path")) {
            ImGui::SetClipboardText(node.path.c_str());
        }
        ImGui::Separator();
        if (ImGui::MenuItem(SYN_ICON_SYNC "  Refresh")) {
            vm.Dispatch(ModelHierarchyRefreshIntent{});
        }
    }

    void ModelHierarchyView::DrawInternalHierarchyWindow(ModelHierarchyViewModel& vm, const ModelHierarchyState& state) {
        const ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;
        if (ImGui::Begin(SYN_ICON_LIST " Internal Hierarchy", nullptr, windowFlags)) {
            auto& cardOpen = _cardStates.try_emplace("ModelNodes", true).first->second;
            const float mainContentBottomY = ImGui::GetWindowPos().y + ImGui::GetWindowContentRegionMax().y;

            RenderNodesTopBar(vm, state);

            if (Syn::UI::BeginCard("Model Nodes", SYN_ICON_PROJECT_DIAGRAM, cardOpen)) {
                const float listHeight = std::max(100.0f, mainContentBottomY - ImGui::GetCursorScreenPos().y - 12.0f);

                if (Syn::UI::BeginInsetPanel("ModelNodesTreeScroll", ImVec2(0.0f, listHeight), ImVec2(6.0f, 6.0f), 0)) {
                    const auto& p = Syn::UI::GetTheme().palette;

                    if (state.selectedModelId == INVALID_MODEL_ID) {
                        const char* msg = "Select a model to inspect its node hierarchy.";
                        const ImVec2 ts = ImGui::CalcTextSize(msg);
                        const ImVec2 avail = ImGui::GetContentRegionAvail();
                        ImGui::SetCursorPos(ImVec2(
                            std::max(12.0f, (avail.x - ts.x) * 0.5f),
                            std::max(18.0f, (avail.y - ts.y) * 0.42f)
                        ));
                        ImGui::TextColored(p.textMuted, "%s", msg);
                    } else if (state.flatNodes.empty()) {
                        const char* msg = "No matching nodes.";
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

                    if (state.selectedModelId != INVALID_MODEL_ID &&
                        ImGui::IsMouseClicked(ImGuiMouseButton_Left) &&
                        ImGui::IsWindowHovered() && !ImGui::IsAnyItemHovered()) {
                        vm.Dispatch(ModelHierarchySelectIntent{ state.selectedModelId, INVALID_NODE_INDEX });
                    }
                }
                Syn::UI::EndInsetPanel();
            }
            Syn::UI::EndCard();
        }
        ImGui::End();
    }

    void ModelHierarchyView::RenderNodesTopBar(ModelHierarchyViewModel& vm, const ModelHierarchyState& state) {
        const float barH = ImGui::GetFrameHeight();
        const ImVec2 btnSize(barH + 2.0f, barH);
        const bool disabled = (state.selectedModelId == INVALID_MODEL_ID);

        ImGui::BeginChild("##ModelNodesTopBar", ImVec2(0.0f, barH), false,
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

        ImGui::BeginDisabled(disabled);
        if (Syn::UI::IconButton("##ExpandAllModelNodes", SYN_ICON_EXPAND_ALL, "Expand All", false, btnSize)) {
            vm.Dispatch(ModelHierarchyExpandAllNodesIntent{});
        }
        ImGui::SameLine(0.0f, 3.0f);
        if (Syn::UI::IconButton("##CollapseAllModelNodes", SYN_ICON_COLLAPSE_ALL, "Collapse All", false, btnSize)) {
            vm.Dispatch(ModelHierarchyCollapseAllNodesIntent{});
        }
        ImGui::SameLine(0.0f, 6.0f);

        char searchBuffer[256];
        std::strncpy(searchBuffer, state.nodeSearchQuery.c_str(), sizeof(searchBuffer));
        searchBuffer[sizeof(searchBuffer) - 1] = '\0';

        if (Syn::UI::SearchInput("##SearchModelNodes", "Search nodes...", searchBuffer, sizeof(searchBuffer))) {
            vm.Dispatch(ModelHierarchySetNodeSearchIntent{ std::string(searchBuffer) });
        }
        ImGui::EndDisabled();

        ImGui::EndChild();
        ImGui::Spacing();
    }

    void ModelHierarchyView::RenderNodeRow(ModelHierarchyViewModel& vm, const ModelHierarchyState& state,
        const std::vector<ModelHierarchyNode>& nodes, int rowIndex)
    {
        const ModelHierarchyNode& node = nodes[rowIndex];

        bool isLastSibling = true;
        uint32_t ancestorContinueMask = 0;
        if (node.depth > 0) {
            for (int i = rowIndex + 1; i < static_cast<int>(nodes.size()); ++i) {
                const int d = nodes[i].depth;
                if (d < node.depth) {
                    if (d > 0 && d < 32) {
                        ancestorContinueMask |= (1u << (d - 1));
                    }
                    if (d == 0) break;
                } else if (d == node.depth) {
                    isLastSibling = false;
                    break;
                }
            }
            if (!isLastSibling && node.depth > 1) {
                for (int targetDepth = 1; targetDepth < node.depth && targetDepth < 32; ++targetDepth) {
                    for (int i = rowIndex + 1; i < static_cast<int>(nodes.size()); ++i) {
                        if (nodes[i].depth < targetDepth) break;
                        if (nodes[i].depth == targetDepth) {
                            ancestorContinueMask |= (1u << (targetDepth - 1));
                            break;
                        }
                    }
                }
            }
        }

        const uint64_t rowId = (static_cast<uint64_t>(node.modelId) << 32) | static_cast<uint32_t>(node.descriptorIndex + 2);

        Syn::UI::TreeRowDesc desc;
        desc.id = rowId;
        desc.label = node.name.c_str();
        desc.icon = node.icon.c_str();
        desc.depth = node.depth;
        desc.isLastSibling = isLastSibling;
        desc.ancestorContinueMask = ancestorContinueMask;
        desc.hasChildren = node.hasChildren;
        desc.isExpanded = node.isExpanded;
        desc.isSelected = (state.selectedModelId == node.modelId && state.selectedDescriptorIndex == node.descriptorIndex);
        desc.showVisibilityToggle = false;
        desc.showLockToggle = false;

        desc.onContextMenu = [this, &vm, &state, &node]() {
            DrawNodeContextMenu(vm, state, node);
        };

        const Syn::UI::TreeRowResult res = Syn::UI::DrawTreeRow(desc);

        if (res.toggleExpand) {
            vm.Dispatch(ModelHierarchyToggleExpandIntent{ node.modelId, node.descriptorIndex, !node.isExpanded });
        }
        if (res.clicked) {
            vm.Dispatch(ModelHierarchySelectIntent{ node.modelId, node.descriptorIndex });
        }
        if (res.hovered) {
            DrawNodeTooltip(node);
        }
    }

    void ModelHierarchyView::DrawNodeTooltip(const ModelHierarchyNode& node) const {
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

            if (ImGui::BeginTable("##ModelNodeTip", 2, ImGuiTableFlags_SizingFixedFit)) {
                const char* kind = node.isRootModel ? "Model Root" : (node.isMeshNode ? "Mesh Node" : "Transform Group");
                AddTooltipRow("Type", kind, true);
                if (!node.isRootModel) {
                    AddTooltipRow("Node Index", std::format("#{}", node.nodeIndex));
                }
                if (node.isMeshNode) {
                    AddTooltipRow("Mesh Index", std::format("#{}", node.meshIndex));
                    AddTooltipRow("Vertices", FormatCount(node.vertexCount));
                    AddTooltipRow("Triangles", FormatCount(node.triangleCount));
                } else if (node.isRootModel) {
                    AddTooltipRow("Total Vertices", FormatCount(node.vertexCount));
                    AddTooltipRow("Total Triangles", FormatCount(node.triangleCount));
                }
                ImGui::EndTable();
            }

            ImGui::EndTooltip();
        }
        EndStyledPopup();
    }

    void ModelHierarchyView::DrawNodeContextMenu(ModelHierarchyViewModel& vm, const ModelHierarchyState& state,
        const ModelHierarchyNode& node) const
    {
        if (ImGui::MenuItem(SYN_ICON_CUBE "  Select")) {
            vm.Dispatch(ModelHierarchySelectIntent{ node.modelId, node.descriptorIndex });
        }
        if (ImGui::MenuItem(SYN_ICON_COPY "  Copy Name")) {
            ImGui::SetClipboardText(node.name.c_str());
        }

        if (state.hasModifiedTransforms) {
            ImGui::Separator();
            const char* resetLabel = node.isRootModel
                ? SYN_ICON_SYNC "  Reset All Transforms"
                : SYN_ICON_SYNC "  Reset Node Transform";
            if (ImGui::MenuItem(resetLabel)) {
                vm.Dispatch(ModelHierarchyResetNodeTransformIntent{ node.modelId, node.descriptorIndex });
            }
        }

        ImGui::Separator();
        if (ImGui::MenuItem(SYN_ICON_EXPAND_ALL "  Expand All")) {
            vm.Dispatch(ModelHierarchyExpandAllNodesIntent{});
        }
        if (ImGui::MenuItem(SYN_ICON_COLLAPSE_ALL "  Collapse All")) {
            vm.Dispatch(ModelHierarchyCollapseAllNodesIntent{});
        }
    }
}
