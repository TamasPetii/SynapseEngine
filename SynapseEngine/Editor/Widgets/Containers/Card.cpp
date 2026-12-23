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

#include "Card.h"
#include "Editor/Widgets/Style/DrawPrimitives.h"
#include "Editor/Widgets/Style/EditorTheme.h"
#include "Editor/Widgets/Core/UiContext.h"
#include <algorithm>
#include <imgui.h>
#include <string>

namespace Syn::UI
{
    bool CardWidget::operator()(const CardProps& props, UiAction body) {
        auto& ctx = GetContext();
        auto& search = ctx.Search();
        const UiSearchFilter* filter = props.filterBySearch ? search.Current() : nullptr;
        const bool searchActive = (filter && filter->IsActive());

        if (search.IsDryRun()) {
            if (searchActive && filter->Matches(props.title.Resolve())) search.RecordMatch();
            if (body) body();
            return true;
        }

        bool forceExpanded = false;
        if (searchActive) {
            const bool titleMatches = filter->Matches(props.title.Resolve());
            int childMatches = 0;

            if (!titleMatches) {
                search.BeginDryRun();
                if (body) body();
                childMatches = search.EndDryRun();
            }

            if (!titleMatches && childMatches == 0) return false;
            forceExpanded = true;

            if (titleMatches) {
                const bool isOpen = Begin(props, forceExpanded);
                if (isOpen && body) {
                    search.Push(nullptr);
                    body();
                    search.Pop();
                }
                End();
                return isOpen;
            }
        }

        const bool isOpen = Begin(props, forceExpanded);
        if (isOpen && body) body();
        End();
        return isOpen;
    }

