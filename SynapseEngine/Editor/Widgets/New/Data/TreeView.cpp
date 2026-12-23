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

#include "TreeView.h"
#include "Editor/Style/DrawPrimitives.h"
#include "Editor/Style/EditorTheme.h"
#include "Editor/Widgets/New/Containers/Popup.h"
#include "Editor/Widgets/New/Core/UiContext.h"
#include "Editor/Widgets/New/Core/UiDrawHelpers.h"
#include "Editor/Widgets/New/Core/UiModifiers.h"
#include "Editor/Localization/Generated/Keys.h"
#include <algorithm>
#include <cmath>

namespace Syn::UI
{
    TreeRowActionResult TreeRowWidget::operator()(const TreeRowProps& props) {
        TreeRowActionResult result{};
        if (GetContext().Search().IsDryRun()) return result;

        const auto& theme = GetTheme();
        const auto& p = theme.palette;

        ImGui::PushID(static_cast<int>(props.id & 0xFFFFFFFFULL));
        ImGui::PushID(static_cast<int>(props.id >> 32));

        const float availW = std::max(1.0f, ImGui::GetContentRegionAvail().x);
        const float h = props.rowHeight;
        const ImVec2 min = ImGui::GetCursorScreenPos();
        const ImVec2 max(min.x + availW, min.y + h);
        ImDrawList* dl = ImGui::GetWindowDrawList();

        constexpr float leftPad = 6.0f;
        constexpr float indentStep = 18.0f;
        constexpr float chevronSlotW = 18.0f;
        constexpr float actionBtnW = 24.0f;
        constexpr float actionGap = 2.0f;
        constexpr float rightPad = 6.0f;
        constexpr float rounding = 5.0f;

        const int actionCount = (props.showLockToggle ? 1 : 0) + (props.showVisibilityToggle ? 1 : 0);
        const float actionsTotalW = actionCount > 0
            ? (static_cast<float>(actionCount) * actionBtnW + static_cast<float>(std::max(0, actionCount - 1)) * actionGap + rightPad)
            : rightPad;

        const float chevronX = min.x + leftPad + static_cast<float>(props.depth) * indentStep;
        const float actionsStartX = max.x - actionsTotalW;

        const ImVec2 mousePos = ImGui::GetMousePos();
        const bool rowHovered = ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem)
            && mousePos.x >= min.x && mousePos.x <= max.x && mousePos.y >= min.y && mousePos.y <= max.y;
        result.hovered = rowHovered;

        if (props.selected) {
            const ImVec4 topCol = rowHovered ? WithAlpha(p.accent, 0.30f) : WithAlpha(p.accent, 0.22f);
            const ImVec4 botCol = rowHovered ? WithAlpha(p.accentActive, 0.24f) : WithAlpha(p.accentActive, 0.16f);
            DrawVerticalGradientRounded(dl, min, max, ToU32(topCol), ToU32(botCol), rounding);
            dl->AddRect(min, max, ToU32(WithAlpha(p.accentBorder, 0.55f)), rounding, 0, 1.0f);
            dl->AddRectFilled(ImVec2(min.x + 1.0f, min.y + 4.0f), ImVec2(min.x + 3.5f, max.y - 4.0f), ToU32(p.accentHover), 1.5f);
        } else if (rowHovered) {
            dl->AddRectFilled(min, max, ToU32(p.bgSurfaceHover), rounding);
            dl->AddRect(min, max, ToU32(p.borderSubtle), rounding, 0, 1.0f);
        }

        if (props.depth > 0) {
            const ImU32 guideCol = WithAlphaU32(p.textMuted, 0.42f);
            const float topY = min.y - 2.0f;
            const float botY = max.y + 2.0f;
            const float cy = min.y + h * 0.5f;

            for (int d = 0; d < props.depth - 1 && d < 32; ++d) {
                if ((props.ancestorContinueMask & (1u << d)) == 0u) continue;
                const float gx = std::floor(min.x + leftPad + static_cast<float>(d) * indentStep + chevronSlotW * 0.5f) + 0.5f;
                dl->AddLine(ImVec2(gx, topY), ImVec2(gx, botY), guideCol, 1.0f);
            }

            const float bx = min.x + leftPad + static_cast<float>(props.depth - 1) * indentStep + chevronSlotW * 0.5f;
            const float branchW = props.hasChildren ? 7.0f : (indentStep - 2.0f);
            DrawTreeBranchLine(dl, bx, topY, botY, cy, branchW, guideCol, !props.isLastSibling, 3.0f);
        }

        ImGui::SetCursorScreenPos(min);
        ImGui::SetNextItemAllowOverlap();

