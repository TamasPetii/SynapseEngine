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

#include "Numeric.h"
#include "Editor/Localization/Generated/Keys.h"
#include "Editor/Widgets/Style/DrawPrimitives.h"
#include "Editor/Widgets/Style/EditorTheme.h"
#include "Editor/Widgets/Core/UiContext.h"
#include "Editor/Widgets/Core/UiModifiers.h"
#include <algorithm>
#include <cstdio>
#include <imgui_internal.h>

namespace Syn::UI
{
    void SliderChromeBase::DrawFillChrome(const ImVec2& min, const ImVec2& max, float fraction, bool hovered, bool active, const char* text) {
        const auto& theme = GetTheme();
        const auto& p = theme.palette;
        const float rounding = theme.metrics.controlRounding;
        const float width = max.x - min.x;
        const float height = max.y - min.y;
        if (width <= 2.0f || height <= 2.0f) return;

        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImU32 trackBg = hovered ? ToU32(p.bgInsetHover) : ToU32(p.bgInset);
        const ImU32 trackBorder = active ? ToU32(p.accentBorder) : (hovered ? ToU32(p.borderControl) : ToU32(p.borderDark));
        DrawInsetWell(dl, min, max, trackBg, trackBorder, rounding);

        constexpr float innerPad = 1.0f;
        const float fillWidth = (width - innerPad * 2.0f) * std::clamp(fraction, 0.0f, 1.0f);

        if (fillWidth > 1.5f) {
            const ImVec2 fillMin(min.x + innerPad, min.y + innerPad);
            const ImVec2 fillMax(min.x + innerPad + fillWidth, max.y - innerPad);
            const ImVec4 fillTop = active ? WithAlpha(p.accentHover, 0.65f) : (hovered ? WithAlpha(p.accentHover, 0.52f) : WithAlpha(p.accent, 0.44f));
            const ImVec4 fillBot = active ? WithAlpha(p.accentActive, 0.56f) : (hovered ? WithAlpha(p.accentActive, 0.44f) : WithAlpha(p.accentActive, 0.35f));

            const ImDrawFlags fillFlags = (fraction > 0.98f) ? ImDrawFlags_RoundCornersAll : ImDrawFlags_RoundCornersLeft;
            DrawVerticalGradientRounded(dl, fillMin, fillMax, ToU32(fillTop), ToU32(fillBot), std::max(0.0f, rounding - 1.0f), fillFlags);

            const float handleX = std::clamp(fillMax.x - 2.0f, fillMin.x + 1.0f, max.x - 3.5f);
            dl->AddRectFilled(ImVec2(handleX, fillMin.y + 2.0f), ImVec2(handleX + 2.5f, fillMax.y - 2.0f), ToU32(active ? p.textPrimary : p.accentHover), 1.0f);
        }

        if (text && text[0] != '\0') {
            const ImVec2 textSize = ImGui::CalcTextSize(text);
            const ImVec2 textPos(min.x + (width - textSize.x) * 0.5f, min.y + (height - textSize.y) * 0.5f);
            dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), textPos, ToU32(p.textPrimary), text);
        }
    }

    void SliderChromeBase::PushTransparentColors() {
        ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_SliderGrab, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_SliderGrabActive, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0, 0, 0, 0));
    }

    void SliderChromeBase::PopTransparentColors() {
        ImGui::PopStyleColor(7);
    }

    WidgetResult SliderFloatWidget::operator()(const SliderFloatProps& props) {
        WidgetResult res{};
        if (GetContext().Search().IsDryRun()) return res;

        const bool pushDisabled = props.disabled && !GetContext().IsDisabled();
        if (pushDisabled) ImGui::BeginDisabled(true);
        if (props.width > 0.0f) ImGui::SetNextItemWidth(props.width);

        if (!props.id.empty()) ImGui::PushID(props.id.data(), props.id.data() + props.id.size());
        else ImGui::PushID("##Sf");

        float val = props.bind ? *props.bind : props.value;

        if (ImGui::TempInputIsActive(ImGui::GetID("##Sf"))) {
            res.changed = ImGui::SliderFloat("##Sf", &val, props.min, props.max, props.format);
            res.hovered = ImGui::IsItemHovered();
            res.activated = ImGui::IsItemActivated();
            res.deactivated = ImGui::IsItemDeactivatedAfterEdit();
        } else {
            PushTransparentColors();
            res.changed = ImGui::SliderFloat("##Sf", &val, props.min, props.max, props.format);
            PopTransparentColors();

            res.hovered = ImGui::IsItemHovered();
            res.activated = ImGui::IsItemActivated();
            res.deactivated = ImGui::IsItemDeactivatedAfterEdit();

            const float range = props.max - props.min;
            const float fraction = (range > 0.0f) ? ((val - props.min) / range) : 0.0f;
            char buf[64];
            std::snprintf(buf, sizeof(buf), props.format ? props.format : "%.3f", val);
            DrawFillChrome(ImGui::GetItemRectMin(), ImGui::GetItemRectMax(), fraction, res.hovered, ImGui::IsItemActive(), buf);
        }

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

    WidgetResult SliderIntWidget::operator()(const SliderIntProps& props) {
        WidgetResult res{};
        if (GetContext().Search().IsDryRun()) return res;

        const bool pushDisabled = props.disabled && !GetContext().IsDisabled();
        if (pushDisabled) ImGui::BeginDisabled(true);
        if (props.width > 0.0f) ImGui::SetNextItemWidth(props.width);

        if (!props.id.empty()) ImGui::PushID(props.id.data(), props.id.data() + props.id.size());
        else ImGui::PushID("##Si");

        int val = props.bind ? *props.bind : props.value;

        if (ImGui::TempInputIsActive(ImGui::GetID("##Si"))) {
            res.changed = ImGui::SliderInt("##Si", &val, props.min, props.max, props.format);
            res.hovered = ImGui::IsItemHovered();
            res.activated = ImGui::IsItemActivated();
            res.deactivated = ImGui::IsItemDeactivatedAfterEdit();
        } else {
            PushTransparentColors();
            res.changed = ImGui::SliderInt("##Si", &val, props.min, props.max, props.format);
            PopTransparentColors();

            res.hovered = ImGui::IsItemHovered();
            res.activated = ImGui::IsItemActivated();
            res.deactivated = ImGui::IsItemDeactivatedAfterEdit();

            const float range = static_cast<float>(props.max - props.min);
            const float fraction = (range > 0.0f) ? (static_cast<float>(val - props.min) / range) : 0.0f;
            char buf[64];
            std::snprintf(buf, sizeof(buf), props.format ? props.format : "%d", val);
            DrawFillChrome(ImGui::GetItemRectMin(), ImGui::GetItemRectMax(), fraction, res.hovered, ImGui::IsItemActive(), buf);
        }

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

    WidgetResult DragFloatWidget::operator()(const DragFloatProps& props) {
        WidgetResult res{};
        if (GetContext().Search().IsDryRun()) return res;

        const bool pushDisabled = props.disabled && !GetContext().IsDisabled();
        if (pushDisabled) ImGui::BeginDisabled(true);
        if (props.width > 0.0f) ImGui::SetNextItemWidth(props.width);

        if (!props.id.empty()) ImGui::PushID(props.id.data(), props.id.data() + props.id.size());
        else ImGui::PushID("##Df");

        float val = props.bind ? *props.bind : props.value;

        res.changed = ImGui::DragFloat("##Df", &val, props.speed, props.min, props.max, props.format);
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

    WidgetResult DragIntWidget::operator()(const DragIntProps& props) {
        WidgetResult res{};
        if (GetContext().Search().IsDryRun()) return res;

        const bool pushDisabled = props.disabled && !GetContext().IsDisabled();
        if (pushDisabled) ImGui::BeginDisabled(true);
        if (props.width > 0.0f) ImGui::SetNextItemWidth(props.width);

        if (!props.id.empty()) ImGui::PushID(props.id.data(), props.id.data() + props.id.size());
        else ImGui::PushID("##Di");

        int val = props.bind ? *props.bind : props.value;

        res.changed = ImGui::DragInt("##Di", &val, props.speed, props.min, props.max, props.format);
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

    WidgetResult DragVec2Widget::operator()(const DragVec2Props& props) {
        WidgetResult res{};
        if (GetContext().Search().IsDryRun()) return res;

        const bool pushDisabled = props.disabled && !GetContext().IsDisabled();
        if (pushDisabled) ImGui::BeginDisabled(true);

        if (!props.id.empty()) ImGui::PushID(props.id.data(), props.id.data() + props.id.size());
        else ImGui::PushID("##Dv2");

        glm::vec2 val = props.bind ? *props.bind : props.value;

        res.changed = ImGui::DragFloat2("##Dv2", &val.x, props.speed, props.min, props.max, props.format);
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

    WidgetResult DragVec3Widget::operator()(const DragVec3Props& props) {
        WidgetResult res{};
        if (GetContext().Search().IsDryRun()) return res;

        const bool pushDisabled = props.disabled && !GetContext().IsDisabled();
        if (pushDisabled) ImGui::BeginDisabled(true);

        if (!props.id.empty()) ImGui::PushID(props.id.data(), props.id.data() + props.id.size());
        else ImGui::PushID("##Dv3");

        glm::vec3 val = props.bind ? *props.bind : props.value;

        res.changed = ImGui::DragFloat3("##Dv3", &val.x, props.speed, props.min, props.max, props.format);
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

    WidgetResult DragVec4Widget::operator()(const DragVec4Props& props) {
        WidgetResult res{};
        if (GetContext().Search().IsDryRun()) return res;

        const bool pushDisabled = props.disabled && !GetContext().IsDisabled();
        if (pushDisabled) ImGui::BeginDisabled(true);

        if (!props.id.empty()) ImGui::PushID(props.id.data(), props.id.data() + props.id.size());
        else ImGui::PushID("##Dv4");

        glm::vec4 val = props.bind ? *props.bind : props.value;

        res.changed = ImGui::DragFloat4("##Dv4", &val.x, props.speed, props.min, props.max, props.format);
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

    bool Vec3ControlWidget::DrawAxis(const char* axisLabel, const char* dragId, float& value, float resetValue, float speed, const char* format, float groupWidth, float lineHeight, const ImVec4& axisColor, const ImVec4& axisHoverColor, WidgetResult& outRes) {
        const auto& theme = GetTheme();
        const auto& p = theme.palette;
        const float rounding = theme.metrics.controlRounding;
        constexpr float capWidth = 22.0f;
        const float dragWidth = std::max(28.0f, groupWidth - capWidth);

        bool changed = false;
        ImDrawList* dl = ImGui::GetWindowDrawList();

        ImGui::BeginGroup();
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));

        const ImVec2 capMin = ImGui::GetCursorScreenPos();
        const ImVec2 capMax(capMin.x + capWidth, capMin.y + lineHeight);

        ImGui::PushID(axisLabel);
        if (ImGui::InvisibleButton("##Reset", ImVec2(capWidth, lineHeight))) {
            value = resetValue;
            changed = true;
            outRes.activated = true;
            outRes.deactivated = true;
        }
        ImGui::PopID();

        const bool capHovered = ImGui::IsItemHovered();
        const bool capActive = ImGui::IsItemActive();
        if (capHovered) ShowItemTooltip(Fmt(keys.common.reset_axis_fmt, axisLabel, resetValue));

        const ImVec4 capTop = capActive ? axisColor : (capHovered ? axisHoverColor : axisColor);
        const ImVec4 capBot(capTop.x * 0.80f, capTop.y * 0.80f, capTop.z * 0.80f, 1.0f);

        DrawVerticalGradientRounded(dl, capMin, capMax, ToU32(capTop), ToU32(capBot), rounding, ImDrawFlags_RoundCornersLeft);
        DrawTopHighlight(dl, capMin, capMax, rounding, IM_COL32(255, 255, 255, 45));

        {
            ScopedFont boldFont(theme.fonts.semiBold);
            const ImVec2 textSize = ImGui::CalcTextSize(axisLabel);
            const ImVec2 textPos(capMin.x + (capWidth - textSize.x) * 0.5f, capMin.y + (lineHeight - textSize.y) * 0.5f);
            dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), textPos, IM_COL32(250, 252, 255, 245), axisLabel);
        }

        ImGui::SameLine();
        ImGui::PushItemWidth(dragWidth);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, rounding);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.0f);
        ImGui::PushStyleColor(ImGuiCol_FrameBg, p.bgInset);
        ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, p.bgInsetHover);
        ImGui::PushStyleColor(ImGuiCol_FrameBgActive, p.bgInsetActive);

        if (ImGui::DragFloat(dragId, &value, speed, 0.0f, 0.0f, format ? format : "%.3f")) changed = true;
        if (ImGui::IsItemActivated()) outRes.activated = true;
        if (ImGui::IsItemDeactivatedAfterEdit()) outRes.deactivated = true;

        const bool dragHovered = ImGui::IsItemHovered();
        const bool dragActive = ImGui::IsItemActive();
        outRes.hovered = outRes.hovered || dragHovered || capHovered;

        const ImVec2 dragMin = ImGui::GetItemRectMin();
        const ImVec2 dragMax = ImGui::GetItemRectMax();

        ImGui::PopStyleColor(3);
        ImGui::PopStyleVar(2);
        ImGui::PopItemWidth();

        const ImU32 joinBg = ToU32(dragActive ? p.bgInsetActive : (dragHovered ? p.bgInsetHover : p.bgInset));
        dl->AddRectFilled(dragMin, ImVec2(dragMin.x + rounding, dragMax.y), joinBg);
        dl->AddLine(ImVec2(capMax.x, capMin.y + 1.0f), ImVec2(capMax.x, capMax.y - 1.0f), ToU32(p.borderDark), 1.0f);

        const ImU32 border = dragActive ? ToU32(p.accentBorder) : ((dragHovered || capHovered) ? ToU32(p.borderControl) : ToU32(p.borderDark));
        dl->AddRect(capMin, dragMax, border, rounding, 0, 1.0f);

        ImGui::PopStyleVar();
        ImGui::EndGroup();

        return changed;
    }

    WidgetResult Vec3ControlWidget::operator()(const Vec3ControlProps& props) {
        WidgetResult res{};
        if (GetContext().Search().IsDryRun()) return res;

        const bool pushDisabled = props.disabled && !GetContext().IsDisabled();
        if (pushDisabled) ImGui::BeginDisabled(true);

        glm::vec3 val = props.bind ? *props.bind : props.value;
        const auto& p = GetTheme().palette;

        if (!props.id.empty()) ImGui::PushID(props.id.data(), props.id.data() + props.id.size());
        else ImGui::PushID("##Vec3");

        const float lineHeight = ImGui::GetFrameHeight();
        constexpr float spacing = 5.0f;
        const float groupWidth = std::max(44.0f, (ImGui::GetContentRegionAvail().x - spacing * 2.0f) / 3.0f);

        res.changed |= DrawAxis("X", "##X", val.x, props.resetValue, props.speed, props.format, groupWidth, lineHeight, p.axisX, p.axisXHover, res);
        ImGui::SameLine(0.0f, spacing);
        res.changed |= DrawAxis("Y", "##Y", val.y, props.resetValue, props.speed, props.format, groupWidth, lineHeight, p.axisY, p.axisYHover, res);
        ImGui::SameLine(0.0f, spacing);
        res.changed |= DrawAxis("Z", "##Z", val.z, props.resetValue, props.speed, props.format, groupWidth, lineHeight, p.axisZ, p.axisZHover, res);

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
