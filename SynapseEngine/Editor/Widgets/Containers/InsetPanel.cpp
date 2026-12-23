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

#include "InsetPanel.h"
#include "Editor/Widgets/Style/DrawPrimitives.h"
#include "Editor/Widgets/Style/EditorTheme.h"
#include <algorithm>
#include <string>

namespace Syn::UI
{
    bool InsetPanelWidget::operator()(const InsetPanelProps& props, UiAction body) {
        const bool visible = Begin(props);
        if (visible && body) body();
        End();
        return visible;
    }

    bool InsetPanelWidget::Begin(const InsetPanelProps& props) {
        const auto& theme = GetTheme();
        const auto& p = theme.palette;
        const auto& m = theme.metrics;

        ImGui::PushStyleColor(ImGuiCol_ChildBg, p.bgInset);
        ImGui::PushStyleColor(ImGuiCol_Border, p.borderDark);
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, m.insetRounding);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, props.padding);

        ImGuiChildFlags childFlags = ImGuiChildFlags_Borders;
        if (props.padding.x > 0.0f || props.padding.y > 0.0f) childFlags |= ImGuiChildFlags_AlwaysUseWindowPadding;
        if (props.autoResizeY) childFlags |= ImGuiChildFlags_AutoResizeY;

        const std::string idStr(props.id.empty() ? "##InsetPanel" : props.id);
        const bool open = ImGui::BeginChild(idStr.c_str(), props.size, childFlags, props.flags);

        if (open) {
            ImDrawList* dl = ImGui::GetWindowDrawList();
            const ImVec2 winMin = ImGui::GetWindowPos();
            const ImVec2 winMax(winMin.x + ImGui::GetWindowSize().x, winMin.y + ImGui::GetWindowSize().y);
            const float shadowH = std::min(5.0f, (winMax.y - winMin.y) * 0.2f);

            if (shadowH > 1.0f) {
                DrawVerticalGradientRounded(
                    dl,
                    ImVec2(winMin.x + 1.0f, winMin.y + 1.0f),
                    ImVec2(winMax.x - 1.0f, winMin.y + 1.0f + shadowH),
                    ToU32(p.innerShadowTop),
                    IM_COL32(0, 0, 0, 0),
                    std::max(0.0f, m.insetRounding - 1.0f),
                    ImDrawFlags_RoundCornersTop
                );
            }
        }

        return open;
    }

    void InsetPanelWidget::End() {
        ImGui::EndChild();

        const auto& theme = GetTheme();
        const ImVec2 min = ImGui::GetItemRectMin();
        const ImVec2 max = ImGui::GetItemRectMax();
        const float inset = std::min(theme.metrics.insetRounding * 0.65f, (max.x - min.x) * 0.25f);

        ImGui::GetWindowDrawList()->AddLine(
            ImVec2(min.x + inset, max.y + 0.5f),
            ImVec2(max.x - inset, max.y + 0.5f),
            ToU32(theme.palette.separatorLight),
            1.0f
        );

        ImGui::PopStyleVar(2);
        ImGui::PopStyleColor(2);
    }
}
