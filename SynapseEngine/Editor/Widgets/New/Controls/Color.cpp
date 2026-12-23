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

#include "Color.h"
#include "Editor/Widgets/New/Core/UiContext.h"
#include "Editor/Widgets/New/Core/UiModifiers.h"

namespace Syn::UI
{
    WidgetResult ColorEdit3Widget::operator()(const ColorEdit3Props& props) {
        WidgetResult res{};
        if (GetContext().Search().IsDryRun()) return res;

        const bool pushDisabled = props.disabled && !GetContext().IsDisabled();
        if (pushDisabled) ImGui::BeginDisabled(true);

        if (!props.id.empty()) ImGui::PushID(props.id.data(), props.id.data() + props.id.size());
        else ImGui::PushID("##Col3");

        glm::vec3 val = props.bind ? *props.bind : props.value;

        res.changed = ImGui::ColorEdit3("##Col3", &val.x, props.flags);
        res.hovered = ImGui::IsItemHovered();
        res.activated = ImGui::IsItemActivated();
        res.deactivated = ImGui::IsItemDeactivatedAfterEdit();

        ShowItemTooltip(props.tooltip);
        ImGui::PopID();
        if (pushDisabled) ImGui::EndDisabled();

        if (res.activated && props.onActivated) props.onActivated();
        if (res.changed) {
            if (props.bind) *props.bind = val;
            if (props.onChange) props.onChange(val);
        }
        if (res.deactivated && props.onDeactivated) props.onDeactivated(val);

        return res;
    }

    WidgetResult ColorEdit4Widget::operator()(const ColorEdit4Props& props) {
        WidgetResult res{};
        if (GetContext().Search().IsDryRun()) return res;

        const bool pushDisabled = props.disabled && !GetContext().IsDisabled();
        if (pushDisabled) ImGui::BeginDisabled(true);

        if (!props.id.empty()) ImGui::PushID(props.id.data(), props.id.data() + props.id.size());
        else ImGui::PushID("##Col4");

        glm::vec4 val = props.bind ? *props.bind : props.value;

        res.changed = ImGui::ColorEdit4("##Col4", &val.x, props.flags);
        res.hovered = ImGui::IsItemHovered();
        res.activated = ImGui::IsItemActivated();
        res.deactivated = ImGui::IsItemDeactivatedAfterEdit();

        ShowItemTooltip(props.tooltip);
        ImGui::PopID();
        if (pushDisabled) ImGui::EndDisabled();

        if (res.activated && props.onActivated) props.onActivated();
        if (res.changed) {
            if (props.bind) *props.bind = val;
            if (props.onChange) props.onChange(val);
        }
        if (res.deactivated && props.onDeactivated) props.onDeactivated(val);

        return res;
    }
}
