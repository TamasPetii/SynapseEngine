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
#include "Editor/Widgets/Style/EditorTheme.h"
#include "Editor/Widgets/UiWidgets.h"
#include <array>
#include <format>
#include <string>

namespace Syn
{
    void TextureHierarchyView::Draw(TextureHierarchyViewModel& vm) {
        const TextureHierarchyState& state = vm.GetState();

        static const std::array<UI::SelectOption<TextureSortMode>, 6> sortOptions{{
            { TextureSortMode::NameAsc,        keys.texture.hierarchy.sort.name_asc        },
            { TextureSortMode::NameDesc,       keys.texture.hierarchy.sort.name_desc       },
            { TextureSortMode::ResolutionDesc, keys.texture.hierarchy.sort.resolution_desc },
            { TextureSortMode::MemoryDesc,     keys.texture.hierarchy.sort.memory_desc     },
            { TextureSortMode::IdAsc,          keys.texture.hierarchy.sort.id_asc          },
            { TextureSortMode::IdDesc,         keys.texture.hierarchy.sort.id_desc         },
        }};

        const std::array<UI::TableColumnDef, 4> listColumns{{
            {
                .id          = 0,
                .label       = keys.texture.hierarchy.col_name,
                .width       = 0.50f,
                .stretch     = true,
                .defaultSort = true,
            },
            {
                .id      = 1,
                .label   = keys.texture.hierarchy.col_resolution,
                .width   = 0.20f,
                .stretch = true,
            },
            {
                .id      = 2,
                .label   = keys.texture.hierarchy.col_vram,
                .width   = 0.16f,
                .stretch = true,
            },
            {
                .id      = 3,
                .label   = keys.texture.hierarchy.col_id,
                .width   = 0.14f,
                .stretch = true,
            },
        }};

        const auto& entries = state.filteredNodes;
        const auto& p = UI::GetTheme().palette;

        UI::ResourceBrowser<TextureSortMode>({
            .id                    = keys.texture.hierarchy.window.id,
            .windowTitle           = keys.texture.hierarchy.window,
            .cardTitle             = keys.texture.hierarchy.card,
            .icon                  = UI::Icon::Image,
            .settingsTitle         = keys.texture.hierarchy.settings_title,
            .searchPlaceholder     = keys.texture.hierarchy.search_textures,
            .refreshTip            = keys.texture.hierarchy.refresh_tip,
            .switchGridTip         = keys.texture.hierarchy.switch_grid_tip,
            .switchListTip         = keys.texture.hierarchy.switch_list_tip,
            .settingsTip           = keys.texture.hierarchy.settings_tip,
            .emptyText             = keys.texture.hierarchy.empty_loaded,
            .emptyFilteredText     = keys.texture.hierarchy.empty_filtered,
            .searchQuery           = state.searchQuery,
            .isListView            = (state.viewMode == TextureViewMode::List),
            .thumbnailSize         = state.thumbnailSize,
            .sortMode              = state.sortMode,
            .sortOptions           = sortOptions,
            .itemCount             = static_cast<int>(entries.size()),
            .listColumns           = listColumns,
            .onRefresh             = [&] { vm.Dispatch(TextureRefreshIntent{}); },
            .onSearch              = [&](std::string q) { vm.Dispatch(TextureSetSearchQueryIntent{ std::move(q) }); },
            .onViewModeChange      = [&](bool isList) { vm.Dispatch(TextureSetViewModeIntent{ isList ? TextureViewMode::List : TextureViewMode::Grid }); },
            .onThumbnailSizeChange = [&](float sz) { vm.Dispatch(TextureSetThumbnailSizeIntent{ sz }); },
            .onSortChange          = [&](TextureSortMode mode) { vm.Dispatch(TextureSetSortModeIntent{ mode }); },
            .onListSort            = [&](int colId, bool asc, bool) {
                switch (colId) {
                    case 0: vm.Dispatch(TextureSetSortModeIntent{ asc ? TextureSortMode::NameAsc : TextureSortMode::NameDesc }); break;
                    case 1: vm.Dispatch(TextureSetSortModeIntent{ TextureSortMode::ResolutionDesc }); break;
                    case 2: vm.Dispatch(TextureSetSortModeIntent{ TextureSortMode::MemoryDesc }); break;
                    case 3: vm.Dispatch(TextureSetSortModeIntent{ asc ? TextureSortMode::IdAsc : TextureSortMode::IdDesc }); break;
                    default: break;
                }
            },
            .onEmptyClick          = [&] { vm.Dispatch(TextureSelectIntent{ INVALID_TEXTURE_ID }); },
            .onEmptyContextMenu    = [&] {
                UI::MenuItem({
                    .label   = keys.common.refresh,
                    .icon    = UI::Icon::Sync,
                    .onClick = [&] { vm.Dispatch(TextureRefreshIntent{}); },
                });
            },
            .drawGridItem          = [&](int index) {
                const TextureNode& entry = entries[static_cast<size_t>(index)];
                const bool hasPreview = (entry.handle != InvalidTextureHandle);

                UI::ItemCard({
                    .id               = entry.path.empty() ? std::string_view(entry.name) : std::string_view(entry.path),
                    .title            = UI::Raw(entry.name),
                    .thumbnailSize    = state.thumbnailSize,
                    .texture          = hasPreview ? entry.handle : InvalidTextureHandle,
                    .glyph            = hasPreview ? UI::Icon::None : UI::Icon::Image,
                    .glyphColor       = p.textMuted,
                    .selected         = (state.selectedTexture == entry.id),
                    .onClick          = [&] { vm.Dispatch(TextureSelectIntent{ entry.id }); },
                    .onDragDropSource = [&] {
                        UI::DragDropSource("TEXTURE_ID", &entry.id, sizeof(uint32_t), [&] {
                            UI::Text({
                                .text = UI::Raw(entry.name),
                                .tone = UI::TextTone::Primary,
                            });
                        });
                    },
                    .onContextMenu    = [&] { DrawTextureContextMenu(vm, entry); },
                    .onHover          = [&] { DrawTextureTooltip(entry); },
                });
            },
            .drawListRow           = [&](UI::DataTableScope& t, int index) {
                const TextureNode& entry = entries[static_cast<size_t>(index)];
                const std::string idStr = std::to_string(entry.id);
                const bool isSelected = (state.selectedTexture == entry.id);

                const std::array<UI::TableCell, 4> cells{{
                    {
                        .text              = entry.name,
                        .thumbnail         = entry.handle,
                        .showThumbnailSlot = true,
                        .tone              = isSelected ? UI::TextTone::Primary : UI::TextTone::Secondary,
                    },
                    {
                        .text = std::format("{}x{}", entry.width, entry.height),
                        .mono = true,
                        .tone = UI::TextTone::Secondary,
                    },
                    {
                        .text = UI::FormatBytesOrDash(entry.gpuMemoryBytes),
                        .mono = true,
                        .tone = UI::TextTone::Muted,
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
                    .onClick          = [&] { vm.Dispatch(TextureSelectIntent{ entry.id }); },
                    .onRightClick     = [&] { vm.Dispatch(TextureSelectIntent{ entry.id }); },
                    .onHover          = [&] { DrawTextureTooltip(entry); },
                    .onContextMenu    = [&] { DrawTextureContextMenu(vm, entry); },
                    .onDragDropSource = [&] {
                        UI::DragDropSource("TEXTURE_ID", &entry.id, sizeof(uint32_t), [&] {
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

    void TextureHierarchyView::DrawTextureTooltip(const TextureNode& node) const {
        UI::InfoTooltip({
            .title = UI::Raw(node.name),
        }, [&](UI::TooltipScope& tt) {
            tt.Section([&](UI::TooltipTable& tbl) {
                tbl.Row({
                    .label     = keys.texture.hierarchy.tooltip.id,
                    .value     = UI::Raw(std::format("#{}", node.id)),
                    .highlight = true,
                });

                if (node.width > 0 && node.height > 0) {
                    tbl.Row({
                        .label = keys.texture.hierarchy.tooltip.resolution,
                        .value = UI::Raw(std::format("{} x {}", node.width, node.height)),
                    });
                }

                tbl.Row({
                    .label = keys.texture.hierarchy.tooltip.mip_levels,
                    .value = UI::Raw(std::to_string(node.mipLevels)),
                });

                tbl.Row({
                    .label = keys.texture.hierarchy.tooltip.vram,
                    .value = UI::Raw(UI::FormatBytesOrDash(node.gpuMemoryBytes)),
                });

                if (!node.path.empty() && node.path != node.name) {
                    tbl.Row({
                        .label = keys.texture.hierarchy.tooltip.path,
                        .value = UI::Raw(node.path),
                    });
                }
            });
        });
    }

    void TextureHierarchyView::DrawTextureContextMenu(TextureHierarchyViewModel& vm, const TextureNode& node) const {
        UI::MenuItem({
            .label   = keys.common.select,
            .icon    = UI::Icon::Image,
            .onClick = [&] { vm.Dispatch(TextureSelectIntent{ node.id }); },
        });

        UI::MenuItem({
            .label   = keys.common.copy_name,
            .icon    = UI::Icon::Copy,
            .onClick = [&] { UI::CopyToClipboard(node.name); },
        });

        if (!node.path.empty()) {
            UI::MenuItem({
                .label   = keys.common.copy_path,
                .icon    = UI::Icon::Copy,
                .onClick = [&] { UI::CopyToClipboard(node.path); },
            });
        }

        UI::Divider();

        UI::MenuItem({
            .label   = keys.common.refresh,
            .icon    = UI::Icon::Sync,
            .onClick = [&] { vm.Dispatch(TextureRefreshIntent{}); },
        });
    }
}
