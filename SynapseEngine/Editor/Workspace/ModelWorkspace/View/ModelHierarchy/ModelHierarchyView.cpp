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
#include "Editor/Widgets/Style/EditorTheme.h"
#include "Editor/Widgets/UiWidgets.h"
#include <array>
#include <format>
#include <string>

namespace Syn
{
    void ModelHierarchyView::Draw(ModelHierarchyViewModel& vm) {
        const ModelHierarchyState& state = vm.GetState();
        DrawModelsWindow(vm, state);
        DrawInternalHierarchyWindow(vm, state);
    }

    void ModelHierarchyView::DrawModelsWindow(ModelHierarchyViewModel& vm, const ModelHierarchyState& state) {
        static const std::array<UI::SelectOption<ModelSortMode>, 7> sortOptions{{
            { ModelSortMode::NameAsc,       keys.model.hierarchy.sort.name_asc       },
            { ModelSortMode::NameDesc,      keys.model.hierarchy.sort.name_desc      },
            { ModelSortMode::TrianglesDesc, keys.model.hierarchy.sort.triangles_desc },
            { ModelSortMode::MeshesDesc,    keys.model.hierarchy.sort.meshes_desc    },
            { ModelSortMode::MemoryDesc,    keys.model.hierarchy.sort.memory_desc    },
            { ModelSortMode::IdAsc,         keys.model.hierarchy.sort.id_asc         },
            { ModelSortMode::IdDesc,        keys.model.hierarchy.sort.id_desc        },
        }};

        const std::array<UI::TableColumnDef, 4> listColumns{{
            {
                .id          = 0,
                .label       = keys.model.hierarchy.col_name,
                .width       = 0.52f,
                .stretch     = true,
                .defaultSort = true,
            },
            {
                .id      = 1,
                .label   = keys.model.hierarchy.col_meshes,
                .width   = 0.16f,
                .stretch = true,
            },
            {
                .id      = 2,
                .label   = keys.model.hierarchy.col_triangles,
                .width   = 0.18f,
                .stretch = true,
            },
            {
                .id      = 3,
                .label   = keys.model.hierarchy.col_id,
                .width   = 0.14f,
                .stretch = true,
            },
        }};

        const auto& entries = state.filteredModels;
        const auto& p = UI::GetTheme().palette;

        UI::ResourceBrowser<ModelSortMode>({
            .id                    = keys.model.hierarchy.models_window.id,
            .windowTitle           = keys.model.hierarchy.models_window,
            .cardTitle             = keys.model.hierarchy.models_card,
            .icon                  = UI::Icon::Cube,
            .settingsTitle         = keys.model.hierarchy.settings_title,
            .searchPlaceholder     = keys.model.hierarchy.search_models,
            .refreshTip            = keys.model.hierarchy.refresh_tip,
            .switchGridTip         = keys.model.hierarchy.switch_grid_tip,
            .switchListTip         = keys.model.hierarchy.switch_list_tip,
            .settingsTip           = keys.model.hierarchy.settings_tip,
            .emptyText             = keys.model.hierarchy.empty_loaded,
            .emptyFilteredText     = keys.model.hierarchy.empty_filtered,
            .searchQuery           = state.searchQuery,
            .isListView            = (state.viewMode == ModelViewMode::List),
            .thumbnailSize         = state.thumbnailSize,
            .sortMode              = state.sortMode,
            .sortOptions           = sortOptions,
            .itemCount             = static_cast<int>(entries.size()),
            .listColumns           = listColumns,
            .onRefresh             = [&] { vm.Dispatch(ModelHierarchyRefreshIntent{}); },
            .onSearch              = [&](std::string q) { vm.Dispatch(ModelHierarchySetSearchIntent{ std::move(q) }); },
            .onViewModeChange      = [&](bool isList) { vm.Dispatch(ModelHierarchySetViewModeIntent{ isList ? ModelViewMode::List : ModelViewMode::Grid }); },
            .onThumbnailSizeChange = [&](float sz) { vm.Dispatch(ModelHierarchySetThumbnailSizeIntent{ sz }); },
            .onSortChange          = [&](ModelSortMode mode) { vm.Dispatch(ModelHierarchySetSortModeIntent{ mode }); },
            .onListSort            = [&](int colId, bool asc, bool) {
                switch (colId) {
                    case 0: vm.Dispatch(ModelHierarchySetSortModeIntent{ asc ? ModelSortMode::NameAsc : ModelSortMode::NameDesc }); break;
                    case 1: vm.Dispatch(ModelHierarchySetSortModeIntent{ ModelSortMode::MeshesDesc }); break;
                    case 2: vm.Dispatch(ModelHierarchySetSortModeIntent{ ModelSortMode::TrianglesDesc }); break;
                    case 3: vm.Dispatch(ModelHierarchySetSortModeIntent{ asc ? ModelSortMode::IdAsc : ModelSortMode::IdDesc }); break;
                    default: break;
                }
            },
            .onEmptyClick          = [&] { vm.Dispatch(ModelHierarchySelectIntent{ INVALID_MODEL_ID, INVALID_NODE_INDEX }); },
            .onEmptyContextMenu    = [&] {
                UI::MenuItem({
                    .label   = keys.common.refresh,
                    .icon    = UI::Icon::Sync,
                    .onClick = [&] { vm.Dispatch(ModelHierarchyRefreshIntent{}); },
                });
            },
            .drawGridItem          = [&](int index) {
                const ModelNode& entry = entries[static_cast<size_t>(index)];
                const std::string idStr = std::to_string(entry.id);
                const bool hasPreview = (entry.hasPreview && state.atlasHandle);

                UI::ItemCard({
                    .id               = idStr,
                    .title            = UI::Raw(entry.name),
                    .thumbnailSize    = state.thumbnailSize,
                    .texture          = hasPreview ? state.atlasHandle : InvalidTextureHandle,
                    .uv0              = hasPreview ? ImVec2(entry.uv0.x, entry.uv0.y) : ImVec2(0.0f, 0.0f),
                    .uv1              = hasPreview ? ImVec2(entry.uv1.x, entry.uv1.y) : ImVec2(1.0f, 1.0f),
                    .glyph            = hasPreview ? UI::Icon::None : UI::Icon::Cube,
                    .glyphColor       = p.textMuted,
                    .selected         = (state.selectedModelId == entry.id),
                    .onClick          = [&] { vm.Dispatch(ModelHierarchySelectIntent{ entry.id, INVALID_NODE_INDEX }); },
                    .onDragDropSource = [&] {
                        UI::DragDropSource("MODEL_ID", &entry.id, sizeof(uint32_t), [&] {
                            UI::Text({
                                .text = UI::Raw(entry.name),
                                .tone = UI::TextTone::Primary,
                            });
                        });
                    },
                    .onContextMenu    = [&] { DrawModelContextMenu(vm, entry); },
                    .onHover          = [&] { DrawModelTooltip(entry); },
                });
            },
            .drawListRow           = [&](UI::DataTableScope& t, int index) {
                const ModelNode& entry = entries[static_cast<size_t>(index)];
                const std::string idStr = std::to_string(entry.id);
                const bool isSelected = (state.selectedModelId == entry.id);
                const bool hasPreview = (entry.hasPreview && state.atlasHandle);

                const std::array<UI::TableCell, 4> cells{{
                    {
                        .text              = entry.name,
                        .thumbnail         = hasPreview ? state.atlasHandle : InvalidTextureHandle,
                        .thumbUv0          = ImVec2(entry.uv0.x, entry.uv0.y),
                        .thumbUv1          = ImVec2(entry.uv1.x, entry.uv1.y),
                        .showThumbnailSlot = true,
                        .tone              = isSelected ? UI::TextTone::Primary : UI::TextTone::Secondary,
                    },
                    {
                        .text = std::to_string(entry.meshCount),
                        .mono = true,
                        .tone = UI::TextTone::Secondary,
                    },
                    {
                        .text = UI::FormatCompactCount(entry.triangleCount),
                        .mono = true,
                        .tone = UI::TextTone::Secondary,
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
                    .onClick          = [&] { vm.Dispatch(ModelHierarchySelectIntent{ entry.id, INVALID_NODE_INDEX }); },
                    .onRightClick     = [&] { vm.Dispatch(ModelHierarchySelectIntent{ entry.id, INVALID_NODE_INDEX }); },
                    .onHover          = [&] { DrawModelTooltip(entry); },
                    .onContextMenu    = [&] { DrawModelContextMenu(vm, entry); },
                    .onDragDropSource = [&] {
                        UI::DragDropSource("MODEL_ID", &entry.id, sizeof(uint32_t), [&] {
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

    void ModelHierarchyView::DrawModelTooltip(const ModelNode& node) const {
        UI::InfoTooltip({
            .title = UI::Raw(node.name),
        }, [&](UI::TooltipScope& tt) {
            tt.Section([&](UI::TooltipTable& tbl) {
                tbl.Row({
                    .label     = keys.model.hierarchy.tooltip.id,
                    .value     = UI::Raw(std::format("#{}", node.id)),
                    .highlight = true,
                });

                tbl.Row({
                    .label = keys.model.hierarchy.tooltip.meshes,
                    .value = UI::Raw(std::to_string(node.meshCount)),
                });

                tbl.Row({
                    .label = keys.model.hierarchy.tooltip.nodes,
                    .value = UI::Raw(std::to_string(node.nodeCount)),
                });

                tbl.Row({
                    .label = keys.model.hierarchy.tooltip.vertices,
                    .value = UI::Raw(UI::FormatCompactCount(node.vertexCount)),
                });

                tbl.Row({
                    .label = keys.model.hierarchy.tooltip.triangles,
                    .value = UI::Raw(UI::FormatCompactCount(node.triangleCount)),
                });

                tbl.Row({
                    .label = keys.model.hierarchy.tooltip.vram,
                    .value = UI::Raw(node.gpuMemoryBytes == 0 ? std::string("-") : UI::FormatBytes(node.gpuMemoryBytes)),
                });

                if (!node.path.empty() && node.path != node.name) {
                    tbl.Row({
                        .label = keys.model.hierarchy.tooltip.path,
                        .value = UI::Raw(node.path),
                    });
                }
            });
        });
    }

    void ModelHierarchyView::DrawModelContextMenu(ModelHierarchyViewModel& vm, const ModelNode& node) const {
        UI::MenuItem({
            .label   = keys.common.select,
            .icon    = UI::Icon::Cube,
            .onClick = [&] { vm.Dispatch(ModelHierarchySelectIntent{ node.id, INVALID_NODE_INDEX }); },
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
            .onClick = [&] { vm.Dispatch(ModelHierarchyRefreshIntent{}); },
        });
    }

    void ModelHierarchyView::DrawInternalHierarchyWindow(ModelHierarchyViewModel& vm, const ModelHierarchyState& state) {
        UI::Window({
            .title   = keys.model.hierarchy.internal_window,
            .icon    = UI::Icon::List,
            .padding = ImVec2(8.0f, 8.0f),
            .flags   = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse,
        }, [&] {
            const UI::ExpandCommand cmd = UI::TreeToolbar({
                .id          = keys.model.hierarchy.internal_window.id,
                .searchValue = state.nodeSearchQuery,
                .placeholder = keys.model.hierarchy.search_nodes,
                .disabled    = (state.selectedModelId == INVALID_MODEL_ID),
                .onSearch    = [&](std::string q) { vm.Dispatch(ModelHierarchySetNodeSearchIntent{ std::move(q) }); },
            });

            if (cmd == UI::ExpandCommand::ExpandAll) vm.Dispatch(ModelHierarchyExpandAllNodesIntent{});
            else if (cmd == UI::ExpandCommand::CollapseAll) vm.Dispatch(ModelHierarchyCollapseAllNodesIntent{});

            UI::Card({
                .title = keys.model.hierarchy.nodes_card,
                .icon  = UI::Icon::ProjectDiagram,
            }, [&] {
                const float listH = UI::RemainingHeight(12.0f, 100.0f);

                UI::InsetPanel({
                    .id      = keys.model.hierarchy.nodes_card.id,
                    .size    = ImVec2(0.0f, listH),
                    .padding = ImVec2(6.0f, 6.0f),
                    .flags   = ImGuiWindowFlags_None,
                }, [&] {
                    if (state.selectedModelId == INVALID_MODEL_ID) {
                        UI::EmptyState({
                            .icon  = UI::Icon::ProjectDiagram,
                            .title = keys.model.hierarchy.empty_no_model,
                        });
                    } else if (state.flatNodes.empty()) {
                        UI::EmptyState({
                            .icon  = UI::Icon::Search,
                            .title = keys.model.hierarchy.empty_no_nodes,
                        });
                    } else {
                        UI::ClippedList(static_cast<int>(state.flatNodes.size()), 28.0f, 2.0f, [&](int row) {
                            DrawNodeRow(vm, state, state.flatNodes, row);
                        });
                    }

                    if (state.selectedModelId != INVALID_MODEL_ID) {
                        UI::OnEmptySpaceClick([&] {
                            vm.Dispatch(ModelHierarchySelectIntent{ state.selectedModelId, INVALID_NODE_INDEX });
                        });
                    }
                });
            });
        });
    }

    void ModelHierarchyView::DrawNodeRow(ModelHierarchyViewModel& vm, const ModelHierarchyState& state,
        const std::vector<ModelHierarchyNode>& nodes, int rowIndex)
    {
        const ModelHierarchyNode& node = nodes[static_cast<size_t>(rowIndex)];

        bool isLastSibling = true;
        uint32_t ancestorContinueMask = 0;
        UI::ComputeHierarchyGuides<ModelHierarchyNode>(nodes, rowIndex, isLastSibling, ancestorContinueMask);

        const uint64_t rowId = (static_cast<uint64_t>(node.modelId) << 32) | static_cast<uint32_t>(node.descriptorIndex + 2);

        const char* nodeIcon = node.isRootModel ? UI::Icon::Cube : (node.isMeshNode ? UI::Icon::DrawPolygon : UI::Icon::ProjectDiagram);
        const UI::TreeRowActionResult res = UI::TreeRow({
            .id                   = rowId,
            .label                = UI::Raw(node.name),
            .icon                 = nodeIcon,
            .depth                = node.depth,
            .isLastSibling        = isLastSibling,
            .ancestorContinueMask = ancestorContinueMask,
            .hasChildren          = node.hasChildren,
            .expanded             = node.isExpanded,
            .selected             = (state.selectedModelId == node.modelId && state.selectedDescriptorIndex == node.descriptorIndex),
            .showVisibilityToggle = false,
            .showLockToggle       = false,
            .onHover              = [&] { DrawNodeTooltip(node); },
            .onContextMenu        = [&] { DrawNodeContextMenu(vm, state, node); },
        });

        if (res.toggleExpand) vm.Dispatch(ModelHierarchyToggleExpandIntent{ node.modelId, node.descriptorIndex, !node.isExpanded });
        if (res.clicked) vm.Dispatch(ModelHierarchySelectIntent{ node.modelId, node.descriptorIndex });
    }

    void ModelHierarchyView::DrawNodeTooltip(const ModelHierarchyNode& node) const {
        const TextKey kindKey = node.isRootModel
            ? keys.model.hierarchy.tooltip.kind_root
            : (node.isMeshNode ? keys.model.hierarchy.tooltip.kind_mesh : keys.model.hierarchy.tooltip.kind_group);

        const char* nodeIcon = node.isRootModel ? UI::Icon::Cube : (node.isMeshNode ? UI::Icon::DrawPolygon : UI::Icon::ProjectDiagram);
        UI::InfoTooltip({
            .title = UI::Raw(std::format("{}  {}", nodeIcon, node.name)),
        }, [&](UI::TooltipScope& tt) {
            tt.Section([&](UI::TooltipTable& tbl) {
                tbl.Row({
                    .label     = keys.model.hierarchy.tooltip.type,
                    .value     = kindKey,
                    .highlight = true,
                });

                if (!node.isRootModel) {
                    tbl.Row({
                        .label = keys.model.hierarchy.tooltip.node_index,
                        .value = UI::Raw(std::format("#{}", node.nodeIndex)),
                    });
                }

                if (node.isMeshNode) {
                    tbl.Row({
                        .label = keys.model.hierarchy.tooltip.mesh_index,
                        .value = UI::Raw(std::format("#{}", node.meshIndex)),
                    });

                    tbl.Row({
                        .label = keys.model.hierarchy.tooltip.vertices,
                        .value = UI::Raw(UI::FormatCompactCount(node.vertexCount)),
                    });

                    tbl.Row({
                        .label = keys.model.hierarchy.tooltip.triangles,
                        .value = UI::Raw(UI::FormatCompactCount(node.triangleCount)),
                    });
                } else if (node.isRootModel) {
                    tbl.Row({
                        .label = keys.model.hierarchy.tooltip.total_vertices,
                        .value = UI::Raw(UI::FormatCompactCount(node.vertexCount)),
                    });

                    tbl.Row({
                        .label = keys.model.hierarchy.tooltip.total_triangles,
                        .value = UI::Raw(UI::FormatCompactCount(node.triangleCount)),
                    });
                }
            });
        });
    }

    void ModelHierarchyView::DrawNodeContextMenu(ModelHierarchyViewModel& vm, const ModelHierarchyState& state,
        const ModelHierarchyNode& node) const
    {
        UI::MenuItem({
            .label   = keys.common.select,
            .icon    = UI::Icon::Cube,
            .onClick = [&] { vm.Dispatch(ModelHierarchySelectIntent{ node.modelId, node.descriptorIndex }); },
        });

        UI::MenuItem({
            .label   = keys.common.copy_name,
            .icon    = UI::Icon::Copy,
            .onClick = [&] { UI::CopyToClipboard(node.name); },
        });

        if (state.hasModifiedTransforms) {
            UI::Divider();
            UI::MenuItem({
                .label   = node.isRootModel ? keys.model.hierarchy.reset_all_transforms : keys.model.hierarchy.reset_node_transform,
                .icon    = UI::Icon::Sync,
                .onClick = [&] { vm.Dispatch(ModelHierarchyResetNodeTransformIntent{ node.modelId, node.descriptorIndex }); },
            });
        }

        UI::Divider();

        UI::MenuItem({
            .label   = keys.common.expand_all,
            .icon    = UI::Icon::ExpandAll,
            .onClick = [&] { vm.Dispatch(ModelHierarchyExpandAllNodesIntent{}); },
        });

        UI::MenuItem({
            .label   = keys.common.collapse_all,
            .icon    = UI::Icon::CollapseAll,
            .onClick = [&] { vm.Dispatch(ModelHierarchyCollapseAllNodesIntent{}); },
        });
    }
}
