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
#include "Editor/Widgets/Style/EditorTheme.h"
#include "Editor/Widgets/UiWidgets.h"
#include <array>
#include <format>
#include <optional>
#include <string>

namespace Syn
{
    namespace
    {
        std::string FormatAnimSeconds(float seconds) {
            if (seconds <= 0.0f) return "0.00s";
            return std::format("{:.2f}s", seconds);
        }
    }

    void AnimationHierarchyView::Draw(AnimationHierarchyViewModel& vm) {
        const AnimationHierarchyState& state = vm.GetState();
        DrawAnimationsWindow(vm, state);
        DrawSkeletonHierarchyWindow(vm, state);
    }

    void AnimationHierarchyView::DrawAnimationsWindow(AnimationHierarchyViewModel& vm, const AnimationHierarchyState& state) {
        static const std::array<UI::SelectOption<AnimationSortMode>, 8> sortOptions{{
            { AnimationSortMode::NameAsc,      keys.animation.hierarchy.sort.name_asc      },
            { AnimationSortMode::NameDesc,     keys.animation.hierarchy.sort.name_desc     },
            { AnimationSortMode::DurationDesc, keys.animation.hierarchy.sort.duration_desc },
            { AnimationSortMode::FramesDesc,   keys.animation.hierarchy.sort.frames_desc   },
            { AnimationSortMode::BonesDesc,    keys.animation.hierarchy.sort.bones_desc    },
            { AnimationSortMode::MemoryDesc,   keys.animation.hierarchy.sort.memory_desc   },
            { AnimationSortMode::IdAsc,        keys.animation.hierarchy.sort.id_asc        },
            { AnimationSortMode::IdDesc,       keys.animation.hierarchy.sort.id_desc       },
        }};

        const std::array<UI::TableColumnDef, 4> listColumns{{
            {
                .id          = 0,
                .label       = keys.animation.hierarchy.col_name,
                .width       = 0.50f,
                .stretch     = true,
                .defaultSort = true,
            },
            {
                .id      = 1,
                .label   = keys.animation.hierarchy.col_duration,
                .width   = 0.20f,
                .stretch = true,
            },
            {
                .id      = 2,
                .label   = keys.animation.hierarchy.col_bones,
                .width   = 0.16f,
                .stretch = true,
            },
            {
                .id      = 3,
                .label   = keys.animation.hierarchy.col_id,
                .width   = 0.14f,
                .stretch = true,
            },
        }};

        const auto& entries = state.filteredAnimations;
        const auto& p = UI::GetTheme().palette;

        UI::ResourceBrowser<AnimationSortMode>({
            .id                    = keys.animation.hierarchy.animations_window.id,
            .windowTitle           = keys.animation.hierarchy.animations_window,
            .cardTitle             = keys.animation.hierarchy.animations_card,
            .icon                  = UI::Icon::Film,
            .settingsTitle         = keys.animation.hierarchy.settings_title,
            .searchPlaceholder     = keys.animation.hierarchy.search_animations,
            .refreshTip            = keys.animation.hierarchy.refresh_tip,
            .switchGridTip         = keys.animation.hierarchy.switch_grid_tip,
            .switchListTip         = keys.animation.hierarchy.switch_list_tip,
            .settingsTip           = keys.animation.hierarchy.settings_tip,
            .emptyText             = keys.animation.hierarchy.empty_loaded,
            .emptyFilteredText     = keys.animation.hierarchy.empty_filtered,
            .searchQuery           = state.searchQuery,
            .isListView            = (state.viewMode == AnimationViewMode::List),
            .thumbnailSize         = state.thumbnailSize,
            .sortMode              = state.sortMode,
            .sortOptions           = sortOptions,
            .itemCount             = static_cast<int>(entries.size()),
            .listColumns           = listColumns,
            .onRefresh             = [&] { vm.Dispatch(AnimationHierarchyRefreshIntent{}); },
            .onSearch              = [&](std::string q) { vm.Dispatch(AnimationHierarchySetSearchIntent{ std::move(q) }); },
            .onViewModeChange      = [&](bool isList) { vm.Dispatch(AnimationHierarchySetViewModeIntent{ isList ? AnimationViewMode::List : AnimationViewMode::Grid }); },
            .onThumbnailSizeChange = [&](float sz) { vm.Dispatch(AnimationHierarchySetThumbnailSizeIntent{ sz }); },
            .onSortChange          = [&](AnimationSortMode mode) { vm.Dispatch(AnimationHierarchySetSortModeIntent{ mode }); },
            .onListSort            = [&](int colId, bool asc, bool) {
                switch (colId) {
                    case 0: vm.Dispatch(AnimationHierarchySetSortModeIntent{ asc ? AnimationSortMode::NameAsc : AnimationSortMode::NameDesc }); break;
                    case 1: vm.Dispatch(AnimationHierarchySetSortModeIntent{ AnimationSortMode::DurationDesc }); break;
                    case 2: vm.Dispatch(AnimationHierarchySetSortModeIntent{ AnimationSortMode::BonesDesc }); break;
                    case 3: vm.Dispatch(AnimationHierarchySetSortModeIntent{ asc ? AnimationSortMode::IdAsc : AnimationSortMode::IdDesc }); break;
                    default: break;
                }
            },
            .onEmptyClick          = [&] { vm.Dispatch(AnimationHierarchySelectIntent{ INVALID_ANIMATION_ID, -1 }); },
            .onEmptyContextMenu    = [&] {
                UI::MenuItem({
                    .label   = keys.common.refresh,
                    .icon    = UI::Icon::Sync,
                    .onClick = [&] { vm.Dispatch(AnimationHierarchyRefreshIntent{}); },
                });
            },
            .drawGridItem          = [&](int index) {
                const AnimationItem& entry = entries[static_cast<size_t>(index)];
                const std::string idStr = std::to_string(entry.id);
                const bool hasPreview = (entry.hasPreview && state.atlasHandle);

                UI::ItemCard({
                    .id               = idStr,
                    .title            = UI::Raw(entry.name),
                    .thumbnailSize    = state.thumbnailSize,
                    .texture          = hasPreview ? state.atlasHandle : InvalidTextureHandle,
                    .uv0              = hasPreview ? ImVec2(entry.uv0.x, entry.uv0.y) : ImVec2(0.0f, 0.0f),
                    .uv1              = hasPreview ? ImVec2(entry.uv1.x, entry.uv1.y) : ImVec2(1.0f, 1.0f),
                    .glyph            = hasPreview ? UI::Icon::None : UI::Icon::Film,
                    .glyphColor       = p.textMuted,
                    .selected         = (state.selectedAnimationId == entry.id),
                    .onClick          = [&] { vm.Dispatch(AnimationHierarchySelectIntent{ entry.id, -1 }); },
                    .onDragDropSource = [&] {
                        UI::DragDropSource("ANIMATION_ID", &entry.id, sizeof(uint32_t), [&] {
                            UI::Text({
                                .text = UI::Raw(entry.name),
                                .tone = UI::TextTone::Primary,
                            });
                        });
                    },
                    .onContextMenu    = [&] { DrawAnimationContextMenu(vm, entry); },
                    .onHover          = [&] { DrawAnimationTooltip(entry); },
                });
            },
            .drawListRow           = [&](UI::DataTableScope& t, int index) {
                const AnimationItem& entry = entries[static_cast<size_t>(index)];
                const std::string idStr = std::to_string(entry.id);
                const bool isSelected = (state.selectedAnimationId == entry.id);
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
                        .text = FormatAnimSeconds(entry.durationInSeconds),
                        .mono = true,
                        .tone = UI::TextTone::Secondary,
                    },
                    {
                        .text = std::to_string(entry.trackCount),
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
                    .onClick          = [&] { vm.Dispatch(AnimationHierarchySelectIntent{ entry.id, -1 }); },
                    .onRightClick     = [&] { vm.Dispatch(AnimationHierarchySelectIntent{ entry.id, -1 }); },
                    .onHover          = [&] { DrawAnimationTooltip(entry); },
                    .onContextMenu    = [&] { DrawAnimationContextMenu(vm, entry); },
                    .onDragDropSource = [&] {
                        UI::DragDropSource("ANIMATION_ID", &entry.id, sizeof(uint32_t), [&] {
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

    void AnimationHierarchyView::DrawAnimationTooltip(const AnimationItem& item) const {
        UI::InfoTooltip({
            .title = UI::Raw(item.name),
        }, [&](UI::TooltipScope& tt) {
            tt.Section([&](UI::TooltipTable& tbl) {
                tbl.Row({
                    .label     = keys.animation.hierarchy.tooltip.id,
                    .value     = UI::Raw(std::format("#{}", item.id)),
                    .highlight = true,
                });

                tbl.Row({
                    .label = keys.animation.hierarchy.tooltip.duration,
                    .value = UI::Raw(FormatAnimSeconds(item.durationInSeconds)),
                });

                tbl.Row({
                    .label = keys.animation.hierarchy.tooltip.frames,
                    .value = UI::Raw(std::to_string(item.frameCount)),
                });

                if (item.sampleRate > 0.0f) {
                    tbl.Row({
                        .label = keys.animation.hierarchy.tooltip.sample_rate,
                        .value = UI::Raw(std::format("{:.0f} fps", item.sampleRate)),
                    });
                }

                tbl.Row({
                    .label = keys.animation.hierarchy.tooltip.animated_bones,
                    .value = UI::Raw(std::to_string(item.trackCount)),
                });

                tbl.Row({
                    .label = keys.animation.hierarchy.tooltip.skeleton_nodes,
                    .value = UI::Raw(std::to_string(item.nodeCount)),
                });

                tbl.Row({
                    .label = keys.animation.hierarchy.tooltip.vram,
                    .value = UI::Raw(item.gpuMemoryBytes == 0 ? std::string("-") : UI::FormatBytes(item.gpuMemoryBytes)),
                });

                if (!item.path.empty() && item.path != item.name) {
                    tbl.Row({
                        .label = keys.animation.hierarchy.tooltip.path,
                        .value = UI::Raw(item.path),
                    });
                }
            });
        });
    }

    void AnimationHierarchyView::DrawAnimationContextMenu(AnimationHierarchyViewModel& vm, const AnimationItem& item) const {
        UI::MenuItem({
            .label   = keys.common.select,
            .icon    = UI::Icon::Film,
            .onClick = [&] { vm.Dispatch(AnimationHierarchySelectIntent{ item.id, -1 }); },
        });

        UI::MenuItem({
            .label   = keys.common.copy_name,
            .icon    = UI::Icon::Copy,
            .onClick = [&] { UI::CopyToClipboard(item.name); },
        });

        if (!item.path.empty()) {
            UI::MenuItem({
                .label   = keys.common.copy_path,
                .icon    = UI::Icon::Copy,
                .onClick = [&] { UI::CopyToClipboard(item.path); },
            });
        }

        UI::Divider();

        UI::MenuItem({
            .label   = keys.common.refresh,
            .icon    = UI::Icon::Sync,
            .onClick = [&] { vm.Dispatch(AnimationHierarchyRefreshIntent{}); },
        });
    }

    void AnimationHierarchyView::DrawSkeletonHierarchyWindow(AnimationHierarchyViewModel& vm, const AnimationHierarchyState& state) {
        UI::Window({
            .title   = keys.animation.hierarchy.nodes_window,
            .icon    = UI::Icon::List,
            .padding = ImVec2(8.0f, 8.0f),
            .flags   = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse,
        }, [&] {
            const UI::ExpandCommand cmd = UI::TreeToolbar({
                .id          = keys.animation.hierarchy.nodes_window.id,
                .searchValue = state.nodeSearchQuery,
                .placeholder = keys.animation.hierarchy.search_nodes,
                .disabled    = (state.selectedAnimationId == INVALID_ANIMATION_ID),
                .onSearch    = [&](std::string q) { vm.Dispatch(AnimationHierarchySetNodeSearchIntent{ std::move(q) }); },
            });

            if (cmd == UI::ExpandCommand::ExpandAll) vm.Dispatch(AnimationHierarchyExpandAllNodesIntent{});
            else if (cmd == UI::ExpandCommand::CollapseAll) vm.Dispatch(AnimationHierarchyCollapseAllNodesIntent{});

            UI::Card({
                .title = keys.animation.hierarchy.nodes_card,
                .icon  = UI::Icon::Bone,
            }, [&] {
                const float listH = UI::RemainingHeight(12.0f, 100.0f);

                UI::InsetPanel({
                    .id      = keys.animation.hierarchy.nodes_card.id,
                    .size    = ImVec2(0.0f, listH),
                    .padding = ImVec2(6.0f, 6.0f),
                    .flags   = ImGuiWindowFlags_None,
                }, [&] {
                    if (state.selectedAnimationId == INVALID_ANIMATION_ID) {
                        UI::EmptyState({
                            .icon  = UI::Icon::Bone,
                            .title = keys.animation.hierarchy.empty_no_anim,
                        });
                    } else if (state.flatNodes.empty()) {
                        UI::EmptyState({
                            .icon  = UI::Icon::Search,
                            .title = keys.animation.hierarchy.empty_no_nodes,
                        });
                    } else {
                        UI::ClippedList(static_cast<int>(state.flatNodes.size()), 28.0f, 2.0f, [&](int row) {
                            DrawNodeRow(vm, state, state.flatNodes, row);
                        });
                    }

                    if (state.selectedAnimationId != INVALID_ANIMATION_ID) {
                        UI::OnEmptySpaceClick([&] {
                            vm.Dispatch(AnimationHierarchySelectIntent{ state.selectedAnimationId, -1 });
                        });
                    }
                });
            });
        });
    }

    void AnimationHierarchyView::DrawNodeRow(AnimationHierarchyViewModel& vm, const AnimationHierarchyState& state,
        const std::vector<AnimationHierarchyNode>& nodes, int rowIndex)
    {
        const auto& p = UI::GetTheme().palette;
        const AnimationHierarchyNode& node = nodes[static_cast<size_t>(rowIndex)];

        bool isLastSibling = true;
        uint32_t ancestorContinueMask = 0;
        UI::ComputeHierarchyGuides<AnimationHierarchyNode>(nodes, rowIndex, isLastSibling, ancestorContinueMask);

        const uint64_t rowId = (static_cast<uint64_t>(node.animationId) << 32) | static_cast<uint32_t>(node.descriptorIndex + 2);

        const char* nodeIcon = node.isRootAnimation ? UI::Icon::Film : (node.isAnimatedNode ? UI::Icon::Bone : UI::Icon::ProjectDiagram);
        const UI::TreeRowActionResult res = UI::TreeRow({
            .id                   = rowId,
            .label                = UI::Raw(node.name),
            .icon                 = nodeIcon,
            .iconColor            = node.isAnimatedNode ? std::optional<ImVec4>(p.accentText) : std::nullopt,
            .depth                = node.depth,
            .isLastSibling        = isLastSibling,
            .ancestorContinueMask = ancestorContinueMask,
            .hasChildren          = node.hasChildren,
            .expanded             = node.isExpanded,
            .selected             = (state.selectedAnimationId == node.animationId && state.selectedDescriptorIndex == node.descriptorIndex),
            .showVisibilityToggle = false,
            .showLockToggle       = false,
            .onHover              = [&] { DrawNodeTooltip(state, node); },
            .onContextMenu        = [&] { DrawNodeContextMenu(vm, node); },
        });

        if (res.toggleExpand) vm.Dispatch(AnimationHierarchyToggleExpandIntent{ node.animationId, node.descriptorIndex, !node.isExpanded });
        if (res.clicked) vm.Dispatch(AnimationHierarchySelectIntent{ node.animationId, node.descriptorIndex });
    }

    void AnimationHierarchyView::DrawNodeTooltip(const AnimationHierarchyState& state, const AnimationHierarchyNode& node) const {
        const TextKey kindKey = node.isRootAnimation
            ? keys.animation.hierarchy.tooltip.kind_root
            : (node.isAnimatedNode ? keys.animation.hierarchy.tooltip.kind_animated_bone : keys.animation.hierarchy.tooltip.kind_static_node);

        const char* nodeIcon = node.isRootAnimation ? UI::Icon::Film : (node.isAnimatedNode ? UI::Icon::Bone : UI::Icon::ProjectDiagram);
        UI::InfoTooltip({
            .title = UI::Raw(std::format("{}  {}", nodeIcon, node.name)),
        }, [&](UI::TooltipScope& tt) {
            tt.Section([&](UI::TooltipTable& tbl) {
                tbl.Row({
                    .label     = keys.animation.hierarchy.tooltip.type,
                    .value     = kindKey,
                    .highlight = true,
                });

                if (node.isRootAnimation) {
                    tbl.Row({
                        .label = keys.animation.hierarchy.tooltip.duration,
                        .value = UI::Raw(FormatAnimSeconds(state.selectedDurationSeconds)),
                    });

                    tbl.Row({
                        .label = keys.animation.hierarchy.tooltip.frames,
                        .value = UI::Raw(std::to_string(state.selectedFrameCount)),
                    });

                    if (state.selectedSampleRate > 0.0f) {
                        tbl.Row({
                            .label = keys.animation.hierarchy.tooltip.sample_rate,
                            .value = UI::Raw(std::format("{:.0f} fps", state.selectedSampleRate)),
                        });
                    }

                    tbl.Row({
                        .label = keys.animation.hierarchy.tooltip.animated_bones,
                        .value = UI::Raw(std::format("{} / {}", state.totalAnimatedBones, state.totalSkeletonNodes)),
                    });
                } else {
                    tbl.Row({
                        .label = keys.animation.hierarchy.tooltip.node_index,
                        .value = UI::Raw(std::format("#{}", node.nodeIndex)),
                    });

                    if (node.isAnimatedNode) {
                        tbl.Row({
                            .label = keys.animation.hierarchy.tooltip.track_index,
                            .value = UI::Raw(std::format("#{}", node.trackIndex)),
                        });

                        tbl.Row({
                            .label = keys.animation.hierarchy.tooltip.position_keys,
                            .value = UI::Raw(std::to_string(node.positionKeyCount)),
                        });

                        tbl.Row({
                            .label = keys.animation.hierarchy.tooltip.rotation_keys,
                            .value = UI::Raw(std::to_string(node.rotationKeyCount)),
                        });

                        tbl.Row({
                            .label = keys.animation.hierarchy.tooltip.scale_keys,
                            .value = UI::Raw(std::to_string(node.scaleKeyCount)),
                        });
                    }
                }
            });
        });
    }

    void AnimationHierarchyView::DrawNodeContextMenu(AnimationHierarchyViewModel& vm, const AnimationHierarchyNode& node) const {
        UI::MenuItem({
            .label   = keys.common.select,
            .icon    = UI::Icon::Bone,
            .onClick = [&] { vm.Dispatch(AnimationHierarchySelectIntent{ node.animationId, node.descriptorIndex }); },
        });

        UI::MenuItem({
            .label   = keys.common.copy_name,
            .icon    = UI::Icon::Copy,
            .onClick = [&] { UI::CopyToClipboard(node.name); },
        });

        UI::Divider();

        UI::MenuItem({
            .label   = keys.common.expand_all,
            .icon    = UI::Icon::ExpandAll,
            .onClick = [&] { vm.Dispatch(AnimationHierarchyExpandAllNodesIntent{}); },
        });

        UI::MenuItem({
            .label   = keys.common.collapse_all,
            .icon    = UI::Icon::CollapseAll,
            .onClick = [&] { vm.Dispatch(AnimationHierarchyCollapseAllNodesIntent{}); },
        });
    }
}
