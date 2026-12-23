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

#include "Window.h"
#include <string>

namespace Syn::UI
{
    bool WindowWidget::operator()(const WindowProps& props, UiAction body) {
        bool pushedPadding = false;
        const bool visible = Begin(props, pushedPadding);

        if (visible && body) body();

        End(pushedPadding);
        return visible;
    }

    bool WindowWidget::Begin(const WindowProps& props, bool& outPushedPadding) {
        outPushedPadding = (props.padding.x >= 0.0f && props.padding.y >= 0.0f);
        if (outPushedPadding) ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, props.padding);

        const std::string_view resolved = props.title.Resolve();
        const std::string_view stableId = !props.id.empty() ? props.id : props.title.StableId();

        std::string label;
        label.reserve(resolved.size() + stableId.size() + 16);

        if (props.icon && props.icon[0] != '\0') {
            label.append(props.icon);
            if (!resolved.empty()) label.push_back(' ');
        }

        label.append(resolved);

        if (!stableId.empty()) {
            label.append("###Win_");
            label.append(stableId);
        }

        return ImGui::Begin(label.c_str(), props.open, props.flags);
    }

    void WindowWidget::End(bool pushedPadding) {
        ImGui::End();
        if (pushedPadding) ImGui::PopStyleVar();
    }
}
