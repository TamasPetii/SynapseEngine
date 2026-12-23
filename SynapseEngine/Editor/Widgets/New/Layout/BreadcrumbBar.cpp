// Copyright (C) 2026 Tamu{00E1}s Pu{00E9}ter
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

#include "BreadcrumbBar.h"
#include "Editor/Style/EditorTheme.h"
#include "Editor/Widgets/New/Core/UiContext.h"
#include <imgui.h>
#include <string>

namespace Syn::UI
{
    void BreadcrumbBarWidget::operator()(const BreadcrumbBarProps& props) {
        if (GetContext().Search().IsDryRun() || props.items.empty()) return;

        const auto& theme = GetTheme();
        const auto& p = theme.palette;
        const float frameH = ImGui::GetFrameHeight();
        ImDrawList* dl = ImGui::GetWindowDrawList();

        if (!props.id.empty()) ImGui::PushID(props.id.data(), props.id.data() + props.id.size());
        else ImGui::PushID("##Breadcrumbs");

        for (size_t i = 0; i < props.items.size(); ++i) {
            if (i > 0) {
                ImGui::SameLine(0.0f, 4.0f);
                ImGui::AlignTextToFramePadding();
                ImGui::TextColored(p.textMuted, "%s", Icon::ChevronRight);
                ImGui::SameLine(0.0f, 4.0f);
            }

            const auto& item = props.items[i];
            const bool isLast = (i + 1 == props.items.size());

            ScopedFont font(isLast ? theme.fonts.semiBold : theme.fonts.regular);

            std::string display;
            if (item.icon && item.icon[0] != '\0') {
                display.append(item.icon);
                if (!item.label.IsEmpty()) display.push_back(' ');
            }
            display.append(item.label.Resolve());

            const ImVec2 ts = ImGui::CalcTextSize(display.c_str(), display.c_str() + display.size());
            constexpr float padX = 6.0f;
            const ImVec2 btnSize(ts.x + padX * 2.0f, frameH);
            const ImVec2 min = ImGui::GetCursorScreenPos();
            const ImVec2 max(min.x + btnSize.x, min.y + btnSize.y);

            ImGui::PushID(static_cast<int>(i));
            const bool clicked = ImGui::InvisibleButton("##Crumb", btnSize);
            const bool hovered = ImGui::IsItemHovered();
            ImGui::PopID();

            if (hovered && !isLast) dl->AddRectFilled(min, max, ToU32(p.bgControlHover), theme.metrics.controlRounding);

            const ImVec4 textCol = (isLast || hovered) ? p.textPrimary : p.textSecondary;
            dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), ImVec2(min.x + padX, min.y + (frameH - ts.y) * 0.5f), ToU32(textCol), display.c_str(), display.c_str() + display.size());

            if (clicked && !isLast && props.onSelect) props.onSelect(i);
        }

        ImGui::PopID();
    }
}
