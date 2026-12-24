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

#include "Button.h"
#include "Editor/Widgets/Style/DrawPrimitives.h"
#include "Editor/Widgets/Style/EditorTheme.h"
#include "Editor/Widgets/Core/UiContext.h"
#include "Editor/Widgets/Core/UiDrawHelpers.h"
#include "Editor/Widgets/Core/UiModifiers.h"
#include <algorithm>
#include <cmath>

namespace Syn::UI
{
    std::string ButtonWidget::BuildLabel(const char* icon, std::string_view text) {
        std::string out;
        if (icon && icon[0] != '\0') {
            out.append(icon);
            if (!text.empty()) out.push_back(' ');
        }
        out.append(text);
        return out;
    }

    WidgetResult ButtonWidget::operator()(const ButtonProps& props) {
        WidgetResult res{};
        if (GetContext().Search().IsDryRun()) return res;

        const bool pushDisabled = props.disabled && !GetContext().IsDisabled();
        if (pushDisabled) ImGui::BeginDisabled(true);

        const auto& theme = GetTheme();
        const auto& p = theme.palette;
        const auto& m = theme.metrics;

        ScopedFont font(props.primary ? theme.fonts.semiBold : theme.fonts.medium);

        const std::string display = BuildLabel(props.icon, props.label.Resolve());
        const ImVec2 textSize = ImGui::CalcTextSize(display.c_str(), display.c_str() + display.size());
        const ImGuiStyle& style = ImGui::GetStyle();

        ImVec2 size(props.width, props.height);
        if (props.fullWidth) size.x = std::max(1.0f, ImGui::GetContentRegionAvail().x);
        else if (size.x <= 0.0f) size.x = textSize.x + style.FramePadding.x * 2.6f;

        if (size.y <= 0.0f) size.y = std::max(ImGui::GetFrameHeight(), textSize.y + style.FramePadding.y * 2.0f);

        const ImVec2 min = ImGui::GetCursorScreenPos();
        const ImVec2 max(min.x + size.x, min.y + size.y);

        const std::string_view stableId = !props.id.empty() ? props.id : props.label.StableId();
        if (!stableId.empty()) ImGui::PushID(stableId.data(), stableId.data() + stableId.size());
        else if (!display.empty()) ImGui::PushID(display.data(), display.data() + display.size());
        else ImGui::PushID("##Btn");

        res.clicked = ImGui::InvisibleButton("##Btn", size);
        res.changed = res.clicked;
        res.hovered = ImGui::IsItemHovered();
        const bool active = ImGui::IsItemActive();

        ImDrawList* dl = ImGui::GetWindowDrawList();
        if (!active) DrawSoftShadow(dl, min, max, m.controlRounding, 2.0f, 1.5f, 0.70f);

        ImVec4 topCol, botCol, borderCol;
        if (props.primary) {
            topCol = active ? p.accentActive : (res.hovered ? p.accentHover : p.accent);
            botCol = p.accentActive;
            borderCol = res.hovered ? p.accentBorder : p.borderDark;
        } else {
            topCol = active ? p.bgControlActive : (res.hovered ? p.bgHeaderHoverTop : p.bgHeaderTop);
            botCol = active ? p.bgInset : (res.hovered ? p.bgHeaderHoverBot : p.bgHeaderBot);
            borderCol = res.hovered ? p.borderControl : p.borderDark;
        }

        DrawBeveledPanel(dl, min, max, ToU32(topCol), ToU32(botCol), ToU32(borderCol), m.controlRounding, ImDrawFlags_RoundCornersAll, !active);

        const float innerMaxW = std::max(0.0f, size.x - style.FramePadding.x * 2.0f);
        std::string ellipsized;
        std::string_view drawText = display;
        ImVec2 drawTextSize = textSize;

        if ((props.width > 0.0f || props.fullWidth) && textSize.x > innerMaxW && innerMaxW > 4.0f) {
            ellipsized = TruncateWithEllipsis(display, innerMaxW);
            drawText = ellipsized;
            drawTextSize = ImGui::CalcTextSize(drawText.data(), drawText.data() + drawText.size());
        }

        const ImVec2 textPos(min.x + (size.x - drawTextSize.x) * 0.5f, min.y + (size.y - drawTextSize.y) * 0.5f + (active ? 0.5f : 0.0f));
        dl->PushClipRect(ImVec2(min.x + 2.0f, min.y + 1.0f), ImVec2(max.x - 2.0f, max.y - 1.0f), true);
        dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), textPos, ToU32(p.textPrimary), drawText.data(), drawText.data() + drawText.size());
        dl->PopClipRect();

        ShowItemTooltip(props.tooltip);
        ImGui::PopID();
        if (pushDisabled) ImGui::EndDisabled();
        if (res.clicked && props.onClick) props.onClick();

        return res;
    }

    WidgetResult IconButtonWidget::operator()(const IconButtonProps& props) {
        WidgetResult res{};
        if (GetContext().Search().IsDryRun()) return res;

        const bool pushDisabled = props.disabled && !GetContext().IsDisabled();
        if (pushDisabled) ImGui::BeginDisabled(true);

        const auto& theme = GetTheme();
        const auto& p = theme.palette;
        const float frameH = ImGui::GetFrameHeight();

        const ImVec2 size(props.width > 0.0f ? props.width : frameH, props.height > 0.0f ? props.height : frameH);
        const ImVec2 min = ImGui::GetCursorScreenPos();
        const ImVec2 max(min.x + size.x, min.y + size.y);

        if (!props.id.empty()) ImGui::PushID(props.id.data(), props.id.data() + props.id.size());
        else ImGui::PushID(props.icon ? props.icon : "icon");

        res.clicked = ImGui::InvisibleButton("##IconBtn", size);
        res.changed = res.clicked;
        res.hovered = ImGui::IsItemHovered();
        const bool held = ImGui::IsItemActive();

        ImDrawList* dl = ImGui::GetWindowDrawList();
        const float rounding = theme.metrics.controlRounding;

        if (props.active) {
            DrawBeveledPanel(dl, min, max, ToU32(res.hovered ? p.accentHover : p.accent), ToU32(p.accentActive), ToU32(p.borderDark), rounding, ImDrawFlags_RoundCornersAll, true);
        } else if (held || res.hovered) {
            dl->AddRectFilled(min, max, ToU32(held ? p.bgControlActive : p.bgControlHover), rounding);
            dl->AddRect(min, max, ToU32(p.borderSubtle), rounding, 0, 1.0f);
        }

        const ImVec4 iconCol = props.iconColor.value_or(props.active || res.hovered ? p.textPrimary : p.textSecondary);
        DrawCenteredGlyph(dl, min, max, props.icon, ToU32(iconCol));

        ShowItemTooltip(props.tooltip);
        ImGui::PopID();
        if (pushDisabled) ImGui::EndDisabled();
        if (res.clicked && props.onClick) props.onClick();

        return res;
    }

    WidgetResult ToggleButtonWidget::operator()(const ToggleButtonProps& props) {
        WidgetResult res{};
        if (GetContext().Search().IsDryRun()) return res;

        const bool pushDisabled = props.disabled && !GetContext().IsDisabled();
        if (pushDisabled) ImGui::BeginDisabled(true);

        const auto& theme = GetTheme();
        const auto& p = theme.palette;
        const auto& m = theme.metrics;

        ScopedFont font(props.active ? theme.fonts.semiBold : theme.fonts.medium);

        std::string display;
        if (props.icon && props.icon[0] != '\0') {
            display.append(props.icon);
            if (!props.label.IsEmpty()) display.push_back(' ');
        }
        display.append(props.label.Resolve());

        const ImVec2 textSize = ImGui::CalcTextSize(display.c_str(), display.c_str() + display.size());
        const ImGuiStyle& style = ImGui::GetStyle();

        ImVec2 size(props.width, props.height);
        if (size.x <= 0.0f) size.x = textSize.x + style.FramePadding.x * 2.5f;
        if (size.y <= 0.0f) size.y = textSize.y + style.FramePadding.y * 2.0f;

        const ImVec2 min = ImGui::GetCursorScreenPos();
        const ImVec2 max(min.x + size.x, min.y + size.y);

        const std::string_view stableId = !props.id.empty() ? props.id : props.label.StableId();
        if (!stableId.empty()) ImGui::PushID(stableId.data(), stableId.data() + stableId.size());
        else if (!display.empty()) ImGui::PushID(display.data(), display.data() + display.size());
        else ImGui::PushID("##ToggleBtn");

        res.clicked = ImGui::InvisibleButton("##ToggleBtn", size);
        res.changed = res.clicked;
        res.hovered = ImGui::IsItemHovered();
        const bool held = ImGui::IsItemActive();

        ImDrawList* dl = ImGui::GetWindowDrawList();
        const float rounding = m.controlRounding;

        if (props.active) {
            DrawSoftShadow(dl, min, max, rounding, 2.5f, 1.5f, 0.85f);
            DrawBeveledPanel(dl, min, max, ToU32(res.hovered ? p.accentHover : p.accent), ToU32(p.accentActive), ToU32(res.hovered ? p.accentBorder : p.borderDark), rounding, ImDrawFlags_RoundCornersAll, true);
        } else {
            const ImVec4 topCol = held ? p.bgControlActive : (res.hovered ? p.bgHeaderHoverTop : p.bgHeaderTop);
            const ImVec4 botCol = held ? p.bgInset : (res.hovered ? p.bgHeaderHoverBot : p.bgHeaderBot);
            DrawBeveledPanel(dl, min, max, ToU32(topCol), ToU32(botCol), ToU32(res.hovered ? p.borderControl : p.borderDark), rounding, ImDrawFlags_RoundCornersAll, !held);
        }

        const ImU32 textCol = ToU32((props.active || res.hovered) ? p.textPrimary : p.textSecondary);
        const ImVec2 textPos(min.x + (size.x - textSize.x) * 0.5f, min.y + (size.y - textSize.y) * 0.5f);
        dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), textPos, textCol, display.c_str(), display.c_str() + display.size());

        ShowItemTooltip(props.tooltip);
        ImGui::PopID();
        if (pushDisabled) ImGui::EndDisabled();
        if (res.clicked && props.onClick) props.onClick();

        return res;
    }

    WidgetResult TimedCopyButtonWidget::operator()(const TimedCopyButtonProps& props) {
        auto& state = GetContext().State();
        const bool showCopied = state.IsCopyFeedbackActive(props.id);

        return Button({
            .label   = showCopied ? props.copiedLabel : props.label,
            .id      = props.id,
            .icon    = showCopied ? Icon::Check : Icon::Copy,
            .tooltip = props.tooltip,
            .primary = showCopied,
            .height  = props.height > 0.0f ? props.height : ImGui::GetFrameHeight(),
            .onClick = [&] {
                if (props.onCopy) ImGui::SetClipboardText(props.onCopy().c_str());
                state.TriggerCopyFeedback(props.id, props.feedbackDurationSec);
            },
        });
    }

    WidgetResult FilterPillWidget::operator()(const FilterPillProps& props) {
        WidgetResult res{};
        if (GetContext().Search().IsDryRun()) return res;

        const auto& theme = GetTheme();
        const auto& p = theme.palette;
        const float h = ImGui::GetFrameHeight();
        const float rounding = theme.metrics.controlRounding;

        const std::string countStr = (props.count > 9999u) ? "9999+" : std::to_string(props.count);
        constexpr float iconSlotW = 16.0f;
        constexpr float padX = 7.0f;
        constexpr float iconGap = 5.0f;

        float countW = 0.0f;
        {
            ScopedFont mono(theme.fonts.mono);
            countW = ImGui::CalcTextSize(countStr.c_str(), countStr.c_str() + countStr.size()).x;
        }

        const float totalW = padX + iconSlotW + iconGap + countW + padX;
        const ImVec2 min = ImGui::GetCursorScreenPos();
        const ImVec2 max(min.x + totalW, min.y + h);

        if (!props.id.empty()) ImGui::PushID(props.id.data(), props.id.data() + props.id.size());
        else ImGui::PushID("##FilterPill");

        res.clicked = ImGui::InvisibleButton("##FilterPill", ImVec2(totalW, h));
        res.changed = res.clicked;
        res.hovered = ImGui::IsItemHovered();
        const bool held = ImGui::IsItemActive();

        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec4 levelCol = props.accentColor.value_or(ResolveToneColor(props.tone));
        const bool isNeutral = (!props.accentColor.has_value() && props.tone == TextTone::Primary);
        const ImVec4 activeIconCol = isNeutral ? p.accentText : levelCol;

        if (props.active) {
            const ImVec4 bgTop = held ? p.bgControlActive : (res.hovered ? p.bgControlHover : p.bgControl);
            const ImVec4 bgBot = held ? p.bgInset : p.bgSurface;
            const ImVec4 borderBase = isNeutral ? p.accentText : levelCol;
            const ImVec4 borderCol = WithAlpha(borderBase, res.hovered ? 0.65f : 0.42f);

            DrawBeveledPanel(dl, min, max, ToU32(bgTop), ToU32(bgBot), ToU32(borderCol), rounding, ImDrawFlags_RoundCornersAll, !held);
        } else {
            DrawInsetWell(dl, min, max, ToU32(res.hovered ? p.bgInsetHover : p.bgInset), ToU32(res.hovered ? p.borderControl : p.borderDark), rounding);
        }

        const float iconStartX = min.x + padX;
        const ImVec4 iconCol = props.active ? activeIconCol : WithAlpha(p.textMuted, 0.55f);
        DrawCenteredGlyph(dl, ImVec2(iconStartX, min.y), ImVec2(iconStartX + iconSlotW, max.y), props.icon, ToU32(iconCol));

        {
            ScopedFont mono(theme.fonts.mono);
            const ImVec2 cSize = ImGui::CalcTextSize(countStr.c_str(), countStr.c_str() + countStr.size());
            const ImVec4 textCol = props.active
                ? ((props.count > 0u) ? p.textPrimary : p.textSecondary)
                : WithAlpha(p.textMuted, 0.60f);
            dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), ImVec2(std::floor(iconStartX + iconSlotW + iconGap), std::floor(min.y + (h - cSize.y) * 0.5f)), ToU32(textCol), countStr.c_str(), countStr.c_str() + countStr.size());
        }

        ShowItemTooltip(props.tooltip);
        ImGui::PopID();

        if (res.clicked && props.onClick) props.onClick();
        return res;
    }

    WidgetResult HelpButtonWidget::operator()(const HelpButtonProps& props) {
        return IconButton({
            .id        = props.id.empty() ? "help" : props.id,
            .icon      = props.icon,
            .tooltip   = props.tooltip,
            .iconColor = GetTheme().palette.textMuted,
        });
    }
}
