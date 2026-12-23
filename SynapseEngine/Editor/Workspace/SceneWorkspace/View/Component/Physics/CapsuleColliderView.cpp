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

#include "CapsuleColliderView.h"
#include "Editor/Widgets/New/UiWidgets.h"

namespace Syn
{
    void CapsuleColliderView::Draw(CapsuleColliderViewModel& vm) {
        CapsuleColliderState state = vm.GetState();
        if (!state.hasComponent) return;

        UI::PropertyCard({
            .title = keys.inspector.capsule_collider.card,
            .icon  = UI::Icon::CapsuleCollider,
        }, [&](UI::PropertyScope& g) {
            g.DragFloat({
                .label         = keys.inspector.capsule_collider.radius,
                .value         = state.radius,
                .speed         = 0.1f,
                .min           = 0.0f,
                .max           = 1000.0f,
                .format        = "%.2f",
                .onChange      = [&](float v) { vm.Dispatch(SetCapsuleColliderRadiusIntent{ v, true }); },
                .onDeactivated = [&](float v) { vm.Dispatch(SetCapsuleColliderRadiusIntent{ v, false }); },
            });

            g.DragFloat({
                .label         = keys.inspector.capsule_collider.half_height,
                .value         = state.halfHeight,
                .speed         = 0.1f,
                .min           = 0.0f,
                .max           = 1000.0f,
                .format        = "%.2f",
                .onChange      = [&](float v) { vm.Dispatch(SetCapsuleColliderHalfHeightIntent{ v, true }); },
                .onDeactivated = [&](float v) { vm.Dispatch(SetCapsuleColliderHalfHeightIntent{ v, false }); },
            });

            g.DragVec3({
                .label         = keys.inspector.capsule_collider.local_offset,
                .value         = state.localOffset,
                .speed         = 0.1f,
                .min           = -1000.0f,
                .max           = 1000.0f,
                .format        = "%.2f",
                .onChange      = [&](glm::vec3 v) { vm.Dispatch(SetCapsuleColliderLocalOffsetIntent{ v, true }); },
                .onDeactivated = [&](glm::vec3 v) { vm.Dispatch(SetCapsuleColliderLocalOffsetIntent{ v, false }); },
            });
        });
    }
}
