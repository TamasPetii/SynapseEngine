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
#include "Editor/Widgets/Style/EditorTheme.h"
#include "Editor/Widgets/UiWidgets.h"
#include <array>
#include <format>
#include <string>

namespace Syn
{
    void MaterialHierarchyView::Draw(MaterialHierarchyViewModel& vm) {
        const MaterialHierarchyState& state = vm.GetState();

        static const std::array<UI::SelectOption<MaterialSortMode>, 4> sortOptions{{
            { MaterialSortMode::NameAsc,  keys.material.hierarchy.sort.name_asc  },
            { MaterialSortMode::NameDesc, keys.material.hierarchy.sort.name_desc },
            { MaterialSortMode::IdAsc,    keys.material.hierarchy.sort.id_asc    },
            { MaterialSortMode::IdDesc,   keys.material.hierarchy.sort.id_desc   },
        }};

        const std::array<UI::TableColumnDef, 2> listColumns{{
            {
                .id          = 0,
                .label       = keys.material.hierarchy.col_name,
                .width       = 0.78f,
                .stretch     = true,
                .defaultSort = true,
            },
            {
                .id      = 1,
                .label   = keys.material.hierarchy.col_id,
                .width   = 0.22f,
                .stretch = true,
            },
        }};

        const auto& entries = state.filteredNodes;
        const auto& p = UI::GetTheme().palette;

        auto openCreateDialog = [&] {
            _newMaterialName = "NewMaterial";
            _openCreateModal = true;
        };

        UI::ResourceBrowser<MaterialSortMode>({
            .id                    = keys.material.hierarchy.window.id,
            .windowTitle           = keys.material.hierarchy.window,
            .cardTitle             = keys.material.hierarchy.card,
            .icon                  = UI::Icon::Brush,
            .settingsTitle         = keys.material.hierarchy.settings_title,
            .searchPlaceholder     = keys.material.hierarchy.search_materials,
            .refreshTip            = keys.material.hierarchy.refresh_tip,
            .switchGridTip         = keys.material.hierarchy.switch_grid_tip,
            .switchListTip         = keys.material.hierarchy.switch_list_tip,
            .settingsTip           = keys.material.hierarchy.settings_tip,
            .emptyText             = keys.material.hierarchy.empty_loaded,
            .emptyFilteredText     = keys.material.hierarchy.empty_filtered,
            .searchQuery           = state.searchQuery,
            .isListView            = (state.viewMode == MaterialViewMode::List),
            .thumbnailSize         = state.thumbnailSize,
            .sortMode              = state.sortMode,
            .sortOptions           = sortOptions,
            .itemCount             = static_cast<int>(entries.size()),
            .listColumns           = listColumns,
            .leftToolbarPrefix     = [&] {
                UI::Button({
                    .label   = keys.material.hierarchy.add,
                    .icon    = UI::Icon::Plus,
                    .tooltip = keys.material.hierarchy.add_tip,
                    .height  = UI::FrameHeight(),
                    .onClick = openCreateDialog,
                });
            },
            .extraWindowContent    = [&] { DrawCreateMaterialModal(vm); },
            .onRefresh             = [&] { vm.Dispatch(MaterialRefreshIntent{}); },
            .onSearch              = [&](std::string q) { vm.Dispatch(MaterialSetSearchQueryIntent{ std::move(q) }); },
            .onViewModeChange      = [&](bool isList) { vm.Dispatch(MaterialSetViewModeIntent{ isList ? MaterialViewMode::List : MaterialViewMode::Grid }); },
            .onThumbnailSizeChange = [&](float sz) { vm.Dispatch(MaterialSetThumbnailSizeIntent{ sz }); },
            .onSortChange          = [&](MaterialSortMode mode) { vm.Dispatch(MaterialSetSortModeIntent{ mode }); },
            .onListSort            = [&](int colId, bool asc, bool) {
                if (colId == 0) vm.Dispatch(MaterialSetSortModeIntent{ asc ? MaterialSortMode::NameAsc : MaterialSortMode::NameDesc });
                else vm.Dispatch(MaterialSetSortModeIntent{ asc ? MaterialSortMode::IdAsc : MaterialSortMode::IdDesc });
            },
            .onEmptyClick          = [&] { vm.Dispatch(MaterialSelectIntent{ INVALID_MATERIAL_ID }); },
            .onEmptyContextMenu    = [&] {
                UI::MenuItem({
                    .label   = keys.material.hierarchy.create_modal.menu_item,
                    .icon    = UI::Icon::Plus,
                    .onClick = openCreateDialog,
                });

                UI::MenuItem({
                    .label   = keys.common.refresh,
                    .icon    = UI::Icon::Sync,
                    .onClick = [&] { vm.Dispatch(MaterialRefreshIntent{}); },
                });
            },
            .drawGridItem          = [&](int index) {
                const MaterialNode& entry = entries[static_cast<size_t>(index)];
                const bool hasPreview = (entry.hasPreview && state.atlasHandle);

                UI::ItemCard({
                    .id               = entry.path,
                    .title            = UI::Raw(entry.name),
                    .thumbnailSize    = state.thumbnailSize,
                    .texture          = hasPreview ? state.atlasHandle : InvalidTextureHandle,
                    .uv0              = hasPreview ? ImVec2(entry.uv0.x, entry.uv0.y) : ImVec2(0.0f, 0.0f),
                    .uv1              = hasPreview ? ImVec2(entry.uv1.x, entry.uv1.y) : ImVec2(1.0f, 1.0f),
                    .glyph            = hasPreview ? UI::Icon::None : UI::Icon::Brush,
                    .glyphColor       = p.textMuted,
                    .selected         = (state.selectedMaterial == entry.id),
                    .onClick          = [&] { vm.Dispatch(MaterialSelectIntent{ entry.id }); },
                    .onDragDropSource = [&] {
                        UI::DragDropSource("MATERIAL_ID", &entry.id, sizeof(uint32_t), [&] {
                            UI::Text({
                                .text = UI::Raw(entry.name),
                                .tone = UI::TextTone::Primary,
                            });
                        });
                    },
                    .onContextMenu    = [&] { DrawMaterialContextMenu(vm, entry); },
                    .onHover          = [&] { DrawMaterialTooltip(entry); },
                });
            },
            .drawListRow           = [&](UI::DataTableScope& t, int index) {
                const MaterialNode& entry = entries[static_cast<size_t>(index)];
                const std::string idStr = std::to_string(entry.id);
                const bool isSelected = (state.selectedMaterial == entry.id);
                const bool hasPreview = (entry.hasPreview && state.atlasHandle);

                const std::array<UI::TableCell, 2> cells{{
                    {
                        .text              = entry.name,
                        .thumbnail         = hasPreview ? state.atlasHandle : InvalidTextureHandle,
                        .thumbUv0          = ImVec2(entry.uv0.x, entry.uv0.y),
                        .thumbUv1          = ImVec2(entry.uv1.x, entry.uv1.y),
                        .showThumbnailSlot = true,
                        .tone              = isSelected ? UI::TextTone::Primary : UI::TextTone::Secondary,
                    },
                    {
                        .text = std::format("#{}", entry.id),
                        .mono = true,
                        .tone = UI::TextTone::Muted,
                    },
                }};

                t.Row({
                    .id               = idStr,
                    .selected         = isSelected,
                    .height           = 26.0f,
                    .cells            = cells,
                    .onClick          = [&] { vm.Dispatch(MaterialSelectIntent{ entry.id }); },
                    .onRightClick     = [&] { vm.Dispatch(MaterialSelectIntent{ entry.id }); },
                    .onHover          = [&] { DrawMaterialTooltip(entry); },
                    .onContextMenu    = [&] { DrawMaterialContextMenu(vm, entry); },
                    .onDragDropSource = [&] {
                        UI::DragDropSource("MATERIAL_ID", &entry.id, sizeof(uint32_t), [&] {
                            UI::Text({
                                .text = UI::Raw(entry.name),
                                .tone = UI::TextTone::Primary,
                            });
                        });
                    },
                });
            },
        });
    }

