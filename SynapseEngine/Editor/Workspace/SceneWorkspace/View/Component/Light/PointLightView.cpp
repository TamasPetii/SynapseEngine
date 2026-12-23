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

#include "PointLightView.h"
#include "Editor/Widgets/New/UiWidgets.h"

namespace Syn
{
    void PointLightView::Draw(PointLightViewModel& vm) {
        PointLightState state = vm.GetState();
        if (!state.hasComponent) return;

        UI::PropertyCard({
            .title = keys.inspector.point_light.card,
            .icon  = UI::Icon::Lightbulb,
        }, [&](UI::PropertyScope& g) {
            g.Color3({
                .label         = keys.inspector.point_light.color,
                .value         = state.color,
                .onChange      = [&](glm::vec3 v) { vm.Dispatch(SetPointLightColorIntent{ v, true }); },
                .onDeactivated = [&](glm::vec3 v) { vm.Dispatch(SetPointLightColorIntent{ v, false }); },
            });

            g.DragFloat({
                .label         = keys.inspector.point_light.strength,
                .value         = state.strength,
                .speed         = 0.05f,
                .min           = 0.0f,
                .max           = 1000.0f,
                .format        = "%.2f",
                .onChange      = [&](float v) { vm.Dispatch(SetPointLightStrengthIntent{ v, true }); },
                .onDeactivated = [&](float v) { vm.Dispatch(SetPointLightStrengthIntent{ v, false }); },
            });

            g.DragFloat({
                .label         = keys.inspector.point_light.radius,
                .value         = state.radius,
                .speed         = 0.1f,
                .min           = 0.0f,
                .max           = 1000.0f,
                .format        = "%.2f",
                .onChange      = [&](float v) { vm.Dispatch(SetPointLightRadiusIntent{ v, true }); },
                .onDeactivated = [&](float v) { vm.Dispatch(SetPointLightRadiusIntent{ v, false }); },
            });

            g.DragFloat({
                .label         = keys.inspector.point_light.weaken_dist,
                .value         = state.weakenDistance,
                .speed         = 0.1f,
                .min           = 0.0f,
                .max           = 1000.0f,
                .format        = "%.2f",
                .onChange      = [&](float v) { vm.Dispatch(SetPointLightWeakenIntent{ v, true }); },
                .onDeactivated = [&](float v) { vm.Dispatch(SetPointLightWeakenIntent{ v, false }); },
            });

            g.Separator();

            g.Checkbox({
                .label    = keys.inspector.point_light.cast_shadows,
                .value    = state.useShadow,
                .onChange = [&](bool v) { vm.Dispatch(SetPointLightUseShadowIntent{ v }); },
            });

            if (state.useShadow) {
                g.Indent([&] {
                    g.DragFloat({
                        .label         = keys.inspector.point_light.near_plane,
                        .value         = state.shadowNearPlane,
                        .speed         = 0.01f,
                        .min           = 0.01f,
                        .max           = 100.0f,
                        .format        = "%.3f",
                        .onChange      = [&](float v) { vm.Dispatch(SetPointLightShadowNearIntent{ v, true }); },
                        .onDeactivated = [&](float v) { vm.Dispatch(SetPointLightShadowNearIntent{ v, false }); },
                    });

                    g.DragFloat({
                        .label         = keys.inspector.point_light.far_plane,
                        .value         = state.shadowFarPlane,
                        .speed         = 1.0f,
                        .min           = 1.0f,
                        .max           = 5000.0f,
                        .format        = "%.1f",
                        .onChange      = [&](float v) { vm.Dispatch(SetPointLightShadowFarIntent{ v, true }); },
                        .onDeactivated = [&](float v) { vm.Dispatch(SetPointLightShadowFarIntent{ v, false }); },
                    });
                });
            }
        });
    }
}
