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
#include "Editor/Widgets/New/UiWidgets.h"

namespace Syn
{
    void ComponentView::Draw(ComponentViewModel& vm) {
        const ComponentState& state = vm.GetState();

        UI::InspectorWindow({
            .title                   = keys.inspector.window,
            .icon                    = UI::Icon::InfoCircle,
            .disableToolbarWhenEmpty = true,
            .isEmpty                 = !state.hasSelection,
            .emptyState              = {
                .icon  = UI::Icon::InfoCircle,
                .title = keys.inspector.no_selection,
            },
            .toolbarPrefix           = [&] { DrawAddComponentButton(); },
        }, [&] {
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
        });
    }

    void ComponentView::DrawAddComponentButton() {
        UI::Button({
            .label   = keys.inspector.add_component,
            .icon    = UI::Icon::Plus,
            .onClick = [] { UI::OpenPopup(keys.inspector.available_components.id); },
        });

        UI::Popup({
            .id      = keys.inspector.available_components.id,
            .padding = ImVec2(8.0f, 8.0f),
        }, [&] {
            UI::Text({
                .text = keys.inspector.available_components,
                .tone = UI::TextTone::Muted,
            });
            UI::Divider();

            UI::MenuItem({
                .label = keys.inspector.add_point_light,
                .icon  = UI::Icon::Lightbulb,
            });

            UI::MenuItem({
                .label = keys.inspector.add_mesh_renderer,
                .icon  = UI::Icon::Cube,
            });
        });
    }
}
