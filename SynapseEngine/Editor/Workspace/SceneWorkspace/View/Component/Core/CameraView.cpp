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

#include "CameraView.h"
#include "Editor/Widgets/New/UiWidgets.h"

namespace Syn
{
    void CameraView::Draw(CameraViewModel& vm) {
        CameraState state = vm.GetState();
        if (!state.hasComponent) return;

        UI::PropertyCard({
            .title = keys.inspector.camera.card,
            .icon  = UI::Icon::Camera,
        }, [&](UI::PropertyScope& g) {
            g.Checkbox({
                .label    = keys.inspector.camera.orthographic,
                .value    = state.isOrthographic,
                .onChange = [&](bool v) { vm.Dispatch(SetCameraIsOrthographicIntent{ v }); },
            });

            g.Checkbox({
                .label    = keys.inspector.camera.orbit_camera,
                .value    = state.useOrbit,
                .onChange = [&](bool v) { vm.Dispatch(SetCameraUseOrbitIntent{ v }); },
            });

            g.Separator();

            g.DragFloat({
                .label         = keys.inspector.camera.yaw,
                .value         = state.yaw,
                .speed         = 0.1f,
                .min           = -360.0f,
                .max           = 360.0f,
                .format        = "%.2f",
                .onChange      = [&](float v) { vm.Dispatch(SetCameraYawIntent{ v, true }); },
                .onDeactivated = [&](float v) { vm.Dispatch(SetCameraYawIntent{ v, false }); },
            });

            g.DragFloat({
                .label         = keys.inspector.camera.pitch,
                .value         = state.pitch,
                .speed         = 0.1f,
                .min           = -89.0f,
                .max           = 89.0f,
                .format        = "%.2f",
                .onChange      = [&](float v) { vm.Dispatch(SetCameraPitchIntent{ v, true }); },
                .onDeactivated = [&](float v) { vm.Dispatch(SetCameraPitchIntent{ v, false }); },
            });

            g.Separator();

            if (state.isOrthographic) {
                g.DragFloat({
                    .label         = keys.inspector.camera.ortho_size,
                    .value         = state.orthoSize,
                    .speed         = 0.1f,
                    .min           = 1.0f,
                    .max           = 1000.0f,
                    .format        = "%.2f",
                    .onChange      = [&](float v) { vm.Dispatch(SetCameraOrthoSizeIntent{ v, true }); },
                    .onDeactivated = [&](float v) { vm.Dispatch(SetCameraOrthoSizeIntent{ v, false }); },
                });
            } else {
                g.DragFloat({
                    .label         = keys.inspector.camera.fov,
                    .value         = state.fov,
                    .speed         = 0.1f,
                    .min           = 1.0f,
                    .max           = 179.0f,
                    .format        = "%.2f",
                    .onChange      = [&](float v) { vm.Dispatch(SetCameraFovIntent{ v, true }); },
                    .onDeactivated = [&](float v) { vm.Dispatch(SetCameraFovIntent{ v, false }); },
                });
            }

            g.DragFloat({
                .label         = keys.inspector.camera.near_plane,
                .value         = state.nearPlane,
                .speed         = 0.01f,
                .min           = 0.001f,
                .max           = 100.0f,
                .format        = "%.3f",
                .onChange      = [&](float v) { vm.Dispatch(SetCameraNearPlaneIntent{ v, true }); },
                .onDeactivated = [&](float v) { vm.Dispatch(SetCameraNearPlaneIntent{ v, false }); },
            });

            g.DragFloat({
                .label         = keys.inspector.camera.far_plane,
                .value         = state.farPlane,
                .speed         = 1.0f,
                .min           = 1.0f,
                .max           = 10000.0f,
                .format        = "%.1f",
                .onChange      = [&](float v) { vm.Dispatch(SetCameraFarPlaneIntent{ v, true }); },
                .onDeactivated = [&](float v) { vm.Dispatch(SetCameraFarPlaneIntent{ v, false }); },
            });

            g.Separator();

            g.DragFloat({
                .label         = keys.inspector.camera.speed,
                .value         = state.speed,
                .speed         = 0.1f,
                .min           = 0.0f,
                .max           = 100.0f,
                .format        = "%.2f",
                .onChange      = [&](float v) { vm.Dispatch(SetCameraSpeedIntent{ v, true }); },
                .onDeactivated = [&](float v) { vm.Dispatch(SetCameraSpeedIntent{ v, false }); },
            });

            g.DragFloat({
                .label         = keys.inspector.camera.sensitivity,
                .value         = state.sensitivity,
                .speed         = 0.01f,
                .min           = 0.0f,
                .max           = 10.0f,
                .format        = "%.3f",
                .onChange      = [&](float v) { vm.Dispatch(SetCameraSensitivityIntent{ v, true }); },
                .onDeactivated = [&](float v) { vm.Dispatch(SetCameraSensitivityIntent{ v, false }); },
            });

            g.DragFloat({
                .label         = keys.inspector.camera.distance,
                .value         = state.distance,
                .speed         = 0.1f,
                .min           = 0.0f,
                .max           = 500.0f,
                .format        = "%.2f",
                .onChange      = [&](float v) { vm.Dispatch(SetCameraDistanceIntent{ v, true }); },
                .onDeactivated = [&](float v) { vm.Dispatch(SetCameraDistanceIntent{ v, false }); },
            });
        });
    }
}
