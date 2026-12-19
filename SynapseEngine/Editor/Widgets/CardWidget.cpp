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

#include "CardWidget.h"
#include "Editor/Manager/EditorIcons.h"
#include "Editor/Style/EditorTheme.h"
#include "Editor/Style/DrawPrimitives.h"
#include <algorithm>
#include <string>

namespace Syn::UI {

    namespace {
        CardExpandCommand s_activeExpandCommand = CardExpandCommand::None;
    }

    ScopedCardExpandCommand::ScopedCardExpandCommand(CardExpandCommand cmd)
        : _previous(s_activeExpandCommand) {
        s_activeExpandCommand = cmd;
    }

    ScopedCardExpandCommand::~ScopedCardExpandCommand() {
        s_activeExpandCommand = _previous;
    }

    bool BeginCard(const char* label, const char* icon, bool& isOpen) {
        if (s_activeExpandCommand == CardExpandCommand::ExpandAll) {
            isOpen = true;
        } else if (s_activeExpandCommand == CardExpandCommand::CollapseAll) {
            isOpen = false;
        }

        const auto& theme = GetTheme();
        const auto& p = theme.palette;
        const auto& m = theme.metrics;

        const float headerHeight = m.cardHeaderHeight;
        const float rounding = m.cardRounding;

        // Keep ImGui's ChildBg transparent and draw the card's opaque surface directly
        // into the child draw list. This prevents ImGui's render_decorations_in_parent
        // optimization from placing Card #2+ backgrounds into the parent draw list behind
        // their own drop shadows while leaving Card #1 in its child draw list.
        ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, rounding);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, m.cardPadding);

        ImGuiChildFlags childFlags = ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding;
        if (isOpen) {
            childFlags |= ImGuiChildFlags_AutoResizeY;
        }

        const float childHeight = isOpen ? 0.0f : headerHeight;
        const std::string childId = std::string("##Card_") + label;

        ImGui::BeginChild(childId.c_str(), ImVec2(0.0f, childHeight), childFlags, ImGuiWindowFlags_NoScrollbar);

        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 winMin = ImGui::GetWindowPos();
        const ImVec2 winSize = ImGui::GetWindowSize();
        const float winWidth = std::max(1.0f, winSize.x);
        const ImVec2 winMax(winMin.x + winWidth, winMin.y + std::max(headerHeight, winSize.y));

        // Uniform opaque obsidian card body inside the child draw list (always above parent's drop shadow)
        dl->AddRectFilled(winMin, winMax, ToU32(p.bgSurface), rounding);

        const ImVec2 headerMin(winMin.x + 1.0f, winMin.y + 1.0f);
        const ImVec2 headerMax(winMin.x + winWidth - 1.0f, winMin.y + headerHeight);

        // Full-width clickable header hit area
        ImGui::SetCursorScreenPos(winMin);
        const std::string btnId = std::string("##CardHeader_") + label;
        if (ImGui::InvisibleButton(btnId.c_str(), ImVec2(winWidth, headerHeight))) {
            isOpen = !isOpen;
        }

        const bool headerHovered = ImGui::IsItemHovered();
        const bool headerActive = ImGui::IsItemActive();

        // Qt-style beveled vertical gradient header bar
        const ImVec4 gradTop = headerActive ? p.bgControlActive : (headerHovered ? p.bgHeaderHoverTop : p.bgHeaderTop);
        const ImVec4 gradBot = headerActive ? p.bgSurface : (headerHovered ? p.bgHeaderHoverBot : p.bgHeaderBot);
        const ImDrawFlags cornerFlags = isOpen ? ImDrawFlags_RoundCornersTop : ImDrawFlags_RoundCornersAll;

        DrawVerticalGradientRounded(
            dl,
            headerMin,
            headerMax,
            ToU32(gradTop),
            ToU32(gradBot),
            std::max(0.0f, rounding - 1.0f),
            cornerFlags
        );

        // Subtle 1px Qt specular top edge
        DrawTopHighlight(dl, headerMin, headerMax, rounding, ToU32(p.highlightTop));

        // Subtle etched divider below header when expanded
        if (isOpen) {
            DrawEtchedSeparator(dl, headerMin.x, headerMax.x, headerMax.y);
        }

        // Header icon, SemiBold title, and right-aligned chevron
        const float textH = ImGui::GetTextLineHeight();
        const float textY = winMin.y + (headerHeight - textH) * 0.5f;
        float cursorX = winMin.x + m.cardPadding.x;

        if (icon && icon[0] != '\0') {
            const ImU32 iconCol = headerHovered ? ToU32(p.textPrimary) : ToU32(p.textSecondary);
            dl->AddText(ImVec2(cursorX, textY), iconCol, icon);
            cursorX += ImGui::CalcTextSize(icon).x + 8.0f;
        }

        {
            ScopedFont semiBold(theme.fonts.semiBold);
            const ImVec2 titleSize = ImGui::CalcTextSize(label);
            const float titleY = winMin.y + (headerHeight - titleSize.y) * 0.5f;
            dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), ImVec2(cursorX, titleY), ToU32(p.textPrimary), label);
        }

        const char* chevron = isOpen ? SYN_ICON_CHEVRON_UP : SYN_ICON_CHEVRON_DOWN;
        const ImVec2 chevronSize = ImGui::CalcTextSize(chevron);
        const float chevronX = winMin.x + winWidth - m.cardPadding.x - chevronSize.x;
        const float chevronY = winMin.y + (headerHeight - chevronSize.y) * 0.5f;
        dl->AddText(
            ImVec2(chevronX, chevronY),
            ToU32(headerHovered ? p.textPrimary : p.textMuted),
            chevron
        );

        if (isOpen) {
            ImGui::SetCursorScreenPos(ImVec2(winMin.x + m.cardPadding.x, winMin.y + headerHeight + 8.0f));
        }

        return isOpen;
    }

    void EndCard() {
        const auto& theme = GetTheme();
        const auto& p = theme.palette;
        const auto& m = theme.metrics;

        // Crisp 1px outer card border drawn cleanly on the child draw list
        {
            ImDrawList* childDl = ImGui::GetWindowDrawList();
            const ImVec2 childMin = ImGui::GetWindowPos();
            const ImVec2 childSize = ImGui::GetWindowSize();
            const ImVec2 childMax(childMin.x + childSize.x, childMin.y + childSize.y);
            childDl->AddRect(childMin, childMax, ToU32(p.borderDark), m.cardRounding, 0, 1.0f);
        }

        ImGui::EndChild();

        // Soft drop shadow drawn on parent draw list (guaranteed strictly beneath every card)
        const ImVec2 min = ImGui::GetItemRectMin();
        const ImVec2 max = ImGui::GetItemRectMax();
        DrawSoftShadow(ImGui::GetWindowDrawList(), min, max, m.cardRounding, m.shadowSpread, m.shadowOffsetY, 1.25f);

        ImGui::PopStyleVar(2);
        ImGui::PopStyleColor(2);
        ImGui::Dummy(ImVec2(0.0f, 4.0f));
    }

}
