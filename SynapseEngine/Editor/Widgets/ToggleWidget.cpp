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

#include "ToggleWidget.h"
#include "Editor/Style/EditorTheme.h"
#include "Editor/Style/DrawPrimitives.h"
#include <imgui_internal.h>

namespace Syn::UI {

    bool ToggleButton(const char* label, bool active, const ImVec2& sizeArg) {
        const auto& theme = GetTheme();
        const auto& p = theme.palette;
        const auto& m = theme.metrics;

        ScopedFont font(active ? theme.fonts.semiBold : theme.fonts.medium);

        const char* labelEnd = ImGui::FindRenderedTextEnd(label);
        const ImVec2 textSize = ImGui::CalcTextSize(label, labelEnd);
        const ImGuiStyle& style = ImGui::GetStyle();

        ImVec2 size = sizeArg;
        if (size.x <= 0.0f) size.x = textSize.x + style.FramePadding.x * 2.5f;
        if (size.y <= 0.0f) size.y = textSize.y + style.FramePadding.y * 2.0f;

        const ImVec2 min = ImGui::GetCursorScreenPos();
        const ImVec2 max(min.x + size.x, min.y + size.y);

        const bool clicked = ImGui::InvisibleButton(label, size);
        const bool hovered = ImGui::IsItemHovered();
        const bool held = ImGui::IsItemActive();

        ImDrawList* dl = ImGui::GetWindowDrawList();
        const float rounding = m.controlRounding;

        if (active) {
            DrawSoftShadow(dl, min, max, rounding, 2.5f, 1.5f, 0.85f);
            const ImVec4 topCol = hovered ? p.accentHover : p.accent;
            const ImVec4 botCol = p.accentActive;
            DrawBeveledPanel(
                dl,
                min,
                max,
                ToU32(topCol),
                ToU32(botCol),
                ToU32(hovered ? p.accentBorder : p.borderDark),
                rounding,
                ImDrawFlags_RoundCornersAll,
                true
            );
        } else {
            const ImVec4 topCol = held ? p.bgControlActive : (hovered ? p.bgHeaderHoverTop : p.bgHeaderTop);
            const ImVec4 botCol = held ? p.bgInset : (hovered ? p.bgHeaderHoverBot : p.bgHeaderBot);
            const ImVec4 borderCol = hovered ? p.borderControl : p.borderDark;
            DrawBeveledPanel(
                dl,
                min,
                max,
                ToU32(topCol),
                ToU32(botCol),
                ToU32(borderCol),
                rounding,
                ImDrawFlags_RoundCornersAll,
                !held
            );
        }

        const ImU32 textCol = active
            ? ToU32(p.textPrimary)
            : (hovered ? ToU32(p.textPrimary) : ToU32(p.textSecondary));

        const ImVec2 textPos(
            min.x + (size.x - textSize.x) * 0.5f,
            min.y + (size.y - textSize.y) * 0.5f
        );
        dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), textPos, textCol, label, labelEnd);

        return clicked;
    }

}