    void MaterialHierarchyView::DrawCreateMaterialModal(MaterialHierarchyViewModel& vm) {
        if (_openCreateModal) {
            UI::OpenPopup(keys.material.hierarchy.create_modal.title.id);
            _openCreateModal = false;
        }

        UI::Modal({
            .title         = keys.material.hierarchy.create_modal.title,
            .id            = keys.material.hierarchy.create_modal.title.id,
            .width         = 300.0f,
            .padding       = ImVec2(10.0f, 9.0f),
            .closeOnEscape = true,
            .flags         = ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar,
        }, [&] {
            UI::Text({
                .text     = UI::Raw(std::format("{}  {}", UI::Icon::Brush, LanguageManager::Instance().Get(keys.material.hierarchy.create_modal.title))),
                .tone     = UI::TextTone::Primary,
                .semiBold = true,
            });
            UI::Divider();

            auto submitCreate = [&] {
                if (_newMaterialName.empty()) return;
                vm.Dispatch(MaterialCreateIntent{ _newMaterialName });
                _newMaterialName.clear();
                UI::CloseCurrentPopup();
            };

            UI::InputText({
                .id          = keys.material.hierarchy.create_modal.placeholder.id,
                .bind        = &_newMaterialName,
                .placeholder = keys.material.hierarchy.create_modal.placeholder,
                .autoFocus   = true,
                .onSubmit    = [&](std::string) { submitCreate(); },
            });

            UI::Space();

            const float halfW = (280.0f - 8.0f) * 0.5f;
            UI::Button({
                .label    = keys.material.hierarchy.create_modal.create,
                .primary  = true,
                .disabled = _newMaterialName.empty(),
                .width    = halfW,
                .onClick  = submitCreate,
            });

            UI::SameLine();

            UI::Button({
                .label   = keys.common.cancel,
                .width   = halfW,
                .onClick = [&] {
                    _newMaterialName.clear();
                    UI::CloseCurrentPopup();
                },
            });
        });
    }

