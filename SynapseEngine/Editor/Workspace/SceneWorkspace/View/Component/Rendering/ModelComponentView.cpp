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

#include "ModelComponentView.h"
#include "Editor/Widgets/New/UiWidgets.h"

namespace Syn
{
    void ModelComponentView::Draw(ModelComponentViewModel& vm) {
        ModelComponentState state = vm.GetState();
        if (!state.hasComponent) return;

        const auto& modelKeys = keys.inspector.model;

        UI::PropertyCard({
            .title = modelKeys.card,
            .icon  = UI::Icon::Model,
        }, [&](UI::PropertyScope& g) {
            g.SelectPair<uint32_t>({
                .label     = modelKeys.asset,
                .value     = state.modelIndex,
                .items     = state.availableModels,
                .noneValue = UINT32_MAX,
                .noneLabel = modelKeys.none_asset,
                .onChange  = [&](uint32_t id) { vm.Dispatch(SetModelIndexIntent{ id }); },
            });

            g.Separator();

            g.Checkbox({
                .label    = modelKeys.cast_shadow,
                .value    = state.castShadow,
                .onChange = [&](bool v) { vm.Dispatch(SetModelCastShadowIntent{ v }); },
            });

            g.Checkbox({
                .label    = modelKeys.receive_shadow,
                .value    = state.receiveShadow,
                .onChange = [&](bool v) { vm.Dispatch(SetModelReceiveShadowIntent{ v }); },
            });
        });
    }
}
