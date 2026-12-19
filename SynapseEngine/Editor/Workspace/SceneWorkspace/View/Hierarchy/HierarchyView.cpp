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
#include "Editor/Manager/EditorIcons.h"
#include "Editor/Style/EditorTheme.h"
#include "Editor/Widgets/CardWidget.h"
#include "Editor/Widgets/SurfaceWidgets.h"
#include "Editor/Widgets/Controls.h"
#include "Editor/Widgets/TreeRowWidget.h"
#include <imgui.h>

namespace Syn {
    void HierarchyView::Draw(HierarchyViewModel& vm) {
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8, 8));
        ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;

        if (ImGui::Begin(SYN_ICON_LIST " Scene Hierarchy", nullptr, windowFlags)) {

            auto getCardState = [this](const char* name) -> bool& {
                std::string key(name);
                if (_cardStates.find(key) == _cardStates.end()) _cardStates[key] = true;
                return _cardStates[key];
                };

            float mainContentBottomY = ImGui::GetWindowPos().y + ImGui::GetWindowContentRegionMax().y;
            constexpr const char* CardEntitiesTitle = "Entities";
            if (Syn::UI::BeginCard(CardEntitiesTitle, SYN_ICON_CUBE, getCardState(CardEntitiesTitle))) {

                RenderTopBar(vm);

                const auto& state = vm.GetState();

                float currentY = ImGui::GetCursorScreenPos().y;
                float listHeight = mainContentBottomY - currentY - 12.0f;
                if (listHeight < 100.0f) listHeight = 100.0f;

                if (Syn::UI::BeginInsetPanel("HierarchyListContainer", ImVec2(0, listHeight), ImVec2(6.0f, 6.0f), 0)) {
                    if (state.flatNodes.empty()) {
                        ImGui::SetCursorPos(ImVec2(10.0f, 10.0f));
                        ImGui::TextDisabled("No entities in scene.");
                    } else {
                        constexpr float kRowHeight = 28.0f;
                        constexpr float kRowSpacing = 2.0f;
                        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, kRowSpacing));

                        ImGuiListClipper clipper;
                        clipper.Begin(static_cast<int>(state.flatNodes.size()), kRowHeight + kRowSpacing);

                        while (clipper.Step()) {
                            for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row) {
                                RenderEntityRow(vm, state.flatNodes, row);
                            }
                        }

                        ImGui::PopStyleVar();
                    }

                    if (ImGui::BeginDragDropTarget()) {
                        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ENTITY_DRAG")) {
                            EntityID droppedEntity = *(EntityID*)payload->Data;
                            if (droppedEntity != NULL_ENTITY) {
                                vm.Dispatch(HierarchyReparentEntityIntent{ droppedEntity, NULL_ENTITY });
                            }
                        }
                        ImGui::EndDragDropTarget();
                    }

                    if (ImGui::BeginPopupContextWindow("HierarchyContext", ImGuiPopupFlags_MouseButtonRight | ImGuiPopupFlags_NoOpenOverItems)) {
                        RenderContextMenu(vm, NULL_ENTITY);
                        ImGui::EndPopup();
                    }

                    if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && ImGui::IsWindowHovered() && !ImGui::IsAnyItemHovered()) {
                        vm.Dispatch(HierarchySelectEntityIntent{ NULL_ENTITY });
                    }
                }
                Syn::UI::EndInsetPanel();

            }
            Syn::UI::EndCard();
        }

        ImGui::End();
        ImGui::PopStyleVar();
    }

    void HierarchyView::RenderTopBar(HierarchyViewModel& vm) {
        const float barHeight = ImGui::GetFrameHeight();
        ImGui::BeginChild("TopBar", ImVec2(0, barHeight), false, ImGuiWindowFlags_NoScrollbar);

        if (Syn::UI::BeveledButton(SYN_ICON_PLUS " Add")) {
            ImGui::OpenPopup("AddEntityPopup");
        }

        ImGui::SameLine();
        if (Syn::UI::IconButton("##ExpandAll", SYN_ICON_EXPAND_ALL, "Expand All")) {
            vm.Dispatch(HierarchyExpandAllIntent{});
        }

        ImGui::SameLine(0.0f, 3.0f);
        if (Syn::UI::IconButton("##CollapseAll", SYN_ICON_COLLAPSE_ALL, "Collapse All")) {
            vm.Dispatch(HierarchyCollapseAllIntent{});
        }

        ImGui::SameLine();

        const auto& state = vm.GetState();
        char searchBuffer[256];
        strncpy(searchBuffer, state.searchQuery.c_str(), sizeof(searchBuffer));
        searchBuffer[sizeof(searchBuffer) - 1] = '\0';

        if (Syn::UI::SearchInput("##SearchEntities", "Search...", searchBuffer, IM_ARRAYSIZE(searchBuffer))) {
            vm.Dispatch(HierarchySetSearchQueryIntent{ std::string(searchBuffer) });
        }

        if (ImGui::BeginPopup("AddEntityPopup")) {
            RenderContextMenu(vm, NULL_ENTITY);
            ImGui::EndPopup();
        }

        ImGui::EndChild();
        ImGui::Spacing();
    }

    void HierarchyView::RenderEntityRow(HierarchyViewModel& vm, const std::vector<HierarchyNode>& nodes, int rowIndex) {
        const HierarchyNode& node = nodes[rowIndex];
        const bool isLocked = _lockedEntities.contains(node.id);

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
            // Check deeper ancestor continuation if we broke early on a sibling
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

        Syn::UI::TreeRowDesc desc;
        desc.id = static_cast<uint64_t>(node.id);
        desc.label = node.name.c_str();
        desc.icon = node.icon.c_str();
        desc.depth = node.depth;
        desc.isLastSibling = isLastSibling;
        desc.ancestorContinueMask = ancestorContinueMask;
        desc.hasChildren = node.hasChildren;
        desc.isExpanded = node.isExpanded;
        desc.isSelected = (vm.GetState().selectedEntity == node.id);
        desc.isVisible = node.isVisible;
        desc.isLocked = isLocked;
        desc.showVisibilityToggle = true;
        desc.showLockToggle = true;

        desc.onDragDropSource = [entity = node.id]() {
            ImGui::SetDragDropPayload("ENTITY_DRAG", &entity, sizeof(EntityID));
            ImGui::Text("Move Entity");
        };

        desc.onDragDropTarget = [&vm, entity = node.id]() {
            if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ENTITY_DRAG")) {
                EntityID droppedEntity = *(EntityID*)payload->Data;
                if (droppedEntity != entity) {
                    vm.Dispatch(HierarchyReparentEntityIntent{ droppedEntity, entity });
                }
            }
        };

        desc.onContextMenu = [this, &vm, entity = node.id]() {
            RenderContextMenu(vm, entity);
        };

        const Syn::UI::TreeRowResult res = Syn::UI::DrawTreeRow(desc);

        if (res.toggleExpand) {
            vm.Dispatch(HierarchyToggleExpandIntent{ node.id, !node.isExpanded });
        }
        if (res.clicked && !isLocked) {
            vm.Dispatch(HierarchySelectEntityIntent{ node.id });
        }
        if (res.toggleVisibility) {
            vm.Dispatch(HierarchyToggleVisibilityIntent{ node.id, !node.isVisible });
        }
        if (res.toggleLock) {
            if (isLocked) {
                _lockedEntities.erase(node.id);
            } else {
                _lockedEntities.insert(node.id);
                if (vm.GetState().selectedEntity == node.id) {
                    vm.Dispatch(HierarchySelectEntityIntent{ NULL_ENTITY });
                }
            }
        }
    }

    void HierarchyView::HandleDragAndDrop(HierarchyViewModel& vm, EntityID entity) {
        if (ImGui::BeginDragDropSource()) {
            ImGui::SetDragDropPayload("ENTITY_DRAG", &entity, sizeof(EntityID));
            ImGui::Text("Move Entity");
            ImGui::EndDragDropSource();
        }

        if (ImGui::BeginDragDropTarget()) {
            if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ENTITY_DRAG")) {
                EntityID droppedEntity = *(EntityID*)payload->Data;
                if (droppedEntity != entity) {
                    vm.Dispatch(HierarchyReparentEntityIntent{ droppedEntity, entity });
                }
            }
            ImGui::EndDragDropTarget();
        }
    }

    void HierarchyView::RenderContextMenu(HierarchyViewModel& vm, EntityID contextEntity) {
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8.0f, 8.0f));

        auto DrawStyledSeparator = []() {
            ImGui::PushStyleColor(ImGuiCol_Separator, ImVec4(0.35f, 0.35f, 0.35f, 1.0f));
            ImGui::Separator();
            ImGui::PopStyleColor();
            };

        if (ImGui::MenuItem(SYN_ICON_CUBE " Empty Entity")) {
            vm.Dispatch(HierarchyCreateEntityIntent{ EntityTemplate::Empty, contextEntity });
        }

        if (ImGui::MenuItem(SYN_ICON_VIDEO " Camera")) {
            vm.Dispatch(HierarchyCreateEntityIntent{ EntityTemplate::Camera, contextEntity });
        }

        DrawStyledSeparator();

        if (ImGui::BeginMenu(SYN_ICON_LIGHTBULB " Lights")) {
            if (ImGui::MenuItem("Directional Light")) vm.Dispatch(HierarchyCreateEntityIntent{ EntityTemplate::DirectionalLight, contextEntity });
            if (ImGui::MenuItem("Point Light"))       vm.Dispatch(HierarchyCreateEntityIntent{ EntityTemplate::PointLight, contextEntity });
            if (ImGui::MenuItem("Spot Light"))        vm.Dispatch(HierarchyCreateEntityIntent{ EntityTemplate::SpotLight, contextEntity });
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu(SYN_ICON_CUBE " Shape")) {
            if (ImGui::MenuItem("Cube"))       vm.Dispatch(HierarchyCreateEntityIntent{ EntityTemplate::ShapeCube, contextEntity });
            if (ImGui::MenuItem("Sphere"))     vm.Dispatch(HierarchyCreateEntityIntent{ EntityTemplate::ShapeSphere, contextEntity });
            if (ImGui::MenuItem("Quad"))       vm.Dispatch(HierarchyCreateEntityIntent{ EntityTemplate::ShapeQuad, contextEntity });
            if (ImGui::MenuItem("Cylinder"))   vm.Dispatch(HierarchyCreateEntityIntent{ EntityTemplate::ShapeCylinder, contextEntity });
            if (ImGui::MenuItem("Cone"))       vm.Dispatch(HierarchyCreateEntityIntent{ EntityTemplate::ShapeCone, contextEntity });
            if (ImGui::MenuItem("Capsule"))    vm.Dispatch(HierarchyCreateEntityIntent{ EntityTemplate::ShapeCapsule, contextEntity });
            if (ImGui::MenuItem("Hemisphere")) vm.Dispatch(HierarchyCreateEntityIntent{ EntityTemplate::ShapeHemisphere, contextEntity });
            if (ImGui::MenuItem("Pyramid"))    vm.Dispatch(HierarchyCreateEntityIntent{ EntityTemplate::ShapePyramid, contextEntity });
            if (ImGui::MenuItem("Grid"))       vm.Dispatch(HierarchyCreateEntityIntent{ EntityTemplate::ShapeGrid, contextEntity });
            if (ImGui::MenuItem("Torus"))      vm.Dispatch(HierarchyCreateEntityIntent{ EntityTemplate::ShapeTorus, contextEntity });
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu(SYN_ICON_CUBE " Collider")) {
            if (ImGui::MenuItem("Box Collider"))     vm.Dispatch(HierarchyCreateEntityIntent{ EntityTemplate::BoxCollider, contextEntity });
            if (ImGui::MenuItem("Sphere Collider"))  vm.Dispatch(HierarchyCreateEntityIntent{ EntityTemplate::SphereCollider, contextEntity });
            if (ImGui::MenuItem("Capsule Collider")) vm.Dispatch(HierarchyCreateEntityIntent{ EntityTemplate::CapsuleCollider, contextEntity });
            if (ImGui::MenuItem("Convex Collider"))  vm.Dispatch(HierarchyCreateEntityIntent{ EntityTemplate::ConvexCollider, contextEntity });
            if (ImGui::MenuItem("Mesh Collider"))    vm.Dispatch(HierarchyCreateEntityIntent{ EntityTemplate::MeshCollider, contextEntity });
            ImGui::EndMenu();
        }

        DrawStyledSeparator();

        if (ImGui::MenuItem(SYN_ICON_CUBE " Model")) {
            vm.Dispatch(HierarchyCreateEntityIntent{ EntityTemplate::Model, contextEntity });
        }

        if (ImGui::MenuItem(SYN_ICON_RUNNING " Animation")) {
            vm.Dispatch(HierarchyCreateEntityIntent{ EntityTemplate::Animation, contextEntity });
        }

        if (contextEntity != NULL_ENTITY) {
            DrawStyledSeparator();

            if (ImGui::MenuItem(SYN_ICON_COPY " Copy")) {
                vm.Dispatch(HierarchyCopyEntityIntent{ contextEntity });
            }
            if (ImGui::MenuItem(SYN_ICON_COPY " Full Copy")) {
                vm.Dispatch(HierarchyFullCopyEntityIntent{ contextEntity });
            }

            DrawStyledSeparator();

            if (ImGui::MenuItem(SYN_ICON_TRASH " Delete")) {
                vm.Dispatch(HierarchyDestroyEntityIntent{ contextEntity });
            }

            if (ImGui::MenuItem(SYN_ICON_TRASH " Delete (Keep Children)")) {
                vm.Dispatch(HierarchyDestroyKeepChildrenIntent{ contextEntity });
            }
        }

        ImGui::PopStyleVar();
    }
}