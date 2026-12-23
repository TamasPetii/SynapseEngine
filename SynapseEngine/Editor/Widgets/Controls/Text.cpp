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

#include "Text.h"
#include "Editor/Widgets/Style/DrawPrimitives.h"
#include "Editor/Widgets/Style/EditorTheme.h"
#include "Editor/Widgets/Core/UiContext.h"
#include <algorithm>

namespace Syn::UI
{
    void TextWidget::operator()(const TextProps& props) {
        if (GetContext().Search().IsDryRun()) return;

        const auto& theme = GetTheme();
        ImFont* font = props.mono ? theme.fonts.mono : (props.semiBold ? theme.fonts.semiBold : nullptr);

        ScopedFont scoped(font);
        if (props.alignToFrame) ImGui::AlignTextToFramePadding();

        const std::string_view resolved = props.text.Resolve();
        ImGui::PushStyleColor(ImGuiCol_Text, ResolveToneColor(props.tone));

        if (props.wrap) {
            ImGui::PushTextWrapPos(0.0f);
            ImGui::TextUnformatted(resolved.data(), resolved.data() + resolved.size());
            ImGui::PopTextWrapPos();
        } else {
            ImGui::TextUnformatted(resolved.data(), resolved.data() + resolved.size());
        }

        ImGui::PopStyleColor();
    }

    int InputTextWidget::ResizeCallback(ImGuiInputTextCallbackData* data) {
        if (data->EventFlag == ImGuiInputTextFlags_CallbackResize) {
            auto* str = static_cast<std::string*>(data->UserData);
            str->resize(static_cast<size_t>(data->BufTextLen));
            data->Buf = str->data();
        }
        return 0;
    }

    WidgetResult InputTextWidget::operator()(const InputTextProps& props) {
        WidgetResult res{};
        if (GetContext().Search().IsDryRun()) return res;

        const bool pushDisabled = props.disabled && !GetContext().IsDisabled();
        if (pushDisabled) ImGui::BeginDisabled(true);
        if (props.autoFocus && ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
        if (props.width > 0.0f) ImGui::SetNextItemWidth(props.width);
        else ImGui::SetNextItemWidth(-1.0f);

        const std::string_view initial = props.bind ? std::string_view(*props.bind) : props.value;
        std::string buffer(initial);
        buffer.reserve(std::max<size_t>(buffer.size() + 32, 128));

        if (!props.id.empty()) ImGui::PushID(props.id.data(), props.id.data() + props.id.size());
        else ImGui::PushID("##InTxt");

        ImGuiInputTextFlags flags = props.flags | ImGuiInputTextFlags_CallbackResize;
        if (props.readOnly) flags |= ImGuiInputTextFlags_ReadOnly;
        if (props.selectAllOnFocus) flags |= ImGuiInputTextFlags_AutoSelectAll;
        if (props.onSubmit) flags |= ImGuiInputTextFlags_EnterReturnsTrue;

        const std::string hintOwned(props.placeholder.Resolve());
        const bool submitted = ImGui::InputTextWithHint("##InTxt", hintOwned.c_str(), buffer.data(), buffer.capacity() + 1, flags, ResizeCallback, &buffer);

        res.hovered = ImGui::IsItemHovered();
        res.activated = ImGui::IsItemActivated();
        res.deactivated = ImGui::IsItemDeactivatedAfterEdit();
        res.changed = (buffer != initial);

        ImGui::PopID();
        if (pushDisabled) ImGui::EndDisabled();

        if (res.changed) {
            if (props.bind) *props.bind = buffer;
            if (props.onChange) props.onChange(buffer);
        }
        if (submitted && props.onSubmit) props.onSubmit(buffer);

        return res;
    }

    int SearchBarWidget::ResizeCallback(ImGuiInputTextCallbackData* data) {
        if (data->EventFlag == ImGuiInputTextFlags_CallbackResize) {
            auto* str = static_cast<std::string*>(data->UserData);
            str->resize(static_cast<size_t>(data->BufTextLen));
            data->Buf = str->data();
        }
        return 0;
    }

    WidgetResult SearchBarWidget::operator()(const SearchBarProps& props) {
        WidgetResult res{};
        if (GetContext().Search().IsDryRun()) return res;

        const auto& theme = GetTheme();
        const auto& p = theme.palette;
        const float frameH = ImGui::GetFrameHeight();
        const float totalW = std::max(60.0f, (props.width > 0.0f) ? props.width : ImGui::GetContentRegionAvail().x);

        const ImVec2 min = ImGui::GetCursorScreenPos();
        const ImVec2 max(min.x + totalW, min.y + frameH);
        const float rounding = theme.metrics.controlRounding;

        std::string buffer(props.value);
        buffer.reserve(std::max<size_t>(buffer.size() + 32, 128));

        const bool hasText = !buffer.empty();
        constexpr float iconSlotW = 28.0f;
        const float clearSlotW = hasText ? 24.0f : 6.0f;

        ImDrawList* dl = ImGui::GetWindowDrawList();
        ImGui::PushID(props.id.data(), props.id.data() + props.id.size());

        DrawInsetWell(dl, min, max, ToU32(p.bgInset), ToU32(p.borderDark), rounding);

        const ImVec2 searchIconSize = ImGui::CalcTextSize(Icon::Search);
        dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), ImVec2(min.x + (iconSlotW - searchIconSize.x) * 0.5f + 2.0f, min.y + (frameH - searchIconSize.y) * 0.5f), ToU32(p.textMuted), Icon::Search);

