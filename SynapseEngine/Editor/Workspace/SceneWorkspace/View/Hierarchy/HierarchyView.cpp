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

#include "HierarchyView.h"
#include "Editor/Widgets/New/UiWidgets.h"

namespace Syn
{
    void HierarchyView::Draw(HierarchyViewModel& vm) {

        UI::Window({
            .title   = keys.hierarchy.window,
            .icon    = UI::Icon::List,
            .padding = ImVec2(8.0f, 8.0f),
            .flags   = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse,
        }, [&] {
            DrawTopBar(vm);

            UI::Card({
                .title = keys.hierarchy.entities_card,
                .icon  = UI::Icon::Cube,
            }, [&] {
                const auto& state = vm.GetState();
                const float listHeight = UI::RemainingHeight(12.0f, 100.0f);

                UI::InsetPanel({
                    .id      = keys.hierarchy.entities_card.id,
                    .size    = ImVec2(0.0f, listHeight),
                    .padding = ImVec2(6.0f, 6.0f),
                    .flags   = ImGuiWindowFlags_None,
                }, [&] {
                    if (state.flatNodes.empty()) {
                        UI::Text({
                            .text = keys.hierarchy.empty,
                            .tone = UI::TextTone::Muted,
                        });
                    } else {
                        UI::ClippedList(static_cast<int>(state.flatNodes.size()), 28.0f, 2.0f, [&](int row) {
                            DrawEntityRow(vm, state.flatNodes, row);
                        });
                    }

                    UI::DragDropTarget("ENTITY_DRAG", [&](const void* data, size_t size) {
                        if (size != sizeof(EntityID)) return;
                        const EntityID dropped = *static_cast<const EntityID*>(data);
                        if (dropped != NULL_ENTITY) vm.Dispatch(HierarchyReparentEntityIntent{ dropped, NULL_ENTITY });
                    });

                    UI::ContextMenu({
                        .id       = keys.hierarchy.window.id,
                        .onWindow = true,
                    }, [&] {
                        DrawContextMenu(vm, NULL_ENTITY);
                    });

                    UI::OnEmptySpaceClick([&] {
                        vm.Dispatch(HierarchySelectEntityIntent{ NULL_ENTITY });
                    });
                });
            });
        });
    }

    void HierarchyView::DrawTopBar(HierarchyViewModel& vm) {
        const auto& state = vm.GetState();

        const UI::ExpandCommand cmd = UI::TreeToolbar({
            .id          = keys.hierarchy.window.id,
            .searchValue = state.searchQuery,
            .prefix      = [&] {
                UI::Button({
                    .label   = keys.hierarchy.add_entity,
                    .icon    = UI::Icon::Plus,
                    .onClick = [&] { UI::OpenPopup(keys.hierarchy.add_entity.id); },
                });

                UI::Popup({
                    .id      = keys.hierarchy.add_entity.id,
                    .padding = ImVec2(8.0f, 8.0f),
                }, [&] {
                    DrawContextMenu(vm, NULL_ENTITY);
                });
            },
            .onSearch    = [&](std::string query) {
                vm.Dispatch(HierarchySetSearchQueryIntent{ std::move(query) });
            },
        });

        if (cmd == UI::ExpandCommand::ExpandAll) vm.Dispatch(HierarchyExpandAllIntent{});
        else if (cmd == UI::ExpandCommand::CollapseAll) vm.Dispatch(HierarchyCollapseAllIntent{});
    }

    void HierarchyView::DrawEntityRow(HierarchyViewModel& vm, const std::vector<HierarchyNode>& nodes, int rowIndex) {
        const HierarchyNode& node = nodes[static_cast<size_t>(rowIndex)];
        const bool isLocked = _lockedEntities.contains(node.id);

        bool isLastSibling = true;
        uint32_t ancestorContinueMask = 0;
        UI::ComputeHierarchyGuides<HierarchyNode>(nodes, rowIndex, isLastSibling, ancestorContinueMask);

        const UI::TreeRowActionResult res = UI::TreeRow({
            .id                   = static_cast<uint64_t>(node.id),
            .label                = UI::Raw(node.name),
            .icon                 = node.icon.c_str(),
            .depth                = node.depth,
            .isLastSibling        = isLastSibling,
            .ancestorContinueMask = ancestorContinueMask,
            .hasChildren          = node.hasChildren,
            .expanded             = node.isExpanded,
            .selected             = (vm.GetState().selectedEntity == node.id),
            .visible              = node.isVisible,
            .locked               = isLocked,
            .showVisibilityToggle = true,
            .showLockToggle       = true,
            .onDragDropSource     = [&] {
                const EntityID entity = node.id;
                UI::DragDropSource("ENTITY_DRAG", &entity, sizeof(EntityID), [&] {
                    UI::Text({
                        .text = keys.hierarchy.move_entity,
                    });
                });
            },
            .onDragDropTarget     = [&] {
                UI::AcceptDragDropPayload("ENTITY_DRAG", [&](const void* data, size_t size) {
                    if (size != sizeof(EntityID)) return;
                    const EntityID dropped = *static_cast<const EntityID*>(data);
                    if (dropped != node.id) vm.Dispatch(HierarchyReparentEntityIntent{ dropped, node.id });
                });
            },
            .onContextMenu        = [&] {
                DrawContextMenu(vm, node.id);
            },
        });

        if (res.toggleExpand) vm.Dispatch(HierarchyToggleExpandIntent{ node.id, !node.isExpanded });
        if (res.clicked && !isLocked) vm.Dispatch(HierarchySelectEntityIntent{ node.id });
        if (res.toggleVisibility) vm.Dispatch(HierarchyToggleVisibilityIntent{ node.id, !node.isVisible });

        if (res.toggleLock) {
            if (isLocked) {
                _lockedEntities.erase(node.id);
            } else {
                _lockedEntities.insert(node.id);
                if (vm.GetState().selectedEntity == node.id) vm.Dispatch(HierarchySelectEntityIntent{ NULL_ENTITY });
            }
        }
    }

