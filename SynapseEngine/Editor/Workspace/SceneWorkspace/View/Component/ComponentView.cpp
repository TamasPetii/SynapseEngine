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

#include "ComponentView.h"
#include "Editor/Manager/EditorIcons.h"
#include "Editor/Style/EditorTheme.h"
#include "Editor/Widgets/CardWidget.h"
#include "Editor/Widgets/Vector3Widget.h"
#include "Editor/Widgets/Controls.h"
#include <imgui.h>

namespace Syn {

    void ComponentView::Draw(ComponentViewModel& vm) {
        const ComponentState& state = vm.GetState();

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8, 8));
        const ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;

        if (ImGui::Begin(SYN_ICON_INFO_CIRCLE " Inspector", nullptr, windowFlags)) {

            Syn::UI::CardExpandCommand expandCmd = Syn::UI::CardExpandCommand::None;
            RenderTopBar(vm, state.hasSelection, expandCmd);

            if (!state.hasSelection) {
                ImGui::SetCursorPos(ImVec2(ImGui::GetCursorPosX() + 4.0f, ImGui::GetCursorPosY() + 6.0f));
                ImGui::TextDisabled("No entity selected.");
            } else {
                ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(4.0f, 4.0f));
                if (ImGui::BeginChild("##InspectorCardsScroll", ImVec2(0.0f, 0.0f), ImGuiChildFlags_AlwaysUseWindowPadding)) {
                    Syn::UI::ScopedCardExpandCommand expandScope(expandCmd);

                    // Core
                    _tagView.SetActiveEntity(state.activeEntityId);
                    _tagView.Draw(vm.GetTagViewModel());
                    _transformView.Draw(vm.GetTransformViewModel());
                    _cameraView.Draw(vm.GetCameraViewModel());

                    // Rendering
                    _modelComponentView.Draw(vm.GetModelComponentViewModel());
                    _animationView.Draw(vm.GetAnimationViewModel());
                    _pipelineOverrideView.Draw(vm.GetPipelineOverrideViewModel());
                    _materialOverrideView.Draw(vm.GetMaterialOverrideViewModel());

                    // Lights
                    _directionLightView.Draw(vm.GetDirectionLightViewModel());
                    _pointLightView.Draw(vm.GetPointLightViewModel());
                    _spotLightView.Draw(vm.GetSpotLightViewModel());

                    // Physics
                    _boxColliderView.Draw(vm.GetBoxColliderViewModel());
                    _sphereColliderView.Draw(vm.GetSphereColliderViewModel());
                    _capsuleColliderView.Draw(vm.GetCapsuleColliderViewModel());
                    _convexColliderView.Draw(vm.GetConvexColliderViewModel());
                    _meshColliderView.Draw(vm.GetMeshColliderViewModel());
                    _rigidBodyView.Draw(vm.GetRigidBodyViewModel());

                    // Audio
                    _audioListenerView.Draw(vm.GetAudioListenerViewModel());
                    _audioSourceView.Draw(vm.GetAudioSourceViewModel());
                }
                ImGui::EndChild();
                ImGui::PopStyleVar();
            }
        }

        ImGui::End();
        ImGui::PopStyleVar();
    }

    void ComponentView::RenderTopBar(ComponentViewModel& /*vm*/, bool hasSelection, UI::CardExpandCommand& outExpandCmd) {
        const auto& p = Syn::UI::GetTheme().palette;
        const float barHeight = ImGui::GetFrameHeight();

        ImGui::BeginChild("InspectorTopBar", ImVec2(0.0f, barHeight), false, ImGuiWindowFlags_NoScrollbar);
        ImGui::BeginDisabled(!hasSelection);

        if (Syn::UI::BeveledButton(SYN_ICON_PLUS " Add")) {
            ImGui::OpenPopup("AddComponentPopup");
        }

        ImGui::SameLine();
        if (Syn::UI::IconButton("##ExpandAllComponents", SYN_ICON_EXPAND_ALL, "Expand All")) {
            outExpandCmd = Syn::UI::CardExpandCommand::ExpandAll;
        }

        ImGui::SameLine(0.0f, 3.0f);
        if (Syn::UI::IconButton("##CollapseAllComponents", SYN_ICON_COLLAPSE_ALL, "Collapse All")) {
            outExpandCmd = Syn::UI::CardExpandCommand::CollapseAll;
        }

        ImGui::SameLine();
        Syn::UI::SearchInput("##SearchInspector", "Search...", _searchBuffer, IM_ARRAYSIZE(_searchBuffer));

        ImGui::EndDisabled();

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 8.0f);
        ImGui::PushStyleColor(ImGuiCol_PopupBg, p.bgPopup);
        ImGui::PushStyleColor(ImGuiCol_Border, p.borderControl);
        if (ImGui::BeginPopup("AddComponentPopup")) {
            ImGui::TextDisabled("Available Components");
            ImGui::Separator();

            if (ImGui::MenuItem(SYN_ICON_LIGHTBULB " Point Light")) {
                // TODO: Dispatch add component intent
            }
            if (ImGui::MenuItem(SYN_ICON_CUBE " Mesh Renderer")) {
                // TODO: Dispatch add component intent
            }

            ImGui::EndPopup();
        }
        ImGui::PopStyleColor(2);
        ImGui::PopStyleVar(2);

        ImGui::EndChild();
        ImGui::Spacing();
    }
}