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

#include "TagView.h"
#include "Editor/Widgets/New/UiWidgets.h"
#include <string>

namespace Syn
{
    void TagView::Draw(TagViewModel& vm) {
        const auto& tagKeys = keys.inspector.tag;
        TagState state = vm.GetState();

        UI::PropertyCard({
            .title = tagKeys.card,
            .icon  = UI::Icon::Tag,
        }, [&](UI::PropertyScope& g) {
            g.ReadOnly({
                .label = tagKeys.entity_id,
                .value = UI::Raw(std::to_string(_entityId)),
                .tone  = UI::TextTone::Muted,
                .mono  = true,
            });

            g.Checkbox({
                .label    = tagKeys.is_active,
                .value    = state.isEnabled,
                .onChange = [&](bool enabled) { vm.Dispatch(ToggleEntityIntent{ enabled }); },
            });

            g.InputText({
                .label       = tagKeys.name,
                .value       = state.name,
                .placeholder = tagKeys.name_placeholder,
                .onChange    = [&](std::string name) { vm.Dispatch(SetEntityNameIntent{ std::move(name) }); },
            });

            g.InputText({
                .label       = tagKeys.tag,
                .value       = state.tag,
                .placeholder = tagKeys.tag_placeholder,
                .onChange    = [&](std::string tag) { vm.Dispatch(SetEntityTagIntent{ std::move(tag) }); },
            });
        });
    }
}