    bool CardWidget::Begin(const CardProps& props, bool forceExpanded) {
        auto& ctx = GetContext();
        const std::string_view stableId = !props.id.empty() ? props.id : props.title.StableId();
        bool& isOpen = props.open ? *props.open : ctx.State().CardOpen(stableId, props.defaultOpen);

        if (!props.collapsible) {
            isOpen = true;
        } else {
            const ExpandCommand cmd = ctx.CurrentExpandCommand();
            if (cmd == ExpandCommand::ExpandAll) isOpen = true;
            else if (cmd == ExpandCommand::CollapseAll) isOpen = false;
        }

        const bool effectiveOpen = isOpen || forceExpanded;
        const auto& theme = GetTheme();
        const auto& p = theme.palette;
        const auto& m = theme.metrics;

        const float headerHeight = m.cardHeaderHeight;
        const float rounding = m.cardRounding;

        const float parentBottomY = ImGui::GetWindowPos().y + ImGui::GetWindowContentRegionMax().y;
        ctx.PushCardBottomY(parentBottomY);

        ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, rounding);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, m.cardPadding);

        ImGuiChildFlags childFlags = ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding;
        if (effectiveOpen) childFlags |= ImGuiChildFlags_AutoResizeY;

        std::string childId("##Card_");
        childId.append(stableId);
        ImGui::BeginChild(childId.c_str(), ImVec2(0.0f, effectiveOpen ? 0.0f : headerHeight), childFlags, ImGuiWindowFlags_NoScrollbar);

        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 winMin = ImGui::GetWindowPos();
        const ImVec2 winSize = ImGui::GetWindowSize();
        const float winWidth = std::max(1.0f, winSize.x);
        const ImVec2 winMax(winMin.x + winWidth, winMin.y + std::max(headerHeight, winSize.y));

        dl->AddRectFilled(winMin, winMax, ToU32(p.bgSurface), rounding);

        const ImVec2 headerMin(winMin.x + 1.0f, winMin.y + 1.0f);
        const ImVec2 headerMax(winMin.x + winWidth - 1.0f, winMin.y + headerHeight);

        ImGui::SetCursorScreenPos(winMin);
        std::string btnId("##CardHeader_");
        btnId.append(stableId);
        if (ImGui::InvisibleButton(btnId.c_str(), ImVec2(winWidth, headerHeight)) && props.collapsible) isOpen = !isOpen;

        const bool headerHovered = props.collapsible && ImGui::IsItemHovered();
        const bool headerActive = props.collapsible && ImGui::IsItemActive();

        const ImVec4 gradTop = headerActive ? p.bgControlActive : (headerHovered ? p.bgHeaderHoverTop : p.bgHeaderTop);
        const ImVec4 gradBot = headerActive ? p.bgSurface : (headerHovered ? p.bgHeaderHoverBot : p.bgHeaderBot);
        const ImDrawFlags cornerFlags = effectiveOpen ? ImDrawFlags_RoundCornersTop : ImDrawFlags_RoundCornersAll;

        DrawVerticalGradientRounded(dl, headerMin, headerMax, ToU32(gradTop), ToU32(gradBot), std::max(0.0f, rounding - 1.0f), cornerFlags);
        DrawTopHighlight(dl, headerMin, headerMax, rounding, ToU32(p.highlightTop));
        if (effectiveOpen) DrawEtchedSeparator(dl, headerMin.x, headerMax.x, headerMax.y);

        const float textY = winMin.y + (headerHeight - ImGui::GetTextLineHeight()) * 0.5f;
        float cursorX = winMin.x + m.cardPadding.x;

        if (props.icon && props.icon[0] != '\0') {
            dl->AddText(ImVec2(cursorX, textY), ToU32(headerHovered ? p.textPrimary : p.textSecondary), props.icon);
            cursorX += ImGui::CalcTextSize(props.icon).x + 8.0f;
        }

        const std::string_view resolvedTitle = props.title.Resolve();
        if (!resolvedTitle.empty()) {
            ScopedFont semiBold(theme.fonts.semiBold);
            const ImVec2 titleSize = ImGui::CalcTextSize(resolvedTitle.data(), resolvedTitle.data() + resolvedTitle.size());
            const float titleY = winMin.y + (headerHeight - titleSize.y) * 0.5f;
            dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), ImVec2(cursorX, titleY), ToU32(p.textPrimary), resolvedTitle.data(), resolvedTitle.data() + resolvedTitle.size());
        }

        if (props.collapsible) {
            const char* chevron = effectiveOpen ? Icon::ChevronUp : Icon::ChevronDown;
            const ImVec2 chevronSize = ImGui::CalcTextSize(chevron);
            const float chevronX = winMin.x + winWidth - m.cardPadding.x - chevronSize.x;
            const float chevronY = winMin.y + (headerHeight - chevronSize.y) * 0.5f;
            dl->AddText(ImVec2(chevronX, chevronY), ToU32(headerHovered ? p.textPrimary : p.textMuted), chevron);
        }

        if (effectiveOpen) ImGui::SetCursorScreenPos(ImVec2(winMin.x + m.cardPadding.x, winMin.y + headerHeight + 8.0f));

        return effectiveOpen;
    }

    void CardWidget::End() {
        const auto& theme = GetTheme();
        const auto& p = theme.palette;
        const auto& m = theme.metrics;

        {
            ImDrawList* childDl = ImGui::GetWindowDrawList();
            const ImVec2 childMin = ImGui::GetWindowPos();
            const ImVec2 childSize = ImGui::GetWindowSize();
            childDl->AddRect(childMin, ImVec2(childMin.x + childSize.x, childMin.y + childSize.y), ToU32(p.borderDark), m.cardRounding, 0, 1.0f);
        }

        ImGui::EndChild();
        GetContext().PopCardBottomY();

        DrawSoftShadow(ImGui::GetWindowDrawList(), ImGui::GetItemRectMin(), ImGui::GetItemRectMax(), m.cardRounding, m.shadowSpread, m.shadowOffsetY, 1.25f);

        ImGui::PopStyleVar(2);
        ImGui::PopStyleColor(2);
        ImGui::Dummy(ImVec2(0.0f, 4.0f));
    }
}
