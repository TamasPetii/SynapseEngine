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

#include "TreeRowWidget.h"
#include "Editor/Manager/EditorIcons.h"
#include "Editor/Style/EditorTheme.h"
#include "Editor/Style/DrawPrimitives.h"
#include <imgui_internal.h>
#include <algorithm>
#include <cmath>

namespace Syn::UI {

    TreeRowResult DrawTreeRow(const TreeRowDesc& desc) {
        TreeRowResult result{};

        const auto& theme = GetTheme();
        const auto& p = theme.palette;

        ImGui::PushID(static_cast<int>(desc.id));
        ImGui::PushID(static_cast<int>(desc.id >> 32));

        const float availW = std::max(1.0f, ImGui::GetContentRegionAvail().x);
        const float h = desc.rowHeight;
        const ImVec2 min = ImGui::GetCursorScreenPos();
        const ImVec2 max(min.x + availW, min.y + h);

        ImDrawList* dl = ImGui::GetWindowDrawList();

        // Geometry layout
        constexpr float kLeftPad = 6.0f;
        constexpr float kIndentStep = 18.0f;
        constexpr float kChevronSlotW = 18.0f;
        constexpr float kActionBtnW = 24.0f;
        constexpr float kActionGap = 2.0f;
        constexpr float kRightPad = 6.0f;
        constexpr float kRounding = 5.0f;

        const int actionCount = (desc.showLockToggle ? 1 : 0) + (desc.showVisibilityToggle ? 1 : 0);
        const float actionsTotalW = actionCount > 0
            ? (actionCount * kActionBtnW + std::max(0, actionCount - 1) * kActionGap + kRightPad)
            : kRightPad;

        const float chevronX = min.x + kLeftPad + desc.depth * kIndentStep;
        const float actionsStartX = max.x - actionsTotalW;

        // Check hover across full row rect cleanly (for subtle action reveal)
        const ImVec2 mousePos = ImGui::GetMousePos();
        const bool windowHovered = ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);
        const bool rowHovered = windowHovered
            && mousePos.x >= min.x && mousePos.x <= max.x
            && mousePos.y >= min.y && mousePos.y <= max.y;
        result.hovered = rowHovered;

        // 1. Draw rounded pill row background
        if (desc.isSelected) {
            const ImVec4 topCol = rowHovered ? WithAlpha(p.accent, 0.30f) : WithAlpha(p.accent, 0.22f);
            const ImVec4 botCol = rowHovered ? WithAlpha(p.accentActive, 0.24f) : WithAlpha(p.accentActive, 0.16f);
            DrawVerticalGradientRounded(dl, min, max, ToU32(topCol), ToU32(botCol), kRounding);
            dl->AddRect(min, max, ToU32(WithAlpha(p.accentBorder, 0.55f)), kRounding, 0, 1.0f);

            // Crisp left steel-blue accent bar
            dl->AddRectFilled(
                ImVec2(min.x + 1.0f, min.y + 4.0f),
                ImVec2(min.x + 3.5f, max.y - 4.0f),
                ToU32(p.accentHover),
                1.5f
            );
        } else if (rowHovered) {
            dl->AddRectFilled(min, max, ToU32(p.bgSurfaceHover), kRounding);
            dl->AddRect(min, max, ToU32(p.borderSubtle), kRounding, 0, 1.0f);
        }

        // 2. Unified continuous rounded L-branch hierarchy guides matching Settings & Profiler
        if (desc.depth > 0) {
            const ImU32 guideCol = WithAlphaU32(p.textMuted, 0.42f);
            const float topY = min.y - 2.0f;
            const float botY = max.y + 2.0f;
            const float cy = min.y + h * 0.5f;

            for (int d = 0; d < desc.depth - 1; ++d) {
                if ((desc.ancestorContinueMask & (1u << d)) != 0u) {
                    const float gx = std::floor(min.x + kLeftPad + d * kIndentStep + kChevronSlotW * 0.5f) + 0.5f;
                    dl->AddLine(ImVec2(gx, topY), ImVec2(gx, botY), guideCol, 1.0f);
                }
            }

            const float bx = min.x + kLeftPad + (desc.depth - 1) * kIndentStep + kChevronSlotW * 0.5f;
            const float branchW = desc.hasChildren ? 7.0f : (kIndentStep - 2.0f);
            DrawTreeBranchLine(dl, bx, topY, botY, cy, branchW, guideCol, !desc.isLastSibling, 3.0f);
        }

        // 3. Interactive hit areas (chevron, action buttons, main row body)
        ImGui::SetCursorScreenPos(min);
        ImGui::SetNextItemAllowOverlap();

