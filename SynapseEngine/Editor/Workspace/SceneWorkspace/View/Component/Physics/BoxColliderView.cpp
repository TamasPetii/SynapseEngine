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

#include "BoxColliderView.h"
#include "Editor/Widgets/New/UiWidgets.h"

namespace Syn
{
    void BoxColliderView::Draw(BoxColliderViewModel& vm) {
        BoxColliderState state = vm.GetState();
        if (!state.hasComponent) return;

        UI::PropertyCard({
            .title = keys.inspector.box_collider.card,
            .icon  = UI::Icon::BoxCollider,
        }, [&](UI::PropertyScope& g) {
            g.DragVec3({
                .label         = keys.inspector.box_collider.half_extents,
                .value         = state.halfExtents,
                .speed         = 0.1f,
                .min           = 0.0f,
                .max           = 1000.0f,
                .format        = "%.2f",
                .onChange      = [&](glm::vec3 v) { vm.Dispatch(SetBoxColliderHalfExtentsIntent{ v, true }); },
                .onDeactivated = [&](glm::vec3 v) { vm.Dispatch(SetBoxColliderHalfExtentsIntent{ v, false }); },
            });

            g.DragVec3({
                .label         = keys.inspector.box_collider.local_offset,
                .value         = state.localOffset,
                .speed         = 0.1f,
                .min           = -1000.0f,
                .max           = 1000.0f,
                .format        = "%.2f",
                .onChange      = [&](glm::vec3 v) { vm.Dispatch(SetBoxColliderLocalOffsetIntent{ v, true }); },
                .onDeactivated = [&](glm::vec3 v) { vm.Dispatch(SetBoxColliderLocalOffsetIntent{ v, false }); },
            });
        });
    }
}
