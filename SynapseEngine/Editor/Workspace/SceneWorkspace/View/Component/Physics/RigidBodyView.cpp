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

#include "RigidBodyView.h"
#include "Editor/Widgets/New/UiWidgets.h"
#include <array>

namespace Syn
{
    void RigidBodyView::Draw(RigidBodyViewModel& vm) {
        RigidBodyState state = vm.GetState();
        if (!state.hasComponent) return;

        static const std::array<UI::SelectOption<PhysicsMotionType>, 3> motionOptions{{
            { PhysicsMotionType::Static,    keys.inspector.rigid_body.motion_static    },
            { PhysicsMotionType::Kinematic, keys.inspector.rigid_body.motion_kinematic },
            { PhysicsMotionType::Dynamic,   keys.inspector.rigid_body.motion_dynamic   },
        }};

        UI::PropertyCard({
            .title = keys.inspector.rigid_body.card,
            .icon  = UI::Icon::RigidBody,
        }, [&](UI::PropertyScope& g) {
            g.Select<PhysicsMotionType>({
                .label    = keys.inspector.rigid_body.motion_type,
                .value    = state.motionType,
                .options  = motionOptions,
                .onChange = [&](PhysicsMotionType type) { vm.Dispatch(SetRigidBodyMotionTypeIntent{ type }); },
            });

            g.Separator();

            g.DragFloat({
                .label         = keys.inspector.rigid_body.mass,
                .value         = state.mass,
                .speed         = 0.1f,
                .min           = 0.0f,
                .max           = 10000.0f,
                .format        = "%.2f",
                .onChange      = [&](float v) { vm.Dispatch(SetRigidBodyMassIntent{ v, true }); },
                .onDeactivated = [&](float v) { vm.Dispatch(SetRigidBodyMassIntent{ v, false }); },
            });

            g.DragFloat({
                .label         = keys.inspector.rigid_body.friction,
                .value         = state.friction,
                .speed         = 0.01f,
                .min           = 0.0f,
                .max           = 1.0f,
                .format        = "%.2f",
                .onChange      = [&](float v) { vm.Dispatch(SetRigidBodyFrictionIntent{ v, true }); },
                .onDeactivated = [&](float v) { vm.Dispatch(SetRigidBodyFrictionIntent{ v, false }); },
            });

            g.DragFloat({
                .label         = keys.inspector.rigid_body.restitution,
                .value         = state.restitution,
                .speed         = 0.01f,
                .min           = 0.0f,
                .max           = 1.0f,
                .format        = "%.2f",
                .onChange      = [&](float v) { vm.Dispatch(SetRigidBodyRestitutionIntent{ v, true }); },
                .onDeactivated = [&](float v) { vm.Dispatch(SetRigidBodyRestitutionIntent{ v, false }); },
            });

            g.Separator();

            g.DragInt({
                .label    = keys.inspector.rigid_body.layer,
                .value    = static_cast<int>(state.layer),
                .speed    = 1.0f,
                .min      = 0,
                .max      = 31,
                .onChange = [&](int v) { vm.Dispatch(SetRigidBodyLayerIntent{ static_cast<uint32_t>(v) }); },
            });
        });
    }
}
