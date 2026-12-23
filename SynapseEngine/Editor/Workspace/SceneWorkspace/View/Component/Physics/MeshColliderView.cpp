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

#include "MeshColliderView.h"
#include "Editor/Widgets/New/UiWidgets.h"

namespace Syn
{
    void MeshColliderView::Draw(MeshColliderViewModel& vm) {
        MeshColliderState state = vm.GetState();
        if (!state.hasComponent) return;

        const auto& meshKeys = keys.inspector.mesh_collider;

        UI::PropertyCard({
            .title = meshKeys.card,
            .icon  = UI::Icon::MeshCollider,
        }, [&](UI::PropertyScope& g) {
            g.SliderInt({
                .label    = meshKeys.target_lod,
                .value    = static_cast<int>(state.targetLodLevel),
                .min      = 0,
                .max      = 3,
                .onChange = [&](int v) { vm.Dispatch(SetMeshColliderTargetLodLevelIntent{ static_cast<uint32_t>(v) }); },
            });

            g.Separator();

            g.DragVec3({
                .label         = meshKeys.local_offset,
                .value         = state.localOffset,
                .speed         = 0.1f,
                .min           = -1000.0f,
                .max           = 1000.0f,
                .format        = "%.2f",
                .onChange      = [&](glm::vec3 v) { vm.Dispatch(SetMeshColliderLocalOffsetIntent{ v, true }); },
                .onDeactivated = [&](glm::vec3 v) { vm.Dispatch(SetMeshColliderLocalOffsetIntent{ v, false }); },
            });
        });
    }
}