    void HierarchyView::DrawContextMenu(HierarchyViewModel& vm, EntityID contextEntity) {

        auto createItem = [&](TextKey label, EntityTemplate tmpl, const char* icon = UI::Icon::None) {
            UI::MenuItem({
                .label   = label,
                .icon    = icon,
                .onClick = [&] { vm.Dispatch(HierarchyCreateEntityIntent{ tmpl, contextEntity }); },
            });
        };

        createItem(keys.hierarchy.menu.empty_entity, EntityTemplate::Empty, UI::Icon::Cube);
        createItem(keys.hierarchy.menu.camera, EntityTemplate::Camera, UI::Icon::Video);

        UI::Divider();

        UI::SubMenu({
            .label = keys.hierarchy.menu.lights,
            .icon  = UI::Icon::Lightbulb,
        }, [&] {
            createItem(keys.hierarchy.menu.directional_light, EntityTemplate::DirectionalLight);
            createItem(keys.hierarchy.menu.point_light, EntityTemplate::PointLight);
            createItem(keys.hierarchy.menu.spot_light, EntityTemplate::SpotLight);
        });

        UI::SubMenu({
            .label = keys.hierarchy.menu.shape,
            .icon  = UI::Icon::Cube,
        }, [&] {
            createItem(keys.hierarchy.menu.cube, EntityTemplate::ShapeCube);
            createItem(keys.hierarchy.menu.sphere, EntityTemplate::ShapeSphere);
            createItem(keys.hierarchy.menu.quad, EntityTemplate::ShapeQuad);
            createItem(keys.hierarchy.menu.cylinder, EntityTemplate::ShapeCylinder);
            createItem(keys.hierarchy.menu.cone, EntityTemplate::ShapeCone);
            createItem(keys.hierarchy.menu.capsule, EntityTemplate::ShapeCapsule);
            createItem(keys.hierarchy.menu.hemisphere, EntityTemplate::ShapeHemisphere);
            createItem(keys.hierarchy.menu.pyramid, EntityTemplate::ShapePyramid);
            createItem(keys.hierarchy.menu.grid, EntityTemplate::ShapeGrid);
            createItem(keys.hierarchy.menu.torus, EntityTemplate::ShapeTorus);
        });

        UI::SubMenu({
            .label = keys.hierarchy.menu.collider,
            .icon  = UI::Icon::Cube,
        }, [&] {
            createItem(keys.hierarchy.menu.box_collider, EntityTemplate::BoxCollider);
            createItem(keys.hierarchy.menu.sphere_collider, EntityTemplate::SphereCollider);
            createItem(keys.hierarchy.menu.capsule_collider, EntityTemplate::CapsuleCollider);
            createItem(keys.hierarchy.menu.convex_collider, EntityTemplate::ConvexCollider);
            createItem(keys.hierarchy.menu.mesh_collider, EntityTemplate::MeshCollider);
        });

        UI::Divider();

        createItem(keys.hierarchy.menu.model, EntityTemplate::Model, UI::Icon::Cube);
        createItem(keys.hierarchy.menu.animation, EntityTemplate::Animation, UI::Icon::Running);

        if (contextEntity != NULL_ENTITY) {
            UI::Divider();

            UI::MenuItem({
                .label   = keys.hierarchy.menu.copy,
                .icon    = UI::Icon::Copy,
                .onClick = [&] { vm.Dispatch(HierarchyCopyEntityIntent{ contextEntity }); },
            });

            UI::MenuItem({
                .label   = keys.hierarchy.menu.full_copy,
                .icon    = UI::Icon::Copy,
                .onClick = [&] { vm.Dispatch(HierarchyFullCopyEntityIntent{ contextEntity }); },
            });

            UI::Divider();

            UI::MenuItem({
                .label   = keys.hierarchy.menu.delete_entity,
                .icon    = UI::Icon::Trash,
                .danger  = true,
                .onClick = [&] { vm.Dispatch(HierarchyDestroyEntityIntent{ contextEntity }); },
            });

            UI::MenuItem({
                .label   = keys.hierarchy.menu.delete_keep_children,
                .icon    = UI::Icon::Trash,
                .danger  = true,
                .onClick = [&] { vm.Dispatch(HierarchyDestroyKeepChildrenIntent{ contextEntity }); },
            });
        }
    }
}
