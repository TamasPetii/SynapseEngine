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

#include "FloatingToolbar.h"
#include "Editor/Widgets/Style/DrawPrimitives.h"
#include "Editor/Widgets/Style/EditorTheme.h"
#include <string>

namespace Syn::UI
{
    bool FloatingToolbarWidget::operator()(const FloatingToolbarProps& props, UiAction body) {
        const bool visible = Begin(props);
        if (visible && body) body();
        End();
        return visible;
    }

    bool FloatingToolbarWidget::Begin(const FloatingToolbarProps& props) {
        const auto& theme = GetTheme();
        const auto& p = theme.palette;
        const auto& m = theme.metrics;

        const ImVec2 maxPos(props.screenPos.x + props.size.x, props.screenPos.y + props.size.y);
        DrawSoftShadow(ImGui::GetWindowDrawList(), props.screenPos, maxPos, m.floatingRounding, 5.0f, 3.0f, 1.35f);

        ImGui::SetCursorScreenPos(props.screenPos);
        ImGui::PushStyleColor(ImGuiCol_ChildBg, p.bgFloating);
        ImGui::PushStyleColor(ImGuiCol_Border, p.borderSubtle);
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, m.floatingRounding);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, props.padding);

        const std::string idStr(props.id.empty() ? "##FloatingToolbar" : props.id);
        const bool open = ImGui::BeginChild(
            idStr.c_str(),
            props.size,
            ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding,
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse
        );

        if (open) {
            const ImVec2 winMin = ImGui::GetWindowPos();
            const ImVec2 winMax(winMin.x + ImGui::GetWindowSize().x, winMin.y + ImGui::GetWindowSize().y);
            DrawTopHighlight(ImGui::GetWindowDrawList(), winMin, winMax, m.floatingRounding, ToU32(p.highlightTop));
        }

        return open;
    }

    void FloatingToolbarWidget::End() {
        ImGui::EndChild();
        ImGui::PopStyleVar(2);
        ImGui::PopStyleColor(2);
    }
}