        const float mainClickEndX = std::max(min.x + 1.0f, actionsStartX - 2.0f);
        const bool rowClicked = ImGui::InvisibleButton("##RowHit", ImVec2(mainClickEndX - min.x, h));
        const bool rowDoubleClicked = ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left);

        if (props.onDragDropSource && ImGui::BeginDragDropSource()) {
            props.onDragDropSource();
            ImGui::EndDragDropSource();
        }

        if (props.onDragDropTarget && ImGui::BeginDragDropTarget()) {
            props.onDragDropTarget();
            ImGui::EndDragDropTarget();
        }

        if (props.onContextMenu) ContextMenu({ .id = "##RowCtx" }, props.onContextMenu);

        bool chevronClicked = false;
        bool chevronHovered = false;
        if (props.hasChildren && chevronX + chevronSlotW < actionsStartX) {
            ImGui::SetCursorScreenPos(ImVec2(chevronX, min.y));
            if (ImGui::InvisibleButton("##Expand", ImVec2(chevronSlotW, h))) chevronClicked = true;
            chevronHovered = ImGui::IsItemHovered();

            const ImU32 chevCol = ToU32((chevronHovered || props.selected) ? p.textPrimary : p.textMuted);
            DrawChevron(dl, chevronX + chevronSlotW * 0.5f, min.y + h * 0.5f, props.expanded, chevCol);
        }

        if (chevronClicked) result.toggleExpand = true;
        else if (rowClicked) result.clicked = true;

        if (rowDoubleClicked && !chevronHovered) {
            result.doubleClicked = true;
            if (props.hasChildren) result.toggleExpand = true;
        }

        float contentX = chevronX + chevronSlotW + 4.0f;
        const float textClipMaxX = actionsStartX - 8.0f;

        if (textClipMaxX > contentX + 4.0f) {
            dl->PushClipRect(ImVec2(contentX, min.y), ImVec2(textClipMaxX, max.y), true);

            if (props.icon && props.icon[0] != '\0') {
                constexpr float iconSlotW = 18.0f;
                const ImVec4 iconCol = !props.visible
                    ? WithAlpha(p.textMuted, 0.55f)
                    : props.iconColor.value_or(props.selected ? p.accentText : p.textSecondary);

                DrawCenteredGlyph(dl, ImVec2(contentX, min.y), ImVec2(contentX + iconSlotW, max.y), props.icon, ToU32(iconCol));
                contentX += iconSlotW + 6.0f;
            }

            {
                const std::string_view labelText = props.label.Resolve();
                ScopedFont labelFont(props.selected ? theme.fonts.medium : theme.fonts.regular);
                const ImVec2 textSize = ImGui::CalcTextSize(labelText.data(), labelText.data() + labelText.size());
                const ImVec4 textCol = !props.visible
                    ? p.textMuted
                    : (props.selected || rowHovered ? p.textPrimary : ImVec4(0.865f, 0.850f, 0.830f, 1.0f));

                dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), ImVec2(contentX, min.y + (h - textSize.y) * 0.5f), ToU32(textCol), labelText.data(), labelText.data() + labelText.size());
            }

            dl->PopClipRect();
        }

        float actionX = actionsStartX;

        if (props.showLockToggle) {
            ImGui::SetCursorScreenPos(ImVec2(actionX, min.y));
            if (ImGui::InvisibleButton("##LockBtn", ImVec2(actionBtnW, h))) result.toggleLock = true;
            const bool btnHovered = ImGui::IsItemHovered();

            if (props.locked || rowHovered || btnHovered) {
                if (btnHovered) dl->AddRectFilled(ImVec2(actionX, min.y + 2.0f), ImVec2(actionX + actionBtnW, max.y - 2.0f), ToU32(p.bgControlHover), 4.0f);
                const ImVec4 lockCol = props.locked ? p.warning : (btnHovered ? p.textPrimary : WithAlpha(p.textMuted, 0.70f));
                DrawCenteredGlyph(dl, ImVec2(actionX, min.y), ImVec2(actionX + actionBtnW, max.y), props.locked ? Icon::Lock : Icon::LockOpen, ToU32(lockCol), ImGui::GetFontSize() - 1.5f);
            }

            ShowItemTooltip(props.locked ? keys.common.unlock_selection : keys.common.lock_selection);
            actionX += actionBtnW + actionGap;
        }

        if (props.showVisibilityToggle) {
            ImGui::SetCursorScreenPos(ImVec2(actionX, min.y));
            if (ImGui::InvisibleButton("##VisBtn", ImVec2(actionBtnW, h))) result.toggleVisibility = true;
            const bool btnHovered = ImGui::IsItemHovered();

            if (btnHovered) dl->AddRectFilled(ImVec2(actionX, min.y + 2.0f), ImVec2(actionX + actionBtnW, max.y - 2.0f), ToU32(p.bgControlHover), 4.0f);

            const ImVec4 eyeCol = !props.visible
                ? WithAlpha(p.error, 0.85f)
                : (btnHovered ? p.textPrimary : (rowHovered ? p.textSecondary : WithAlpha(p.textMuted, 0.65f)));

            DrawCenteredGlyph(dl, ImVec2(actionX, min.y), ImVec2(actionX + actionBtnW, max.y), props.visible ? Icon::Eye : Icon::EyeSlash, ToU32(eyeCol), ImGui::GetFontSize() - 1.5f);
            ShowItemTooltip(props.visible ? keys.common.hide_item : keys.common.show_item);
        }

        ImGui::SetCursorScreenPos(min);
        ImGui::Dummy(ImVec2(availW, h));

        ImGui::PopID();
        ImGui::PopID();

        if (result.hovered && props.onHover) props.onHover();
        if (result.toggleExpand && props.onToggleExpand) props.onToggleExpand();
        if (result.toggleLock && props.onToggleLock) props.onToggleLock();
        if (result.toggleVisibility && props.onToggleVisibility) props.onToggleVisibility();
        if (result.doubleClicked && props.onDoubleClick) props.onDoubleClick();
        else if (result.clicked && props.onClick) props.onClick();

        return result;
    }
}