        const float mainClickEndX = std::max(min.x + 1.0f, actionsStartX - 2.0f);
        const bool rowClicked = ImGui::InvisibleButton("##RowHit", ImVec2(mainClickEndX - min.x, h));
        const bool rowDoubleClicked = ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left);

        if (desc.onDragDropSource) {
            if (ImGui::BeginDragDropSource()) {
                desc.onDragDropSource();
                ImGui::EndDragDropSource();
            }
        }

        if (desc.onDragDropTarget) {
            if (ImGui::BeginDragDropTarget()) {
                desc.onDragDropTarget();
                ImGui::EndDragDropTarget();
            }
        }

        if (desc.onContextMenu) {
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));
            ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 8.0f);
            ImGui::PushStyleColor(ImGuiCol_PopupBg, p.bgPopup);
            ImGui::PushStyleColor(ImGuiCol_Border, p.borderControl);
            if (ImGui::BeginPopupContextItem("##RowCtx")) {
                desc.onContextMenu();
                ImGui::EndPopup();
            }
            ImGui::PopStyleColor(2);
            ImGui::PopStyleVar(2);
        }

        // Chevron button (only for nodes with children)
        bool chevronClicked = false;
        bool chevronHovered = false;
        if (desc.hasChildren && chevronX + kChevronSlotW < actionsStartX) {
            ImGui::SetCursorScreenPos(ImVec2(chevronX, min.y));
            if (ImGui::InvisibleButton("##Expand", ImVec2(kChevronSlotW, h))) {
                chevronClicked = true;
            }
            chevronHovered = ImGui::IsItemHovered();

            const float cx = std::floor(chevronX + kChevronSlotW * 0.5f) + 0.5f;
            const float cy = std::floor(min.y + h * 0.5f) + 0.5f;
            const ImU32 chevCol = ToU32((chevronHovered || desc.isSelected) ? p.textPrimary : p.textMuted);

            if (desc.isExpanded) {
                const ImVec2 pts[3] = {
                    ImVec2(cx - 3.5f, cy - 1.5f),
                    ImVec2(cx,        cy + 2.2f),
                    ImVec2(cx + 3.5f, cy - 1.5f)
                };
                dl->AddPolyline(pts, 3, chevCol, ImDrawFlags_None, 1.5f);
            } else {
                const ImVec2 pts[3] = {
                    ImVec2(cx - 1.5f, cy - 3.5f),
                    ImVec2(cx + 2.2f, cy),
                    ImVec2(cx - 1.5f, cy + 3.5f)
                };
                dl->AddPolyline(pts, 3, chevCol, ImDrawFlags_None, 1.5f);
            }
        }

        if (chevronClicked) {
            result.toggleExpand = true;
        } else if (rowClicked) {
            result.clicked = true;
        }
        if (rowDoubleClicked && !chevronHovered) {
            result.doubleClicked = true;
            if (desc.hasChildren) {
                result.toggleExpand = true;
            }
        }

        // 4. Icon + Clipped Label (strictly clipped before right-side action buttons)
        float contentX = chevronX + kChevronSlotW + 4.0f;
        const float textClipMaxX = actionsStartX - 8.0f;

        if (textClipMaxX > contentX + 4.0f) {
            dl->PushClipRect(ImVec2(contentX, min.y), ImVec2(textClipMaxX, max.y), true);

            if (desc.icon && desc.icon[0] != '\0') {
                constexpr float kIconSlotW = 18.0f;
                const ImVec2 iconSize = ImGui::CalcTextSize(desc.icon);
                const ImVec4 iconCol = !desc.isVisible
                    ? WithAlpha(p.textMuted, 0.55f)
                    : (desc.iconColor ? *desc.iconColor : (desc.isSelected ? p.accentText : p.textSecondary));

                ImVec2 iconPos(
                    contentX + (kIconSlotW - iconSize.x) * 0.5f,
                    min.y + (h - iconSize.y) * 0.5f
                );

                // Center icon by its exact visible ink bounds so it aligns dead-center with the label
                unsigned int codepoint = 0;
                const int bytes = ImTextCharFromUtf8(&codepoint, desc.icon, nullptr);
                if (bytes > 0 && desc.icon[bytes] == '\0' && codepoint != 0) {
                    if (ImFontBaked* baked = ImGui::GetFontBaked()) {
                        if (const ImFontGlyph* glyph = baked->FindGlyphNoFallback(static_cast<ImWchar>(codepoint))) {
                            const float gx = (glyph->X0 + glyph->X1) * 0.5f;
                            const float gy = (glyph->Y0 + glyph->Y1) * 0.5f;
                            iconPos.x = std::floor(contentX + kIconSlotW * 0.5f - gx);
                            iconPos.y = std::floor(min.y + h * 0.5f - gy);
                        }
                    }
                }

                dl->AddText(
                    ImGui::GetFont(),
                    ImGui::GetFontSize(),
                    iconPos,
                    ToU32(iconCol),
                    desc.icon
                );
                contentX += kIconSlotW + 6.0f;
            }

            {
                ScopedFont labelFont(desc.isSelected ? theme.fonts.medium : theme.fonts.regular);
                const ImVec2 textSize = ImGui::CalcTextSize(desc.label);
                const ImVec4 textCol = !desc.isVisible
                    ? p.textMuted
                    : (desc.isSelected ? p.textPrimary : (rowHovered ? p.textPrimary : ImVec4(0.865f, 0.850f, 0.830f, 1.0f)));
                dl->AddText(
                    ImGui::GetFont(),
                    ImGui::GetFontSize(),
                    ImVec2(contentX, min.y + (h - textSize.y) * 0.5f),
                    ToU32(textCol),
                    desc.label
                );
            }

            dl->PopClipRect();
        }

        // 5. Right-aligned Action Icons (Lock + Visibility)
        float actionX = actionsStartX;

        if (desc.showLockToggle) {
            const ImVec2 btnMin(actionX, min.y + 2.0f);
            const ImVec2 btnMax(actionX + kActionBtnW, max.y - 2.0f);
            ImGui::SetCursorScreenPos(ImVec2(actionX, min.y));
            if (ImGui::InvisibleButton("##LockBtn", ImVec2(kActionBtnW, h))) {
                result.toggleLock = true;
            }
            const bool btnHovered = ImGui::IsItemHovered();

            if (desc.isLocked || rowHovered || btnHovered) {
                if (btnHovered) {
                    dl->AddRectFilled(btnMin, btnMax, ToU32(p.bgControlHover), 4.0f);
                }
                const char* lockIcon = desc.isLocked ? SYN_ICON_LOCK : SYN_ICON_LOCK_OPEN;
                const ImVec2 iconSize = ImGui::CalcTextSize(lockIcon);
                const ImVec4 lockCol = desc.isLocked
                    ? p.warning
                    : (btnHovered ? p.textPrimary : WithAlpha(p.textMuted, 0.70f));
                dl->AddText(
                    ImGui::GetFont(),
                    ImGui::GetFontSize() - 1.5f,
                    ImVec2(actionX + (kActionBtnW - iconSize.x) * 0.5f, min.y + (h - iconSize.y) * 0.5f + 0.5f),
                    ToU32(lockCol),
                    lockIcon
                );
            }

            if (btnHovered) {
                ImGui::SetTooltip(desc.isLocked ? "Unlock Selection" : "Lock Selection");
            }

            actionX += kActionBtnW + kActionGap;
        }

        if (desc.showVisibilityToggle) {
            const ImVec2 btnMin(actionX, min.y + 2.0f);
            const ImVec2 btnMax(actionX + kActionBtnW, max.y - 2.0f);
            ImGui::SetCursorScreenPos(ImVec2(actionX, min.y));
            if (ImGui::InvisibleButton("##VisBtn", ImVec2(kActionBtnW, h))) {
                result.toggleVisibility = true;
            }
            const bool btnHovered = ImGui::IsItemHovered();

            if (btnHovered) {
                dl->AddRectFilled(btnMin, btnMax, ToU32(p.bgControlHover), 4.0f);
            }

            const char* eyeIcon = desc.isVisible ? SYN_ICON_EYE : SYN_ICON_EYE_SLASH;
            const ImVec2 iconSize = ImGui::CalcTextSize(eyeIcon);
            const ImVec4 eyeCol = !desc.isVisible
                ? WithAlpha(p.error, 0.85f)
                : (btnHovered ? p.textPrimary : (rowHovered ? p.textSecondary : WithAlpha(p.textMuted, 0.65f)));

            dl->AddText(
                ImGui::GetFont(),
                ImGui::GetFontSize() - 1.5f,
                ImVec2(actionX + (kActionBtnW - iconSize.x) * 0.5f, min.y + (h - iconSize.y) * 0.5f + 0.5f),
                ToU32(eyeCol),
                eyeIcon
            );

            if (btnHovered) {
                ImGui::SetTooltip(desc.isVisible ? "Hide Entity" : "Show Entity");
            }
        }

        // Submit exact row bounds so scrollbars and ImGuiListClipper compute exact height
        ImGui::SetCursorScreenPos(min);
        ImGui::Dummy(ImVec2(availW, h));

        ImGui::PopID();
        ImGui::PopID();

        return result;
    }

}
