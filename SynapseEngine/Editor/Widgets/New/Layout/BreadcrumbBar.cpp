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

#include "BreadcrumbBar.h"
#include "Editor/Style/DrawPrimitives.h"
#include "Editor/Style/EditorTheme.h"
#include "Editor/Widgets/New/Containers/Popup.h"
#include "Editor/Widgets/New/Core/UiContext.h"
#include "Editor/Widgets/New/Core/UiDrawHelpers.h"
#include "Editor/Widgets/New/Core/UiModifiers.h"
#include <algorithm>
#include <cmath>
#include <imgui.h>
#include <string>
#include <vector>

namespace Syn::UI
{
    void BreadcrumbBarWidget::operator()(const BreadcrumbBarProps& props) {
        if (GetContext().Search().IsDryRun()) return;

        const auto& theme = GetTheme();
        const auto& p = theme.palette;
        const float barH = ImGui::GetFrameHeight();
        const float maxWidth = std::max(64.0f, props.width > 0.0f ? props.width : ImGui::GetContentRegionAvail().x);

        const ImVec2 wellMin = ImGui::GetCursorScreenPos();
        const ImVec2 wellMax(wellMin.x + maxWidth, wellMin.y + barH);
        DrawInsetWell(ImGui::GetWindowDrawList(), wellMin, wellMax, ToU32(p.bgInset), ToU32(p.borderDark), theme.metrics.controlRounding);

        std::string childId("##BreadCrumbsWell_");
        childId.append(props.id.empty() ? "default" : props.id);
        ImGui::BeginChild(childId.c_str(), ImVec2(maxWidth, barH), ImGuiChildFlags_None, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

        if (!props.items.empty()) {
            constexpr float padX = 6.0f;
            constexpr float segPadX = 6.0f;
            constexpr float chevSlotW = 14.0f;
            constexpr float iconSlotW = 18.0f;
            constexpr float iconGap = 5.0f;

            const float ellipsisBtnW = ImGui::CalcTextSize(Icon::EllipsisH).x + segPadX * 2.0f;

            std::vector<float> segWidths(props.items.size(), 0.0f);
            for (size_t i = 0; i < props.items.size(); ++i) {
                const bool hasIcon = (props.items[i].icon && props.items[i].icon[0] != '\0');
                const float iconW = hasIcon ? (iconSlotW + iconGap) : 0.0f;
                const std::string_view text = props.items[i].label.Resolve();
                segWidths[i] = iconW + ImGui::CalcTextSize(text.data(), text.data() + text.size()).x + segPadX * 2.0f;
            }

            const float innerMaxW = std::max(32.0f, maxWidth - padX * 2.0f);
            size_t firstVisible = 0;
            float totalW = 0.0f;
            for (size_t i = 0; i < props.items.size(); ++i) totalW += segWidths[i] + (i > 0 ? chevSlotW : 0.0f);

            bool hasOverflow = false;
            if (totalW > innerMaxW && props.items.size() > 1) {
                hasOverflow = true;
                float usedW = ellipsisBtnW + chevSlotW;
                firstVisible = props.items.size() - 1;
                usedW += segWidths[firstVisible];

                while (firstVisible > 0) {
                    const size_t candidate = firstVisible - 1;
                    const float needed = segWidths[candidate] + chevSlotW;
                    if (usedW + needed <= innerMaxW) {
                        usedW += needed;
                        firstVisible = candidate;
                    } else {
                        break;
                    }
                }

                if (firstVisible == 0) hasOverflow = false;
            }

            ImDrawList* childDl = ImGui::GetWindowDrawList();

            auto drawChevron = [&](float slotW) {
                const ImVec2 pos = ImGui::GetCursorScreenPos();
                ImGui::Dummy(ImVec2(slotW, barH));
                const float cx = std::floor(pos.x + slotW * 0.5f) + 0.5f;
                const float cy = std::floor(pos.y + barH * 0.5f) + 0.5f;
                const ImVec2 pts[3] = {
                    ImVec2(cx - 2.0f, cy - 3.5f),
                    ImVec2(cx + 2.0f, cy),
                    ImVec2(cx - 2.0f, cy + 3.5f)
                };
                childDl->AddPolyline(pts, 3, ToU32(p.textMuted), ImDrawFlags_None, 1.4f);
            };

            auto drawSegmentPill = [&](const char* btnId, std::string_view text, const char* icon, bool isLast, float width) -> bool {
                const ImVec2 min = ImGui::GetCursorScreenPos();
                const ImVec2 max(min.x + width, min.y + barH);
                const bool clicked = ImGui::InvisibleButton(btnId, ImVec2(width, barH));
                const bool hovered = ImGui::IsItemHovered();
                const bool held = ImGui::IsItemActive();

                if (held || hovered) {
                    childDl->AddRectFilled(ImVec2(min.x, min.y + 2.0f), ImVec2(max.x, max.y - 2.0f), ToU32(held ? p.bgControlActive : p.bgControlHover), 3.5f);
                }

                float curX = min.x + segPadX;
                const ImVec4 textCol = isLast ? p.textPrimary : (hovered ? p.textPrimary : p.textSecondary);

                if (icon && icon[0] != '\0') {
                    DrawCenteredGlyph(childDl, ImVec2(curX, min.y), ImVec2(curX + iconSlotW, max.y), icon, ToU32(textCol));
                    curX += iconSlotW + iconGap;
                }

                {
                    ScopedFont segFont((isLast && theme.fonts.medium) ? theme.fonts.medium : theme.fonts.regular);
                    const ImVec2 textSize = ImGui::CalcTextSize(text.data(), text.data() + text.size());
                    childDl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), ImVec2(std::floor(curX), std::floor(min.y + (barH - textSize.y) * 0.5f)), ToU32(textCol), text.data(), text.data() + text.size());
                }

                return clicked;
            };

            ImGui::SetCursorPos(ImVec2(padX, 0.0f));

            if (hasOverflow) {
                std::string overflowPopupId("BreadcrumbOverflow_");
                overflowPopupId.append(props.id);

                if (drawSegmentPill("##Overflow", Icon::EllipsisH, Icon::None, false, ellipsisBtnW)) OpenPopup(overflowPopupId);
                ShowItemTooltip(props.overflowTooltip);

                Popup({
                    .id      = overflowPopupId,
                    .padding = ImVec2(10.0f, 9.0f),
                }, [&] {
                    for (size_t i = 0; i < firstVisible; ++i) {
                        ImGui::PushID(static_cast<int>(i));
                        MenuItem({
                            .label   = props.items[i].label,
                            .icon    = Icon::Folder,
                            .onClick = [&] { if (props.onSelect) props.onSelect(i); },
                        });
                        ImGui::PopID();
                    }
                });

                ImGui::SameLine(0.0f, 0.0f);
                drawChevron(chevSlotW);
                ImGui::SameLine(0.0f, 0.0f);
            }

            for (size_t i = firstVisible; i < props.items.size(); ++i) {
                const bool isLast = (i + 1 == props.items.size());

                ImGui::PushID(static_cast<int>(i));
                if (drawSegmentPill("##Seg", props.items[i].label.Resolve(), props.items[i].icon, isLast, segWidths[i]) && !isLast) {
                    if (props.onSelect) props.onSelect(i);
                }
                ImGui::PopID();

                if (!isLast) {
                    ImGui::SameLine(0.0f, 0.0f);
                    drawChevron(chevSlotW);
                    ImGui::SameLine(0.0f, 0.0f);
                }
            }
        }

        ImGui::EndChild();
    }
}
