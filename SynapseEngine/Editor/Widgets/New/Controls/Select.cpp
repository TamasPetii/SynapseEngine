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

#include "Select.h"
#include "Editor/Widgets/New/Core/UiModifiers.h"
#include <cstring>
#include <imgui.h>
#include <string>

namespace Syn::UI
{
    static const char* FormatSelectText(const char* icon, std::string_view label, char (&stackBuf)[256], std::string& overflow) {
        const size_t iconLen = (icon && icon[0] != '\0') ? std::strlen(icon) : 0;
        const size_t spaceLen = (iconLen > 0 && !label.empty()) ? 1 : 0;
        const size_t totalLen = iconLen + spaceLen + label.size();

        if (totalLen < sizeof(stackBuf)) {
            char* dst = stackBuf;
            if (iconLen > 0) {
                std::memcpy(dst, icon, iconLen);
                dst += iconLen;
            }
            if (spaceLen > 0) *dst++ = ' ';
            if (!label.empty()) {
                std::memcpy(dst, label.data(), label.size());
                dst += label.size();
            }
            *dst = '\0';
            return stackBuf;
        }

        overflow.reserve(totalLen);
        if (iconLen > 0) overflow.append(icon, iconLen);
        if (spaceLen > 0) overflow.push_back(' ');
        overflow.append(label);
        return overflow.c_str();
    }

    bool SelectWidgetBase::BeginCombo(std::string_view id, const char* previewIcon, std::string_view previewLabel, float width, bool disabled, bool& outPushedDisabled) {
        outPushedDisabled = disabled && !GetContext().IsDisabled();
        if (outPushedDisabled) ImGui::BeginDisabled(true);
        if (width > 0.0f) ImGui::SetNextItemWidth(width);

        if (!id.empty()) ImGui::PushID(id.data(), id.data() + id.size());
        else ImGui::PushID("##Sel");

        char stackBuf[256];
        std::string overflow;
        const char* preview = FormatSelectText(previewIcon, previewLabel, stackBuf, overflow);

        return ImGui::BeginCombo("##Sel", preview);
    }

    bool SelectWidgetBase::DrawItem(const char* icon, std::string_view label, bool isSelected) {
        char stackBuf[256];
        std::string overflow;
        const char* text = FormatSelectText(icon, label, stackBuf, overflow);

        const bool clicked = ImGui::Selectable(text, isSelected);
        if (isSelected) ImGui::SetItemDefaultFocus();
        return clicked;
    }

    void SelectWidgetBase::DrawClippedItems(size_t count, UiFn<void(size_t)> drawIndex) {
        ImGuiListClipper clipper;
        clipper.Begin(static_cast<int>(count));
        while (clipper.Step()) {
            for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i) {
                ImGui::PushID(i);
                drawIndex(static_cast<size_t>(i));
                ImGui::PopID();
            }
        }
    }

    void SelectWidgetBase::EndCombo(bool opened, bool pushedDisabled, const UiText& tooltip, WidgetResult& outRes) {
        if (opened) ImGui::EndCombo();

        outRes.hovered = ImGui::IsItemHovered();
        ShowItemTooltip(tooltip);

        ImGui::PopID();
        if (pushedDisabled) ImGui::EndDisabled();
    }
}
