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

#include "SpotLightView.h"
#include "Editor/Widgets/New/UiWidgets.h"

namespace Syn
{
    void SpotLightView::Draw(SpotLightViewModel& vm) {
        SpotLightState state = vm.GetState();
        if (!state.hasComponent) return;

        UI::PropertyCard({
            .title = keys.inspector.spot_light.card,
            .icon  = UI::Icon::Spotlight,
        }, [&](UI::PropertyScope& g) {
            g.Color3({
                .label         = keys.inspector.spot_light.color,
                .value         = state.color,
                .onChange      = [&](glm::vec3 v) { vm.Dispatch(SetSpotLightColorIntent{ v, true }); },
                .onDeactivated = [&](glm::vec3 v) { vm.Dispatch(SetSpotLightColorIntent{ v, false }); },
            });

            g.DragFloat({
                .label         = keys.inspector.spot_light.strength,
                .value         = state.strength,
                .speed         = 0.05f,
                .min           = 0.0f,
                .max           = 1000.0f,
                .format        = "%.2f",
                .onChange      = [&](float v) { vm.Dispatch(SetSpotLightStrengthIntent{ v, true }); },
                .onDeactivated = [&](float v) { vm.Dispatch(SetSpotLightStrengthIntent{ v, false }); },
            });

            g.DragFloat({
                .label         = keys.inspector.spot_light.range,
                .value         = state.range,
                .speed         = 0.1f,
                .min           = 0.0f,
                .max           = 1000.0f,
                .format        = "%.2f",
                .onChange      = [&](float v) { vm.Dispatch(SetSpotLightRangeIntent{ v, true }); },
                .onDeactivated = [&](float v) { vm.Dispatch(SetSpotLightRangeIntent{ v, false }); },
            });

            g.DragFloat({
                .label         = keys.inspector.spot_light.weaken_dist,
                .value         = state.weakenDistance,
                .speed         = 0.1f,
                .min           = 0.0f,
                .max           = 1000.0f,
                .format        = "%.2f",
                .onChange      = [&](float v) { vm.Dispatch(SetSpotLightWeakenIntent{ v, true }); },
                .onDeactivated = [&](float v) { vm.Dispatch(SetSpotLightWeakenIntent{ v, false }); },
            });

            g.DragFloat({
                .label         = keys.inspector.spot_light.inner_angle,
                .value         = state.innerAngle,
                .speed         = 0.1f,
                .min           = 0.0f,
                .max           = state.outerAngle,
                .format        = "%.1f deg",
                .onChange      = [&](float v) { vm.Dispatch(SetSpotLightInnerAngleIntent{ v, true }); },
                .onDeactivated = [&](float v) { vm.Dispatch(SetSpotLightInnerAngleIntent{ v, false }); },
            });

            g.DragFloat({
                .label         = keys.inspector.spot_light.outer_angle,
                .value         = state.outerAngle,
                .speed         = 0.1f,
                .min           = state.innerAngle,
                .max           = 90.0f,
                .format        = "%.1f deg",
                .onChange      = [&](float v) { vm.Dispatch(SetSpotLightOuterAngleIntent{ v, true }); },
                .onDeactivated = [&](float v) { vm.Dispatch(SetSpotLightOuterAngleIntent{ v, false }); },
            });

            g.Separator();

            g.Checkbox({
                .label    = keys.inspector.spot_light.cast_shadows,
                .value    = state.useShadow,
                .onChange = [&](bool v) { vm.Dispatch(SetSpotLightUseShadowIntent{ v }); },
            });

            if (state.useShadow) {
                g.Indent([&] {
                    g.DragFloat({
                        .label         = keys.inspector.spot_light.near_plane,
                        .value         = state.shadowNearPlane,
                        .speed         = 0.01f,
                        .min           = 0.01f,
                        .max           = 100.0f,
                        .format        = "%.3f",
                        .onChange      = [&](float v) { vm.Dispatch(SetSpotLightShadowNearIntent{ v, true }); },
                        .onDeactivated = [&](float v) { vm.Dispatch(SetSpotLightShadowNearIntent{ v, false }); },
                    });

                    g.DragFloat({
                        .label         = keys.inspector.spot_light.far_plane,
                        .value         = state.shadowFarPlane,
                        .speed         = 1.0f,
                        .min           = 1.0f,
                        .max           = 5000.0f,
                        .format        = "%.1f",
                        .onChange      = [&](float v) { vm.Dispatch(SetSpotLightShadowFarIntent{ v, true }); },
                        .onDeactivated = [&](float v) { vm.Dispatch(SetSpotLightShadowFarIntent{ v, false }); },
                    });
                });
            }
        });
    }
}
