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
        TagState state = vm.GetState();

        UI::PropertyCard({
            .title = keys.inspector.tag.card,
            .icon  = UI::Icon::Tag,
        }, [&](UI::PropertyScope& g) {
            g.ReadOnly({
                .label = keys.inspector.tag.entity_id,
                .value = UI::Raw(std::to_string(_entityId)),
                .tone  = UI::TextTone::Muted,
                .mono  = true,
            });

            g.Checkbox({
                .label    = keys.inspector.tag.is_active,
                .value    = state.isEnabled,
                .onChange = [&](bool enabled) { vm.Dispatch(ToggleEntityIntent{ enabled }); },
            });

            g.InputText({
                .label       = keys.inspector.tag.name,
                .value       = state.name,
                .placeholder = keys.inspector.tag.name_placeholder,
                .onChange    = [&](std::string name) { vm.Dispatch(SetEntityNameIntent{ std::move(name) }); },
            });

            g.InputText({
                .label       = keys.inspector.tag.tag,
                .value       = state.tag,
                .placeholder = keys.inspector.tag.tag_placeholder,
                .onChange    = [&](std::string tag) { vm.Dispatch(SetEntityTagIntent{ std::move(tag) }); },
            });
        });
    }
}
