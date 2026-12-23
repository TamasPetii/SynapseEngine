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

#include "AnimationView.h"
#include "Editor/Widgets/New/UiWidgets.h"

namespace Syn
{
    void AnimationView::Draw(AnimationViewModel& vm) {
        AnimationState state = vm.GetState();
        if (!state.hasComponent) return;

        const auto& animKeys = keys.inspector.animation;

        UI::PropertyCard({
            .title = animKeys.card,
            .icon  = UI::Icon::Animation,
        }, [&](UI::PropertyScope& g) {
            g.DragFloat({
                .label         = animKeys.speed,
                .value         = state.speed,
                .speed         = 0.05f,
                .min           = 0.0f,
                .max           = 10.0f,
                .format        = "%.2f x",
                .onChange      = [&](float v) { vm.Dispatch(SetAnimationSpeedIntent{ v, true }); },
                .onDeactivated = [&](float v) { vm.Dispatch(SetAnimationSpeedIntent{ v, false }); },
            });

            g.SelectPair<uint32_t>({
                .label     = animKeys.clip,
                .value     = state.animationIndex,
                .items     = state.availableAnimations,
                .noneValue = UINT32_MAX,
                .noneLabel = keys.common.none,
                .onChange  = [&](uint32_t id) { vm.Dispatch(SetAnimationIndexIntent{ id }); },
            });
        });
    }
}
