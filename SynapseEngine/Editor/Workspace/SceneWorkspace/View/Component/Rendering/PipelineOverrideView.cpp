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

#include "PipelineOverrideView.h"
#include "Editor/Widgets/New/UiWidgets.h"

namespace Syn
{
    void PipelineOverrideView::Draw(PipelineOverrideViewModel& vm) {
        PipelineOverrideState state = vm.GetState();
        if (!state.hasComponent) return;

        UI::PropertyCard({
            .title = keys.inspector.pipeline_override.card,
            .icon  = UI::Icon::Magic,
        }, [&](UI::PropertyScope& g) {
            g.SelectPair<EntityID>({
                .label            = keys.inspector.pipeline_override.shared_entity,
                .value            = state.sharedPipelineEntity,
                .items            = state.compatibleSharedEntities,
                .includeNoneEntry = true,
                .noneValue        = NULL_ENTITY,
                .noneLabel        = keys.common.none,
                .onChange         = [&](EntityID id) { vm.Dispatch(SetSharedPipelineEntityIntent{ id }); },
            });

            g.Separator();

            if (state.expectedSlotCount == 0) {
                g.ReadOnly({
                    .label = keys.inspector.pipeline_override.info,
                    .value = keys.inspector.pipeline_override.no_model_info,
                    .tone  = UI::TextTone::Muted,
                });
            } else {
                for (uint32_t i = 0; i < state.expectedSlotCount; ++i) {
                    UI::PushId(static_cast<int>(i), [&] {
                        g.SelectPair<uint32_t>({
                            .label            = UI::Fmt(keys.inspector.pipeline_override.slot_fmt, i),
                            .value            = state.overrides[i],
                            .items            = state.availablePipelines,
                            .includeNoneEntry = true,
                            .noneValue        = UINT32_MAX,
                            .noneLabel        = UI::Raw("-"),
                            .onChange         = [&](uint32_t id) { vm.Dispatch(SetPipelineOverrideSlotIntent{ i, id }); },
                        });
                    });
                }
            }
        });
    }
}