    void MaterialHierarchyView::DrawMaterialTooltip(const MaterialNode& node) const {
        UI::InfoTooltip({
            .title = UI::Raw(node.name),
        }, [&](UI::TooltipScope& tt) {
            tt.Section([&](UI::TooltipTable& tbl) {
                tbl.Row({
                    .label     = keys.material.hierarchy.tooltip.id,
                    .value     = UI::Raw(std::format("#{}", node.id)),
                    .highlight = true,
                });

                if (!node.path.empty() && node.path != node.name) {
                    tbl.Row({
                        .label = keys.material.hierarchy.tooltip.path,
                        .value = UI::Raw(node.path),
                    });
                }
            });
        });
    }

    void MaterialHierarchyView::DrawMaterialContextMenu(MaterialHierarchyViewModel& vm, const MaterialNode& node) const {
        UI::MenuItem({
            .label   = keys.common.select,
            .icon    = UI::Icon::Brush,
            .onClick = [&] { vm.Dispatch(MaterialSelectIntent{ node.id }); },
        });

        UI::MenuItem({
            .label   = keys.material.hierarchy.menu.duplicate,
            .icon    = UI::Icon::Copy,
            .onClick = [&] { vm.Dispatch(MaterialDuplicateIntent{ node.id }); },
        });

        UI::MenuItem({
            .label   = keys.common.copy_name,
            .icon    = UI::Icon::Copy,
            .onClick = [&] { UI::CopyToClipboard(node.name); },
        });

        UI::Divider();

        UI::MenuItem({
            .label   = keys.common.refresh,
            .icon    = UI::Icon::Sync,
            .onClick = [&] { vm.Dispatch(MaterialRefreshIntent{}); },
        });
    }
}
