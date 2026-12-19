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

#include "SurfaceWidgets.h"
#include "Editor/Style/EditorTheme.h"
#include "Editor/Style/DrawPrimitives.h"
#include <algorithm>

namespace Syn::UI {

    bool BeginInsetPanel(const char* strId,
                         const ImVec2& size,
                         const ImVec2& padding,
                         ImGuiWindowFlags windowFlags,
                         bool autoResizeY)
    {
        const auto& theme = GetTheme();
        const auto& p = theme.palette;
        const auto& m = theme.metrics;

        ImGui::PushStyleColor(ImGuiCol_ChildBg, p.bgInset);
        ImGui::PushStyleColor(ImGuiCol_Border, p.borderDark);
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, m.insetRounding);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, padding);

        ImGuiChildFlags childFlags = ImGuiChildFlags_Borders;
        if (padding.x > 0.0f || padding.y > 0.0f) {
            childFlags |= ImGuiChildFlags_AlwaysUseWindowPadding;
        }
        if (autoResizeY) {
            childFlags |= ImGuiChildFlags_AutoResizeY;
        }

        const bool open = ImGui::BeginChild(strId, size, childFlags, windowFlags);

        if (open) {
            ImDrawList* dl = ImGui::GetWindowDrawList();
            const ImVec2 winMin = ImGui::GetWindowPos();
            const ImVec2 winMax(winMin.x + ImGui::GetWindowSize().x, winMin.y + ImGui::GetWindowSize().y);
            const float shadowH = std::min(5.0f, (winMax.y - winMin.y) * 0.2f);
            if (shadowH > 1.0f) {
                DrawVerticalGradientRounded(
                    dl,
                    ImVec2(winMin.x + 1.0f, winMin.y + 1.0f),
                    ImVec2(winMax.x - 1.0f, winMin.y + 1.0f + shadowH),
                    ToU32(p.innerShadowTop),
                    IM_COL32(0, 0, 0, 0),
                    std::max(0.0f, m.insetRounding - 1.0f),
                    ImDrawFlags_RoundCornersTop
                );
            }
        }

        return open;
    }

    void EndInsetPanel() {
        ImGui::EndChild();

        // Subtle bottom catch-light beneath the recessed frame on parent draw list
        const auto& theme = GetTheme();
        const ImVec2 min = ImGui::GetItemRectMin();
        const ImVec2 max = ImGui::GetItemRectMax();
        const float inset = std::min(theme.metrics.insetRounding * 0.65f, (max.x - min.x) * 0.25f);
        ImGui::GetWindowDrawList()->AddLine(
            ImVec2(min.x + inset, max.y + 0.5f),
            ImVec2(max.x - inset, max.y + 0.5f),
            ToU32(theme.palette.separatorLight),
            1.0f
        );

        ImGui::PopStyleVar(2);
        ImGui::PopStyleColor(2);
    }

    bool BeginFloatingToolbar(const char* strId,
                              const ImVec2& screenPos,
                              const ImVec2& size,
                              const ImVec2& padding)
    {
        const auto& theme = GetTheme();
        const auto& p = theme.palette;
        const auto& m = theme.metrics;

        // Soft drop shadow drawn on parent viewport draw list before the child window composites on top
        const ImVec2 maxPos(screenPos.x + size.x, screenPos.y + size.y);
        DrawSoftShadow(ImGui::GetWindowDrawList(), screenPos, maxPos, m.floatingRounding, 5.0f, 3.0f, 1.35f);

        ImGui::SetCursorScreenPos(screenPos);
        ImGui::PushStyleColor(ImGuiCol_ChildBg, p.bgFloating);
        ImGui::PushStyleColor(ImGuiCol_Border, p.borderSubtle);
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, m.floatingRounding);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, padding);

        const bool open = ImGui::BeginChild(
            strId,
            size,
            ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding,
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse
        );

        if (open) {
            ImDrawList* dl = ImGui::GetWindowDrawList();
            const ImVec2 winMin = ImGui::GetWindowPos();
            const ImVec2 winMax(winMin.x + ImGui::GetWindowSize().x, winMin.y + ImGui::GetWindowSize().y);
            DrawTopHighlight(dl, winMin, winMax, m.floatingRounding, ToU32(p.highlightTop));
        }

        return open;
    }

    void EndFloatingToolbar() {
        ImGui::EndChild();
        ImGui::PopStyleVar(2);
        ImGui::PopStyleColor(2);
    }

    bool DrawWorkspaceTab(const char* label, bool isSelected, float heightArg) {
        const auto& theme = GetTheme();
        const auto& p = theme.palette;

        ScopedFont font(isSelected ? theme.fonts.semiBold : theme.fonts.medium);

        const ImVec2 textSize = ImGui::CalcTextSize(label);
        const float padX = 14.0f;
        const float barHeight = ImGui::GetWindowHeight();
        const float pillHeight = (heightArg > 0.0f) ? heightArg : std::max(ImGui::GetFrameHeight(), barHeight - 14.0f);
        const float width = textSize.x + padX * 2.0f;
        const float offsetY = std::max(0.0f, (barHeight - pillHeight) * 0.5f);

        const ImVec2 rowMin = ImGui::GetCursorScreenPos();
        const ImVec2 min(rowMin.x, rowMin.y + offsetY);
        const ImVec2 max(rowMin.x + width, min.y + pillHeight);

        ImGui::PushID(label);
        const bool clicked = ImGui::InvisibleButton("##WsTab", ImVec2(width, barHeight));
        const bool hovered = ImGui::IsItemHovered();
        const bool active = ImGui::IsItemActive();
        ImGui::PopID();

        ImDrawList* dl = ImGui::GetWindowDrawList();
        const float rounding = 4.5f;

        if (isSelected) {
            DrawSoftShadow(dl, min, max, rounding, 2.0f, 1.0f, 0.75f);
            DrawBeveledPanel(
                dl,
                min,
                max,
                ToU32(p.bgHeaderTop),
                ToU32(p.bgSurface),
                ToU32(p.borderControl),
                rounding,
                ImDrawFlags_RoundCornersAll,
                true
            );
            // Crisp bottom accent indicator bar
            const float indicatorInset = 8.0f;
            dl->AddRectFilled(
                ImVec2(min.x + indicatorInset, max.y - 2.5f),
                ImVec2(max.x - indicatorInset, max.y - 0.5f),
                ToU32(p.accentHover),
                1.0f
            );
        } else if (hovered || active) {
            dl->AddRectFilled(
                min,
                max,
                ToU32(active ? p.bgControlActive : p.bgControl),
                rounding
            );
            dl->AddRect(min, max, ToU32(p.borderSubtle), rounding, 0, 1.0f);
        }

        const ImU32 textCol = isSelected
            ? ToU32(p.textPrimary)
            : (hovered ? ToU32(p.textPrimary) : ToU32(p.textSecondary));

        const ImVec2 textPos(
            min.x + (width - textSize.x) * 0.5f,
            min.y + (pillHeight - textSize.y) * 0.5f
        );
        dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), textPos, textCol, label);

        return clicked;
    }

    void DrawSectionHeader(const char* title) {
        const auto& theme = GetTheme();
        const auto& p = theme.palette;

        ImGui::Spacing();
        {
            ScopedFont font(theme.fonts.semiBold);
            ImGui::TextColored(p.textSecondary, "%s", title);
        }

        const ImVec2 min = ImGui::GetCursorScreenPos();
        const float availX = ImGui::GetContentRegionAvail().x;
        DrawEtchedSeparator(ImGui::GetWindowDrawList(), min.x, min.x + availX, min.y + 1.0f);
        ImGui::Dummy(ImVec2(0.0f, 4.0f));
    }

}
