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

#include "TransformView.h"
#include "Editor/Widgets/New/UiWidgets.h"

namespace Syn
{
    void TransformView::Draw(TransformViewModel& vm) {
        TransformState state = vm.GetState();

        UI::PropertyCard({
            .title = keys.inspector.transform.card,
            .icon  = UI::Icon::ArrowsAlt,
        }, [&](UI::PropertyScope& g) {
            g.Vec3({
                .label         = keys.inspector.transform.position,
                .value         = state.position,
                .resetValue    = 0.0f,
                .onChange      = [&](glm::vec3 v) { vm.Dispatch(SetPositionIntent{ v, true }); },
                .onDeactivated = [&](glm::vec3 v) { vm.Dispatch(SetPositionIntent{ v, false }); },
            });

            g.Vec3({
                .label         = keys.inspector.transform.rotation,
                .value         = state.rotation,
                .resetValue    = 0.0f,
                .onChange      = [&](glm::vec3 v) { vm.Dispatch(SetRotationIntent{ v, true }); },
                .onDeactivated = [&](glm::vec3 v) { vm.Dispatch(SetRotationIntent{ v, false }); },
            });

            g.Vec3({
                .label         = keys.inspector.transform.scale,
                .value         = state.scale,
                .resetValue    = 1.0f,
                .onChange      = [&](glm::vec3 v) { vm.Dispatch(SetScaleIntent{ v, true }); },
                .onDeactivated = [&](glm::vec3 v) { vm.Dispatch(SetScaleIntent{ v, false }); },
            });
        });
    }
}