        ImGui::SetCursorScreenPos(ImVec2(min.x + iconSlotW, min.y));
        ImGui::SetNextItemWidth(std::max(20.0f, totalW - iconSlotW - clearSlotW));
        ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0, 0, 0, 0));

        const std::string hintOwned(props.placeholder.Resolve());
        bool changed = ImGui::InputTextWithHint("##SearchInput", hintOwned.c_str(), buffer.data(), buffer.capacity() + 1, ImGuiInputTextFlags_CallbackResize, ResizeCallback, &buffer);
        const bool inputActive = ImGui::IsItemActive();
        const bool inputHovered = ImGui::IsItemHovered();

        ImGui::PopStyleColor(4);

        if (inputActive) dl->AddRect(min, max, ToU32(p.accentBorder), rounding, 0, 1.0f);
        else if (inputHovered) dl->AddRect(min, max, ToU32(p.borderControl), rounding, 0, 1.0f);

        if (hasText) {
            const ImVec2 clearMin(max.x - clearSlotW, min.y);
            ImGui::SetCursorScreenPos(clearMin);

            if (ImGui::InvisibleButton("##ClearSearch", ImVec2(clearSlotW, frameH))) {
                buffer.clear();
                changed = true;
            }

            const ImVec2 crossSize = ImGui::CalcTextSize("x");
            const ImU32 crossCol = ToU32(ImGui::IsItemHovered() ? p.textPrimary : p.textMuted);
            dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), ImVec2(clearMin.x + (clearSlotW - crossSize.x) * 0.5f, clearMin.y + (frameH - crossSize.y) * 0.5f - 1.0f), crossCol, "x");
        }

        ImGui::SetCursorScreenPos(min);
        ImGui::Dummy(ImVec2(totalW, frameH));
        ImGui::PopID();

        res.changed = changed;
        res.hovered = inputHovered;

        if (changed && props.onChange) props.onChange(std::move(buffer));
        return res;
    }

    void BadgeWidget::operator()(const BadgeProps& props) {
        if (GetContext().Search().IsDryRun()) return;

        const auto& theme = GetTheme();
        const auto& p = theme.palette;
        ScopedFont font(props.mono ? theme.fonts.mono : theme.fonts.medium);

        std::string display;
        if (props.icon && props.icon[0] != '\0') {
            display.append(props.icon);
            display.push_back(' ');
        }
        display.append(props.text.Resolve());

        const ImVec2 ts = ImGui::CalcTextSize(display.c_str(), display.c_str() + display.size());
        constexpr float padX = 7.0f;
        constexpr float padY = 2.5f;
        const ImVec2 pillSize(ts.x + padX * 2.0f, ts.y + padY * 2.0f);

        const ImVec2 min = ImGui::GetCursorScreenPos();
        const ImVec2 max(min.x + pillSize.x, min.y + pillSize.y);
        ImGui::Dummy(pillSize);

        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec4 toneCol = props.accentColor.value_or(ResolveToneColor(props.tone));
        const ImU32 bgCol = props.accentColor.has_value() ? WithAlphaU32(*props.accentColor, 0.16f) : ToU32(p.bgInset);
        const ImU32 borderCol = props.accentColor.has_value() ? WithAlphaU32(*props.accentColor, 0.50f) : ToU32(p.borderSubtle);

        dl->AddRectFilled(min, max, bgCol, 4.0f);
        dl->AddRect(min, max, borderCol, 4.0f, 0, 1.0f);
        dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), ImVec2(min.x + padX, min.y + padY), ToU32(toneCol), display.c_str(), display.c_str() + display.size());
    }
}
