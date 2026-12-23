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

#include "DirectionLightView.h"
#include "Editor/Widgets/New/UiWidgets.h"

namespace Syn
{
    void DirectionLightView::Draw(DirectionLightViewModel& vm) {
        DirectionLightState state = vm.GetState();
        if (!state.hasComponent) return;

        UI::PropertyCard({
            .title = keys.inspector.direction_light.card,
            .icon  = UI::Icon::Sun,
        }, [&](UI::PropertyScope& g) {
            g.Color3({
                .label         = keys.inspector.direction_light.color,
                .value         = state.color,
                .onChange      = [&](glm::vec3 v) { vm.Dispatch(SetLightColorIntent{ v, true }); },
                .onDeactivated = [&](glm::vec3 v) { vm.Dispatch(SetLightColorIntent{ v, false }); },
            });

            g.DragFloat({
                .label         = keys.inspector.direction_light.strength,
                .value         = state.strength,
                .speed         = 0.05f,
                .min           = 0.0f,
                .max           = 1000.0f,
                .format        = "%.2f",
                .onChange      = [&](float v) { vm.Dispatch(SetLightStrengthIntent{ v, true }); },
                .onDeactivated = [&](float v) { vm.Dispatch(SetLightStrengthIntent{ v, false }); },
            });

            g.Separator();

            g.Checkbox({
                .label    = keys.inspector.direction_light.cast_shadows,
                .value    = state.useShadow,
                .onChange = [&](bool v) { vm.Dispatch(SetLightUseShadowIntent{ v }); },
            });

            if (state.useShadow) {
                g.Indent([&] {
                    g.DragFloat({
                        .label         = keys.inspector.direction_light.shadow_distance,
                        .value         = state.shadowFarPlane,
                        .speed         = 1.0f,
                        .min           = 10.0f,
                        .max           = 5000.0f,
                        .format        = "%.1f",
                        .onChange      = [&](float v) { vm.Dispatch(SetShadowFarPlaneIntent{ v, true }); },
                        .onDeactivated = [&](float v) { vm.Dispatch(SetShadowFarPlaneIntent{ v, false }); },
                    });

                    g.DragVec4({
                        .label         = keys.inspector.direction_light.cascade_splits,
                        .value         = state.cascadeSplits,
                        .speed         = 0.01f,
                        .min           = 0.0f,
                        .max           = 1.0f,
                        .format        = "%.3f",
                        .onChange      = [&](glm::vec4 v) { vm.Dispatch(SetCascadeSplitsIntent{ v, true }); },
                        .onDeactivated = [&](glm::vec4 v) { vm.Dispatch(SetCascadeSplitsIntent{ v, false }); },
                    });
                });
            }
        });
    }
}
