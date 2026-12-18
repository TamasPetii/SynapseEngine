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

#include "Vector3Widget.h"
#include "Editor/Style/EditorTheme.h"
#include "Editor/Style/DrawPrimitives.h"
#include <imgui_internal.h>
#include <algorithm>

namespace Syn::UI {

    namespace {
        bool DrawAxisControl(const char* axisLabel,
                             const char* dragId,
                             float& value,
                             float resetValue,
                             float groupWidth,
                             float lineHeight,
                             const ImVec4& axisColor,
                             const ImVec4& axisHoverColor,
                             bool& outDeactivated)
        {
            const auto& theme = GetTheme();
            const auto& p = theme.palette;
            const float rounding = theme.metrics.controlRounding;
            const float capWidth = 22.0f;
            const float dragWidth = std::max(28.0f, groupWidth - capWidth);

            bool changed = false;
            ImDrawList* dl = ImGui::GetWindowDrawList();

            ImGui::BeginGroup();
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));

            // Left colored axis cap (click to reset)
            const ImVec2 capMin = ImGui::GetCursorScreenPos();
            const ImVec2 capMax(capMin.x + capWidth, capMin.y + lineHeight);

            const std::string btnId = std::string("##Reset_") + axisLabel;
            if (ImGui::InvisibleButton(btnId.c_str(), ImVec2(capWidth, lineHeight))) {
                value = resetValue;
                changed = true;
                outDeactivated = true;
            }
            const bool capHovered = ImGui::IsItemHovered();
            const bool capActive = ImGui::IsItemActive();
            if (capHovered) {
                ImGui::SetTooltip("Click to reset %s (%.1f)", axisLabel, resetValue);
            }

            const ImVec4 capTop = capActive ? axisColor : (capHovered ? axisHoverColor : axisColor);
            const ImVec4 capBot(capTop.x * 0.80f, capTop.y * 0.80f, capTop.z * 0.80f, 1.0f);

            DrawVerticalGradientRounded(
                dl,
                capMin,
                capMax,
                ToU32(capTop),
                ToU32(capBot),
                rounding,
                ImDrawFlags_RoundCornersLeft
            );
            DrawTopHighlight(dl, capMin, capMax, rounding, IM_COL32(255, 255, 255, 45));

            {
                ScopedFont boldFont(theme.fonts.semiBold);
                const ImVec2 textSize = ImGui::CalcTextSize(axisLabel);
                const ImVec2 textPos(
                    capMin.x + (capWidth - textSize.x) * 0.5f,
                    capMin.y + (lineHeight - textSize.y) * 0.5f
                );
                dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), textPos, IM_COL32(250, 252, 255, 245), axisLabel);
            }

            // Seamlessly joined recessed DragFloat
            ImGui::SameLine();
            ImGui::PushItemWidth(dragWidth);
            ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, rounding);
            ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.0f);
            ImGui::PushStyleColor(ImGuiCol_FrameBg, p.bgInset);
            ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(0.075f, 0.082f, 0.100f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4(0.098f, 0.110f, 0.135f, 1.0f));

            if (ImGui::DragFloat(dragId, &value, 0.1f, 0.0f, 0.0f, "%.3f")) {
                changed = true;
            }
            if (ImGui::IsItemDeactivatedAfterEdit()) {
                outDeactivated = true;
            }
            const bool dragHovered = ImGui::IsItemHovered();
            const bool dragActive = ImGui::IsItemActive();
            const ImVec2 dragMin = ImGui::GetItemRectMin();
            const ImVec2 dragMax = ImGui::GetItemRectMax();

            ImGui::PopStyleColor(3);
            ImGui::PopStyleVar(2);
            ImGui::PopItemWidth();

            // Fill small left corners of DragFloat seamlessly behind the join
            dl->AddRectFilled(
                ImVec2(dragMin.x, dragMin.y),
                ImVec2(dragMin.x + rounding, dragMax.y),
                ToU32(dragActive ? ImVec4(0.098f, 0.110f, 0.135f, 1.0f)
                                 : (dragHovered ? ImVec4(0.075f, 0.082f, 0.100f, 1.0f) : p.bgInset))
            );
            // Re-stamp right edge of cap cleanly over the seam
            dl->AddLine(
                ImVec2(capMax.x, capMin.y + 1.0f),
                ImVec2(capMax.x, capMax.y - 1.0f),
                ToU32(p.borderDark),
                1.0f
            );

            // Unified crisp outer border around the entire axis capsule
            const ImU32 capsuleBorder = dragActive
                ? ToU32(p.accentBorder)
                : ((dragHovered || capHovered) ? ToU32(p.borderControl) : ToU32(p.borderDark));
            dl->AddRect(capMin, dragMax, capsuleBorder, rounding, 0, 1.0f);

            ImGui::PopStyleVar();
            ImGui::EndGroup();

            return changed;
        }
    }

    bool DrawVec3Control(const std::string& id, glm::vec3& values, float resetValue, bool& outDeactivated) {
        bool changed = false;
        outDeactivated = false;

        const auto& p = GetTheme().palette;

        ImGui::PushID(id.c_str());

        const float lineHeight = ImGui::GetFrameHeight();
        const float availWidth = ImGui::GetContentRegionAvail().x;
        const float groupSpacing = 5.0f;
        const float groupWidth = std::max(44.0f, (availWidth - groupSpacing * 2.0f) / 3.0f);

        changed |= DrawAxisControl("X", "##X", values.x, resetValue, groupWidth, lineHeight, p.axisX, p.axisXHover, outDeactivated);
        ImGui::SameLine(0.0f, groupSpacing);
        changed |= DrawAxisControl("Y", "##Y", values.y, resetValue, groupWidth, lineHeight, p.axisY, p.axisYHover, outDeactivated);
        ImGui::SameLine(0.0f, groupSpacing);
        changed |= DrawAxisControl("Z", "##Z", values.z, resetValue, groupWidth, lineHeight, p.axisZ, p.axisZHover, outDeactivated);

        ImGui::PopID();

        return changed;
    }

}
