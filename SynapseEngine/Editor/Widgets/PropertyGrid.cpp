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

#include "PropertyGrid.h"
#include "Controls.h"
#include "Editor/Manager/EditorIcons.h"
#include "Editor/Style/EditorTheme.h"
#include "Editor/Style/DrawPrimitives.h"
#include <imgui_internal.h>
#include <algorithm>

namespace Syn::UI {

    bool BeginPropertyGrid(const char* id, float /*labelColumnRatio*/) {
        // SizingFixedFit + WidthFixed(0) auto-fits Column 0 to the widest label automatically
        // on every frame (even when expanding conditional sub-properties), while Column 1 uses
        // an explicit stretch weight (1.0f) so controls always start right after the label and
        // never trigger ImGui's 0/0 SizingStretchProp NaN bug.
        const ImGuiTableFlags flags =
            ImGuiTableFlags_BordersInnerV |
            ImGuiTableFlags_SizingFixedFit |
            ImGuiTableFlags_NoSavedSettings;

        ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(8.0f, 4.0f));
        ImGui::PushStyleColor(ImGuiCol_TableBorderLight, ImVec4(0.160f, 0.175f, 0.210f, 0.35f));

        const float availW = std::max(1.0f, ImGui::GetContentRegionAvail().x);

        const bool isOpen = ImGui::BeginTable(id, 2, flags, ImVec2(availW, 0.0f));
        if (isOpen) {
            ImGui::TableSetupColumn("Label", ImGuiTableColumnFlags_WidthFixed);
            ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch, 1.0f);
        }
        else {
            ImGui::PopStyleColor();
            ImGui::PopStyleVar();
        }

        return isOpen;
    }

    void EndPropertyGrid() {
        ImGui::EndTable();
        ImGui::PopStyleColor();
        ImGui::PopStyleVar();
    }

    void PropertySeparator() {
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        {
            const ImVec2 p0 = ImGui::GetCursorScreenPos();
            const float w = ImGui::GetContentRegionAvail().x;
            DrawEtchedSeparator(ImGui::GetWindowDrawList(), p0.x, p0.x + w, p0.y + 3.0f);
            ImGui::Dummy(ImVec2(0.0f, 6.0f));
        }
        ImGui::TableSetColumnIndex(1);
        {
            const ImVec2 p0 = ImGui::GetCursorScreenPos();
            const float w = ImGui::GetContentRegionAvail().x;
            DrawEtchedSeparator(ImGui::GetWindowDrawList(), p0.x, p0.x + w, p0.y + 3.0f);
            ImGui::Dummy(ImVec2(0.0f, 6.0f));
        }
    }

    void PropertySectionHeader(const char* title) {
        const auto& theme = GetTheme();
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::Spacing();
        {
            ScopedFont semiBold(theme.fonts.semiBold);
            ImGui::TextColored(theme.palette.textPrimary, "%s", title);
        }
    }

    void BeginProperty(const char* label, int indentLevel) {
        const auto& p = GetTheme().palette;

        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::AlignTextToFramePadding();

        if (indentLevel > 0) {
            float indentSize = indentLevel * 14.0f;
            ImGui::Indent(indentSize);

            ImGui::TextColored(p.textMuted, SYN_ICON_LEVEL_DOWN_ALT);
            ImGui::SameLine(0, 5.0f);
        }

        ImGui::PushStyleColor(ImGuiCol_Text, p.textSecondary);
        ImGui::TextUnformatted(label, ImGui::FindRenderedTextEnd(label));
        ImGui::PopStyleColor();

        if (indentLevel > 0) {
            ImGui::Unindent(indentLevel * 14.0f);
        }

        ImGui::TableSetColumnIndex(1);
        ImGui::SetNextItemWidth(-FLT_MIN);
    }

    bool PropertyDragFloat(const char* label, float& value, float v_speed, float v_min, float v_max, const char* format, int indentLevel) {
        BeginProperty(label, indentLevel);
        std::string widgetId = std::string("##") + label;
        bool changed = ImGui::DragFloat(widgetId.c_str(), &value, v_speed, v_min, v_max, format);
        return changed || ImGui::IsItemDeactivatedAfterEdit();
    }

    bool PropertyDragFloat2(const char* label, glm::vec2& values, float v_speed, float v_min, float v_max, const char* format, int indentLevel) {
        BeginProperty(label, indentLevel);
        std::string widgetId = std::string("##") + label;
        bool changed = ImGui::DragFloat2(widgetId.c_str(), &values.x, v_speed, v_min, v_max, format);
        return changed || ImGui::IsItemDeactivatedAfterEdit();
    }

    bool PropertyDragFloat3(const char* label, glm::vec3& values, float v_speed, float v_min, float v_max, const char* format, int indentLevel) {
        BeginProperty(label, indentLevel);
        std::string widgetId = std::string("##") + label;
        bool changed = ImGui::DragFloat3(widgetId.c_str(), &values.x, v_speed, v_min, v_max, format);
        return changed || ImGui::IsItemDeactivatedAfterEdit();
    }

    bool PropertyDragFloat4(const char* label, glm::vec4& values, float v_speed, float v_min, float v_max, const char* format, int indentLevel) {
        BeginProperty(label, indentLevel);
        std::string widgetId = std::string("##") + label;
        bool changed = ImGui::DragFloat4(widgetId.c_str(), &values.x, v_speed, v_min, v_max, format);
        return changed || ImGui::IsItemDeactivatedAfterEdit();
    }

    bool PropertyDragInt(const char* label, int& value, float v_speed, int v_min, int v_max, const char* format, int indentLevel) {
        BeginProperty(label, indentLevel);
        std::string widgetId = std::string("##") + label;
        bool changed = ImGui::DragInt(widgetId.c_str(), &value, v_speed, v_min, v_max, format);
        return changed || ImGui::IsItemDeactivatedAfterEdit();
    }

    bool PropertySliderInt(const char* label, int& value, int v_min, int v_max, const char* format, int indentLevel) {
        BeginProperty(label, indentLevel);
        std::string widgetId = std::string("##") + label;
        bool changed = Syn::UI::SliderInt(widgetId.c_str(), &value, v_min, v_max, format);
        return changed || ImGui::IsItemDeactivatedAfterEdit();
    }

    bool PropertySliderFloat(const char* label, float& value, float v_min, float v_max, const char* format, int indentLevel) {
        BeginProperty(label, indentLevel);
        std::string widgetId = std::string("##") + label;
        bool changed = Syn::UI::SliderFloat(widgetId.c_str(), &value, v_min, v_max, format);
        return changed || ImGui::IsItemDeactivatedAfterEdit();
    }

    bool PropertySliderFloat2(const char* label, glm::vec2& values, float v_min, float v_max, const char* format, int indentLevel) {
        BeginProperty(label, indentLevel);
        std::string widgetId = std::string("##") + label;
        bool changed = ImGui::SliderFloat2(widgetId.c_str(), &values.x, v_min, v_max, format);
        return changed || ImGui::IsItemDeactivatedAfterEdit();
    }

    bool PropertySliderFloat3(const char* label, glm::vec3& values, float v_min, float v_max, const char* format, int indentLevel) {
        BeginProperty(label, indentLevel);
        std::string widgetId = std::string("##") + label;
        bool changed = ImGui::SliderFloat3(widgetId.c_str(), &values.x, v_min, v_max, format);
        return changed || ImGui::IsItemDeactivatedAfterEdit();
    }

    bool PropertySliderFloat4(const char* label, glm::vec4& values, float v_min, float v_max, const char* format, int indentLevel) {
        BeginProperty(label, indentLevel);
        std::string widgetId = std::string("##") + label;
        bool changed = ImGui::SliderFloat4(widgetId.c_str(), &values.x, v_min, v_max, format);
        return changed || ImGui::IsItemDeactivatedAfterEdit();
    }

    bool PropertyColor3(const char* label, glm::vec3& color, int indentLevel) {
        BeginProperty(label, indentLevel);
        std::string widgetId = std::string("##") + label;
        bool changed = ImGui::ColorEdit3(widgetId.c_str(), &color.x);
        return changed || ImGui::IsItemDeactivatedAfterEdit();
    }

    bool PropertyColor4(const char* label, glm::vec4& color, int indentLevel) {
        BeginProperty(label, indentLevel);
        std::string widgetId = std::string("##") + label;
        bool changed = ImGui::ColorEdit4(widgetId.c_str(), &color.x);
        return changed || ImGui::IsItemDeactivatedAfterEdit();
    }

    bool PropertyCheckbox(const char* label, bool& value, int indentLevel) {
        BeginProperty(label, indentLevel);
        std::string widgetId = std::string("##") + label;
        return Syn::UI::Checkbox(widgetId.c_str(), &value);
    }

    bool PropertyToggleSwitch(const char* label, bool& value, int indentLevel) {
        BeginProperty(label, indentLevel);
        std::string widgetId = std::string("##") + label;
        return Syn::UI::ToggleSwitch(widgetId.c_str(), &value);
    }

    bool BeginPropertyCombo(const char* label, const char* preview_value, int indentLevel) {
        BeginProperty(label, indentLevel);
        std::string widgetId = std::string("##") + label;
        return ImGui::BeginCombo(widgetId.c_str(), preview_value);
    }

    void EndPropertyCombo() {
        ImGui::EndCombo();
    }

    void PropertyText(const char* label, const char* text, int indentLevel) {
        BeginProperty(label, indentLevel);
        ImGui::TextUnformatted(text);
    }
}
