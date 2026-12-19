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
#include "Editor/Style/EditorTheme.h"
#include "Editor/Style/DrawPrimitives.h"
#include <imgui_internal.h>
#include <algorithm>
#include <cmath>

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
        ImGui::PushStyleColor(ImGuiCol_TableBorderLight, ImVec4(0.220f, 0.204f, 0.186f, 0.35f));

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

        if (indentLevel > 0) {
            constexpr float kStep = 14.0f;
            constexpr float kBranchW = 7.0f;
            constexpr float kTextGap = 6.0f;
            const float totalIndent = (indentLevel - 1) * kStep + 6.0f + kBranchW + kTextGap;

            const ImVec2 cellStart = ImGui::GetCursorScreenPos();
            const float frameH = ImGui::GetFrameHeight();
            const float cy = std::floor(cellStart.y + frameH * 0.5f) + 0.5f;
            const float rowTop = std::floor(cellStart.y + 2.0f) + 0.5f;
            const float rowBot = std::floor(cellStart.y + frameH - 2.0f) + 0.5f;
            const ImU32 guideCol = WithAlphaU32(p.textMuted, 0.45f);
            ImDrawList* dl = ImGui::GetWindowDrawList();

            for (int d = 0; d < indentLevel - 1; ++d) {
                const float gx = std::floor(cellStart.x + 5.0f + d * kStep) + 0.5f;
                dl->AddLine(ImVec2(gx, rowTop), ImVec2(gx, rowBot), guideCol, 1.0f);
            }

            const float bx = std::floor(cellStart.x + 5.0f + (indentLevel - 1) * kStep) + 0.5f;
            dl->AddLine(ImVec2(bx, rowTop), ImVec2(bx, cy), guideCol, 1.0f);
            dl->AddLine(ImVec2(bx, cy), ImVec2(bx + kBranchW, cy), guideCol, 1.0f);

            ImGui::Dummy(ImVec2(totalIndent, 0.0f));
            ImGui::SameLine(0.0f, 0.0f);
        }

        ImGui::AlignTextToFramePadding();
        ImGui::PushStyleColor(ImGuiCol_Text, p.textSecondary);
        ImGui::TextUnformatted(label, ImGui::FindRenderedTextEnd(label));
        ImGui::PopStyleColor();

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
