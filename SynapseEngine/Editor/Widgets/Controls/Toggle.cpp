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

#include "Toggle.h"
#include "Editor/Widgets/Style/DrawPrimitives.h"
#include "Editor/Widgets/Style/EditorTheme.h"
#include "Editor/Widgets/Core/UiContext.h"
#include "Editor/Widgets/Core/UiModifiers.h"
#include <algorithm>

namespace Syn::UI
{
    WidgetResult CheckboxWidget::operator()(const ToggleProps& props) {
        WidgetResult res{};
        if (GetContext().Search().IsDryRun()) return res;

        const bool pushDisabled = props.disabled && !GetContext().IsDisabled();
        if (pushDisabled) ImGui::BeginDisabled(true);

        const auto& p = GetTheme().palette;
        const std::string_view labelText = props.label.Resolve();
        const bool hasLabel = !labelText.empty();
        const ImVec2 labelSize = hasLabel ? ImGui::CalcTextSize(labelText.data(), labelText.data() + labelText.size()) : ImVec2(0.0f, 0.0f);

        const float frameH = ImGui::GetFrameHeight();
        const float boxSize = std::min(19.0f, frameH - 3.0f);
        const float textGap = hasLabel ? ImGui::GetStyle().ItemInnerSpacing.x + 2.0f : 0.0f;

        const std::string_view stableId = !props.id.empty() ? props.id : props.label.StableId();
        if (!stableId.empty()) ImGui::PushID(stableId.data(), stableId.data() + stableId.size());
        else ImGui::PushID("##Chk");

        const bool curVal = props.bind ? *props.bind : props.value;
        const ImVec2 startPos = ImGui::GetCursorScreenPos();
        const bool pressed = ImGui::InvisibleButton("##Chk", ImVec2(boxSize + textGap + labelSize.x, frameH));
        const bool nextVal = pressed ? !curVal : curVal;

        res.clicked = pressed;
        res.changed = pressed;
        res.hovered = ImGui::IsItemHovered();
        const bool active = ImGui::IsItemActive();

        const float boxY = startPos.y + (frameH - boxSize) * 0.5f;
        const ImVec2 boxMin(startPos.x, boxY);
        const ImVec2 boxMax(startPos.x + boxSize, boxY + boxSize);
        constexpr float rounding = 4.0f;

        ImDrawList* dl = ImGui::GetWindowDrawList();

        if (nextVal) {
            const ImVec4 topCol = active ? p.accentActive : (res.hovered ? p.accentHover : p.accent);
            DrawBeveledPanel(dl, boxMin, boxMax, ToU32(topCol), ToU32(p.accentActive), ToU32(res.hovered ? p.accentBorder : p.borderDark), rounding, ImDrawFlags_RoundCornersAll, true);

            const ImVec2 pts[3] = {
                ImVec2(boxMin.x + boxSize * 0.22f, boxMin.y + boxSize * 0.52f),
                ImVec2(boxMin.x + boxSize * 0.43f, boxMin.y + boxSize * 0.73f),
                ImVec2(boxMin.x + boxSize * 0.78f, boxMin.y + boxSize * 0.29f)
            };
            dl->AddPolyline(pts, 3, IM_COL32(248, 250, 255, 255), ImDrawFlags_None, 2.1f);
        } else {
            DrawInsetWell(dl, boxMin, boxMax, ToU32(res.hovered ? p.bgInsetHover : p.bgInset), ToU32(res.hovered ? p.borderControl : p.borderDark), rounding);
        }

        if (hasLabel) {
            const ImVec2 textPos(boxMax.x + textGap, startPos.y + (frameH - labelSize.y) * 0.5f);
            dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), textPos, ToU32(res.hovered ? p.textPrimary : p.textSecondary), labelText.data(), labelText.data() + labelText.size());
        }

        ShowItemTooltip(props.tooltip);
        ImGui::PopID();
        if (pushDisabled) ImGui::EndDisabled();

        if (pressed) {
            if (props.bind) *props.bind = nextVal;
            if (props.onChange) props.onChange(nextVal);
        }

        return res;
    }

    WidgetResult ToggleSwitchWidget::operator()(const ToggleProps& props) {
        WidgetResult res{};
        if (GetContext().Search().IsDryRun()) return res;

        const bool pushDisabled = props.disabled && !GetContext().IsDisabled();
        if (pushDisabled) ImGui::BeginDisabled(true);

        const auto& p = GetTheme().palette;
        const std::string_view labelText = props.label.Resolve();
        const bool hasLabel = !labelText.empty();
        const ImVec2 labelSize = hasLabel ? ImGui::CalcTextSize(labelText.data(), labelText.data() + labelText.size()) : ImVec2(0.0f, 0.0f);

        const float frameH = ImGui::GetFrameHeight();
        const float trackH = std::min(19.0f, frameH - 3.0f);
        const float trackW = trackH * 1.85f;
        const float textGap = hasLabel ? ImGui::GetStyle().ItemInnerSpacing.x + 4.0f : 0.0f;

        const std::string_view stableId = !props.id.empty() ? props.id : props.label.StableId();
        if (!stableId.empty()) ImGui::PushID(stableId.data(), stableId.data() + stableId.size());
        else ImGui::PushID("##Sw");

        const bool curVal = props.bind ? *props.bind : props.value;
        const ImVec2 startPos = ImGui::GetCursorScreenPos();
        const bool pressed = ImGui::InvisibleButton("##Sw", ImVec2(trackW + textGap + labelSize.x, frameH));
        const bool nextVal = pressed ? !curVal : curVal;

        res.clicked = pressed;
        res.changed = pressed;
        res.hovered = ImGui::IsItemHovered();

        const float trackY = startPos.y + (frameH - trackH) * 0.5f;
        const ImVec2 trackMin(startPos.x, trackY);
        const ImVec2 trackMax(startPos.x + trackW, trackY + trackH);
        const float radius = trackH * 0.5f;

        ImDrawList* dl = ImGui::GetWindowDrawList();

        if (nextVal) {
            DrawBeveledPanel(dl, trackMin, trackMax, ToU32(res.hovered ? p.accentHover : p.accent), ToU32(p.accentActive), ToU32(res.hovered ? p.accentBorder : p.borderDark), radius, ImDrawFlags_RoundCornersAll, true);
        } else {
            DrawInsetWell(dl, trackMin, trackMax, ToU32(res.hovered ? p.bgInsetHover : p.bgInset), ToU32(res.hovered ? p.borderControl : p.borderDark), radius);
        }

        const float knobR = radius - 2.5f;
        const float knobX = nextVal ? (trackMax.x - radius) : (trackMin.x + radius);
        const float knobY = trackMin.y + radius;

        dl->AddCircleFilled(ImVec2(knobX, knobY + 1.0f), knobR, IM_COL32(0, 0, 0, 90), 16);
        dl->AddCircleFilled(ImVec2(knobX, knobY), knobR, ToU32(nextVal ? p.textPrimary : p.textSecondary), 16);

        if (hasLabel) {
            const ImVec2 textPos(trackMax.x + textGap, startPos.y + (frameH - labelSize.y) * 0.5f);
            dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), textPos, ToU32(res.hovered ? p.textPrimary : p.textSecondary), labelText.data(), labelText.data() + labelText.size());
        }

        ShowItemTooltip(props.tooltip);
        ImGui::PopID();
        if (pushDisabled) ImGui::EndDisabled();

        if (pressed) {
            if (props.bind) *props.bind = nextVal;
            if (props.onChange) props.onChange(nextVal);
        }

        return res;
    }

    WidgetResult RadioButtonWidget::operator()(const RadioButtonProps& props) {
        WidgetResult res{};
        if (GetContext().Search().IsDryRun()) return res;

        const bool pushDisabled = props.disabled && !GetContext().IsDisabled();
        if (pushDisabled) ImGui::BeginDisabled(true);

        const std::string_view stableId = !props.id.empty() ? props.id : props.label.StableId();
        if (!stableId.empty()) ImGui::PushID(stableId.data(), stableId.data() + stableId.size());
        else ImGui::PushID("##Radio");

        const std::string labelOwned(props.label.Resolve());
        res.clicked = ImGui::RadioButton(labelOwned.c_str(), props.active);
        res.changed = res.clicked;
        res.hovered = ImGui::IsItemHovered();

        ImGui::PopID();
        if (pushDisabled) ImGui::EndDisabled();

        if (res.clicked && props.onClick) props.onClick();
        return res;
    }
}
