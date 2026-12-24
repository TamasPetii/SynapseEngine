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

#include "Titlebar.h"
#include "Editor/Widgets/Core/UiModifiers.h"
#include "Editor/Widgets/Style/DrawPrimitives.h"
#include "Editor/Widgets/Style/EditorTheme.h"
#include <algorithm>
#include <cmath>
#include <string>

namespace Syn::UI
{
    enum class TitlebarWindowButtonKind {
        Minimize,
        Maximize,
        Close
    };

    static std::string BuildWorkspaceLabel(const TitlebarWorkspaceItem& item) {
        const std::string_view text = item.label.Resolve();
        std::string out;
        out.reserve(text.size() + 12);
        if (item.icon && item.icon[0] != '\0') {
            out.append(item.icon);
            if (!text.empty()) out.push_back(' ');
        }
        out.append(text);
        return out;
    }

    static bool DrawWorkspaceTab(std::string_view stableId, std::string_view displayLabel, bool isSelected, float heightArg) {
        const auto& theme = GetTheme();
        const auto& p = theme.palette;

        ScopedFont font(isSelected ? theme.fonts.semiBold : theme.fonts.medium);

        const ImVec2 textSize = ImGui::CalcTextSize(displayLabel.data(), displayLabel.data() + displayLabel.size());
        constexpr float padX = 14.0f;
        const float barHeight = ImGui::GetWindowHeight();
        const float pillHeight = (heightArg > 0.0f) ? heightArg : std::max(ImGui::GetFrameHeight(), barHeight - 14.0f);
        const float width = textSize.x + padX * 2.0f;
        const float offsetY = std::max(0.0f, (barHeight - pillHeight) * 0.5f);

        const ImVec2 rowMin = ImGui::GetCursorScreenPos();
        const ImVec2 min(rowMin.x, rowMin.y + offsetY);
        const ImVec2 max(rowMin.x + width, min.y + pillHeight);

        if (!stableId.empty()) ImGui::PushID(stableId.data(), stableId.data() + stableId.size());
        else ImGui::PushID(displayLabel.data(), displayLabel.data() + displayLabel.size());
        const bool clicked = ImGui::InvisibleButton("##WsTab", ImVec2(width, barHeight));
        const bool hovered = ImGui::IsItemHovered();
        const bool active = ImGui::IsItemActive();
        ImGui::PopID();

        ImDrawList* dl = ImGui::GetWindowDrawList();
        constexpr float rounding = 4.5f;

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
            constexpr float indicatorInset = 8.0f;
            dl->AddRectFilled(
                ImVec2(min.x + indicatorInset, max.y - 2.5f),
                ImVec2(max.x - indicatorInset, max.y - 0.5f),
                ToU32(p.accentHover),
                1.0f
            );
        } else if (hovered || active) {
            dl->AddRectFilled(min, max, ToU32(active ? p.bgControlActive : p.bgControl), rounding);
            dl->AddRect(min, max, ToU32(p.borderSubtle), rounding, 0, 1.0f);
        }

        const ImU32 textCol = isSelected
            ? ToU32(p.textPrimary)
            : (hovered ? ToU32(p.textPrimary) : ToU32(p.textSecondary));

        const ImVec2 textPos(min.x + (width - textSize.x) * 0.5f, min.y + (pillHeight - textSize.y) * 0.5f);
        dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), textPos, textCol, displayLabel.data(), displayLabel.data() + displayLabel.size());

        return clicked;
    }

    static bool DrawWindowControlButton(const char* id, TitlebarWindowButtonKind kind, bool isMaximized, float width, float height) {
        const auto& p = GetTheme().palette;
        const ImVec2 min = ImGui::GetCursorScreenPos();
        const ImVec2 max(min.x + width, min.y + height);

        const bool clicked = ImGui::InvisibleButton(id, ImVec2(width, height));
        const bool hovered = ImGui::IsItemHovered();
        const bool active = ImGui::IsItemActive();

        ImDrawList* dl = ImGui::GetWindowDrawList();

        if (hovered || active) {
            ImU32 bgCol = 0;
            if (kind == TitlebarWindowButtonKind::Close) {
                bgCol = active ? IM_COL32(165, 32, 26, 255) : IM_COL32(198, 43, 32, 255);
            } else {
                bgCol = ToU32(active ? p.bgControlActive : p.bgControlHover);
            }
            dl->AddRectFilled(min, max, bgCol);
        }

        const ImU32 iconCol = (kind == TitlebarWindowButtonKind::Close && hovered)
            ? IM_COL32(255, 255, 255, 255)
            : ToU32(hovered ? p.textPrimary : p.textSecondary);

        const float cx = std::floor(min.x + width * 0.5f) + 0.5f;
        const float cy = std::floor(min.y + height * 0.5f) + 0.5f;

        if (kind == TitlebarWindowButtonKind::Minimize) {
            dl->AddLine(ImVec2(cx - 5.5f, cy), ImVec2(cx + 5.5f, cy), iconCol, 1.25f);
        } else if (kind == TitlebarWindowButtonKind::Maximize) {
            if (isMaximized) {
                dl->AddRect(ImVec2(cx - 5.0f, cy - 3.0f), ImVec2(cx + 3.0f, cy + 5.0f), iconCol, 1.0f, 0, 1.2f);
                dl->AddLine(ImVec2(cx - 3.0f, cy - 5.0f), ImVec2(cx + 5.0f, cy - 5.0f), iconCol, 1.2f);
                dl->AddLine(ImVec2(cx + 5.0f, cy - 5.0f), ImVec2(cx + 5.0f, cy + 3.0f), iconCol, 1.2f);
            } else {
                dl->AddRect(ImVec2(cx - 5.0f, cy - 5.0f), ImVec2(cx + 5.0f, cy + 5.0f), iconCol, 1.0f, 0, 1.2f);
            }
        } else {
            constexpr float r = 4.8f;
            dl->AddLine(ImVec2(cx - r, cy - r), ImVec2(cx + r, cy + r), iconCol, 1.35f);
            dl->AddLine(ImVec2(cx + r, cy - r), ImVec2(cx - r, cy + r), iconCol, 1.35f);
        }

        return clicked;
    }

    static bool DrawCompactLogoMenuButton(
        const char* id,
        ImTextureID logoTexture,
        bool popupOpen,
        float barHeight,
        ImVec2& outPillMin,
        ImVec2& outPillMax
    ) {
        const auto& p = GetTheme().palette;
        constexpr float btnWidth = 52.0f;
        constexpr float pillHeight = 32.0f;
        constexpr float logoSize = 21.0f;

        const ImVec2 rowMin = ImGui::GetCursorScreenPos();
        const float offsetY = std::max(0.0f, (barHeight - pillHeight) * 0.5f);
        outPillMin = ImVec2(rowMin.x, rowMin.y + offsetY);
        outPillMax = ImVec2(rowMin.x + btnWidth, outPillMin.y + pillHeight);

        const bool clicked = ImGui::InvisibleButton(id, ImVec2(btnWidth, barHeight));
        const bool hovered = ImGui::IsItemHovered();
        const bool active = ImGui::IsItemActive();

        ImDrawList* dl = ImGui::GetWindowDrawList();
        constexpr float rounding = 7.0f;

        if (popupOpen || hovered || active) {
            const ImVec4 topCol = (popupOpen || active) ? p.bgHeaderTop : p.bgControlHover;
            const ImVec4 botCol = (popupOpen || active) ? p.bgSurface : p.bgControl;
            const ImVec4 borderCol = popupOpen ? p.borderControl : p.borderSubtle;
            DrawBeveledPanel(dl, outPillMin, outPillMax, ToU32(topCol), ToU32(botCol), ToU32(borderCol), rounding, ImDrawFlags_RoundCornersAll, !active);
        } else {
            dl->AddRectFilled(outPillMin, outPillMax, ToU32(p.bgSurface), rounding);
            dl->AddRect(outPillMin, outPillMax, ToU32(p.borderSubtle), rounding, 0, 1.0f);
        }

        const float logoX = outPillMin.x + 8.0f;
        const float logoY = outPillMin.y + (pillHeight - logoSize) * 0.5f;
        if (logoTexture) {
            dl->AddImage(logoTexture, ImVec2(logoX, logoY), ImVec2(logoX + logoSize, logoY + logoSize));
        } else {
            dl->AddCircleFilled(ImVec2(logoX + logoSize * 0.5f, logoY + logoSize * 0.5f), 5.0f, ToU32(p.accent), 12);
        }

        const float chevCx = outPillMax.x - 13.0f;
        const float chevCy = outPillMin.y + pillHeight * 0.5f + 0.5f;
        const ImVec2 chevPts[3] = {
            ImVec2(chevCx - 3.5f, chevCy - 1.8f),
            ImVec2(chevCx,        chevCy + 2.0f),
            ImVec2(chevCx + 3.5f, chevCy - 1.8f)
        };
        const ImU32 chevCol = ToU32((popupOpen || hovered) ? p.textPrimary : p.textSecondary);
        dl->AddPolyline(chevPts, 3, chevCol, ImDrawFlags_None, 1.45f);

        return clicked;
    }

    static bool DrawVerticalDotsButton(
        const char* id,
        bool popupOpen,
        const UiText& tooltip,
        float barHeight,
        float pillHeight,
        ImVec2& outPillMin,
        ImVec2& outPillMax
    ) {
        const auto& p = GetTheme().palette;
        constexpr float btnWidth = 28.0f;

        const ImVec2 rowMin = ImGui::GetCursorScreenPos();
        const float offsetY = std::max(0.0f, (barHeight - pillHeight) * 0.5f);
        outPillMin = ImVec2(rowMin.x, rowMin.y + offsetY);
        outPillMax = ImVec2(rowMin.x + btnWidth, outPillMin.y + pillHeight);

        const bool clicked = ImGui::InvisibleButton(id, ImVec2(btnWidth, barHeight));
        const bool hovered = ImGui::IsItemHovered();
        const bool active = ImGui::IsItemActive();

        ImDrawList* dl = ImGui::GetWindowDrawList();
        constexpr float rounding = 4.5f;

        if (popupOpen || hovered || active) {
            const ImU32 bgCol = ToU32((popupOpen || active) ? p.bgHeaderTop : p.bgControl);
            dl->AddRectFilled(outPillMin, outPillMax, bgCol, rounding);
            dl->AddRect(outPillMin, outPillMax, ToU32(popupOpen ? p.borderControl : p.borderSubtle), rounding, 0, 1.0f);
        }

        const ImU32 dotCol = ToU32((popupOpen || hovered) ? p.textPrimary : p.textSecondary);
        const float cx = std::floor(outPillMin.x + btnWidth * 0.5f) + 0.5f;
        const float cy = std::floor(outPillMin.y + pillHeight * 0.5f) + 0.5f;
        constexpr float dotR = 1.65f;
        constexpr float dotStep = 5.0f;

        dl->AddCircleFilled(ImVec2(cx, cy - dotStep), dotR, dotCol, 10);
        dl->AddCircleFilled(ImVec2(cx, cy),           dotR, dotCol, 10);
        dl->AddCircleFilled(ImVec2(cx, cy + dotStep), dotR, dotCol, 10);

        if (!popupOpen) ShowItemTooltip(tooltip);

        return clicked;
    }

    bool TitlebarHitTestState::IsDragArea(int clientX, int clientY) const {
        if (anyPopupOpen) return false;
        if (clientY < 0 || static_cast<float>(clientY) >= barHeight) return false;

        const float x = static_cast<float>(clientX);
        const float y = static_cast<float>(clientY);
        for (const auto& rect : interactiveRects) {
            if (x >= rect.x && x <= rect.z && y >= rect.y && y <= rect.w) return false;
        }
        return true;
    }

    float TitlebarWidget::operator()(const TitlebarProps& props, TitlebarHitTestState& outHitTest) {
        const auto& theme = GetTheme();
        const auto& p = theme.palette;

        ImGuiViewport* viewport = ImGui::GetMainViewport();
        const float height = props.height;
        const float width = viewport->Size.x;

        outHitTest.barHeight = height;
        outHitTest.interactiveRects.clear();
        outHitTest.anyPopupOpen = ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel);

        auto recordInteractive = [&](const ImVec2& screenMin, const ImVec2& screenMax) {
            outHitTest.interactiveRects.emplace_back(
                screenMin.x - viewport->Pos.x,
                screenMin.y - viewport->Pos.y,
                screenMax.x - viewport->Pos.x,
                screenMax.y - viewport->Pos.y
            );
        };

        constexpr float tabPadX = 14.0f;
        constexpr float tabGap = 3.0f;
        constexpr float tabHeight = 30.0f;
        constexpr float trackPadX = 5.0f;
        constexpr float overflowBtnW = 28.0f;

        std::vector<std::string> resolvedLabels;
        resolvedLabels.reserve(props.workspaces.size());

        float allTabsContentW = 0.0f;
        for (size_t i = 0; i < props.workspaces.size(); ++i) {
            const auto& ws = props.workspaces[i];
            std::string lbl = BuildWorkspaceLabel(ws);
            ScopedFont font(ws.selected ? theme.fonts.semiBold : theme.fonts.medium);
            allTabsContentW += ImGui::CalcTextSize(lbl.c_str(), lbl.c_str() + lbl.size()).x + tabPadX * 2.0f;
            if (i > 0) allTabsContentW += tabGap;
            resolvedLabels.push_back(std::move(lbl));
        }
        const float fullWorkspaceTrackW = props.workspaces.empty() ? 0.0f : (allTabsContentW + trackPadX * 2.0f);

        constexpr float leftPad = 12.0f;
        constexpr float logoSize = 24.0f;
        constexpr float btnWidth = 46.0f;
        constexpr float controlsWidth = btnWidth * 3.0f;

        float brandTextW = 0.0f;
        const bool hasPrimary = !props.brandPrimary.empty();
        const bool hasSub = !props.brandSecondary.empty();
        if (hasPrimary) {
            ScopedFont brandFont(theme.fonts.semiBold, 19.5f);
            brandTextW += ImGui::CalcTextSize(props.brandPrimary.data(), props.brandPrimary.data() + props.brandPrimary.size()).x;
        }
        if (hasSub) {
            ScopedFont subFont(theme.fonts.medium, 12.5f);
            brandTextW += 6.0f + ImGui::CalcTextSize(props.brandSecondary.data(), props.brandSecondary.data() + props.brandSecondary.size()).x;
        }
        const float fullBrandW = (props.logoTexture ? (logoSize + 10.0f) : 0.0f) + brandTextW + 24.0f;
        const float inlineMenusW = props.onDrawMenus ? outHitTest.measuredInlineMenusWidth : 0.0f;

        const float usableBarW = std::max(0.0f, width - leftPad - controlsWidth - 16.0f);
        const float neededFullW = fullBrandW + inlineMenusW + (fullWorkspaceTrackW > 0.0f ? (24.0f + fullWorkspaceTrackW) : 0.0f);

        const bool useCompactMenus = props.onDrawMenus && (usableBarW < neededFullW);
        const bool showBrandWithCompact = useCompactMenus && hasPrimary;

        ImGui::SetNextWindowPos(viewport->Pos);
        ImGui::SetNextWindowSize(ImVec2(width, height));
        ImGui::SetNextWindowViewport(viewport->ID);

        const ImGuiWindowFlags flags =
            ImGuiWindowFlags_NoDocking |
            ImGuiWindowFlags_NoTitleBar |
            ImGuiWindowFlags_NoCollapse |
            ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoScrollbar |
            ImGuiWindowFlags_NoScrollWithMouse |
            ImGuiWindowFlags_NoSavedSettings |
            ImGuiWindowFlags_NoBringToFrontOnFocus |
            ImGuiWindowFlags_NoNavFocus |
            ImGuiWindowFlags_MenuBar;

        const float fontSize = ImGui::GetFontSize();
        const float menuBarPadY = std::max(4.0f, (height - fontSize) * 0.5f);

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(10.0f, menuBarPadY));
        ImGui::PushStyleColor(ImGuiCol_WindowBg, p.bgDeepest);
        ImGui::PushStyleColor(ImGuiCol_MenuBarBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));

        if (ImGui::Begin("##SynapseUnifiedTitlebar", nullptr, flags)) {
            ImDrawList* dl = ImGui::GetWindowDrawList();
            const ImVec2 winMin = ImGui::GetWindowPos();
            const ImVec2 winMax(winMin.x + width, winMin.y + height);

            DrawVerticalGradientRounded(dl, winMin, winMax, ToU32(p.bgWindow), ToU32(p.bgDeepest), 0.0f);
            DrawEtchedSeparator(dl, winMin.x, winMax.x, winMax.y - 1.5f);

            if (ImGui::BeginMenuBar()) {
                float leftSectionEndX = winMin.x + leftPad;
                ImVec2 appMenuBtnMin(0, 0);
                ImVec2 appMenuBtnMax(0, 0);

                if (useCompactMenus) {
                    ImGui::SetCursorScreenPos(ImVec2(leftSectionEndX, winMin.y));
                    const bool appMenuOpen = ImGui::IsPopupOpen("##TitlebarAppMenuPopup");
                    if (DrawCompactLogoMenuButton("##TitlebarAppMenuBtn", props.logoTexture, appMenuOpen, height, appMenuBtnMin, appMenuBtnMax)) {
                        ImGui::OpenPopup("##TitlebarAppMenuPopup");
                    }
                    recordInteractive(appMenuBtnMin, appMenuBtnMax);
                    leftSectionEndX = appMenuBtnMax.x + 10.0f;

                    if (showBrandWithCompact && hasPrimary) {
                        ScopedFont brandFont(theme.fonts.semiBold, 19.0f);
                        const ImVec2 primarySize = ImGui::CalcTextSize(props.brandPrimary.data(), props.brandPrimary.data() + props.brandPrimary.size());
                        const float primaryY = winMin.y + (height - primarySize.y) * 0.5f - 0.5f;
                        dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), ImVec2(leftSectionEndX, primaryY), ToU32(p.textPrimary), props.brandPrimary.data(), props.brandPrimary.data() + props.brandPrimary.size());
                        leftSectionEndX += primarySize.x + 12.0f;
                    }

                    ImGui::SetNextWindowPos(ImVec2(appMenuBtnMin.x, appMenuBtnMax.y + 4.0f), ImGuiCond_Always);
                    ImGui::SetNextWindowSizeConstraints(ImVec2(180.0f, 0.0f), ImVec2(320.0f, 520.0f));
                    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));
                    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8.0f, 5.0f));
                    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(10.0f, 6.0f));
                    ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, theme.metrics.popupRounding);
                    ImGui::PushStyleColor(ImGuiCol_PopupBg, p.bgPopup);
                    ImGui::PushStyleColor(ImGuiCol_Border, p.borderControl);

                    if (ImGui::BeginPopup("##TitlebarAppMenuPopup")) {
                        if (hasPrimary) {
                            ScopedFont headerFont(theme.fonts.semiBold, 14.0f);
                            ImGui::PushStyleColor(ImGuiCol_Text, p.textMuted);
                            ImGui::TextUnformatted(props.brandPrimary.data(), props.brandPrimary.data() + props.brandPrimary.size());
                            ImGui::PopStyleColor();
                            ImGui::Spacing();
                            ImGui::Separator();
                            ImGui::Spacing();
                        }
                        if (props.onDrawMenus) props.onDrawMenus();
                        ImGui::EndPopup();
                    }

                    ImGui::PopStyleColor(2);
                    ImGui::PopStyleVar(4);
                } else {
                    float brandX = winMin.x + leftPad;
                    if (props.logoTexture) {
                        const float logoY = winMin.y + (height - logoSize) * 0.5f;
                        dl->AddImage(props.logoTexture, ImVec2(brandX, logoY), ImVec2(brandX + logoSize, logoY + logoSize));
                        brandX += logoSize + 10.0f;
                    }

                    if (hasPrimary) {
                        ScopedFont brandFont(theme.fonts.semiBold, 19.5f);
                        const ImVec2 primarySize = ImGui::CalcTextSize(props.brandPrimary.data(), props.brandPrimary.data() + props.brandPrimary.size());
                        const float primaryY = winMin.y + (height - primarySize.y) * 0.5f - 0.5f;
                        dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), ImVec2(brandX, primaryY), ToU32(p.textPrimary), props.brandPrimary.data(), props.brandPrimary.data() + props.brandPrimary.size());
                        brandX += primarySize.x + (hasSub ? 6.0f : 14.0f);
                    }

                    if (hasSub) {
                        ScopedFont subFont(theme.fonts.medium, 12.5f);
                        const ImVec2 subSize = ImGui::CalcTextSize(props.brandSecondary.data(), props.brandSecondary.data() + props.brandSecondary.size());
                        const float subY = winMin.y + (height - subSize.y) * 0.5f + 2.0f;
                        dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), ImVec2(brandX, subY), ToU32(p.accentText), props.brandSecondary.data(), props.brandSecondary.data() + props.brandSecondary.size());
                        brandX += subSize.x + 14.0f;
                    }

                    dl->AddLine(ImVec2(brandX, winMin.y + 11.0f), ImVec2(brandX, winMax.y - 11.0f), ToU32(p.borderSubtle), 1.0f);
                    brandX += 10.0f;

                    ImGui::SetCursorScreenPos(ImVec2(brandX, winMin.y));
                    const float menusStartX = ImGui::GetCursorScreenPos().x;
                    if (props.onDrawMenus) {
                        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));
                        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(10.0f, 6.0f));
                        ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, theme.metrics.popupRounding);
                        ImGui::PushStyleColor(ImGuiCol_PopupBg, p.bgPopup);
                        ImGui::PushStyleColor(ImGuiCol_Border, p.borderControl);

                        props.onDrawMenus();

                        ImGui::PopStyleColor(2);
                        ImGui::PopStyleVar(3);
                    }
                    const float menusEndX = ImGui::GetCursorScreenPos().x;
                    if (menusEndX > menusStartX + 1.0f) {
                        outHitTest.measuredInlineMenusWidth = menusEndX - menusStartX;
                        recordInteractive(ImVec2(menusStartX, winMin.y), ImVec2(menusEndX, winMax.y));
                    }
                    leftSectionEndX = menusEndX;
                }

                const float controlsStartX = winMax.x - controlsWidth;

                if (!props.workspaces.empty()) {
                    const float minAllowedX = leftSectionEndX + 14.0f;
                    const float maxTrackRightX = controlsStartX - 14.0f;
                    const float availTrackW = maxTrackRightX - minAllowedX;

                    if (availTrackW >= (overflowBtnW + trackPadX * 2.0f)) {
                        const bool collapseAllWorkspaces = (fullWorkspaceTrackW > availTrackW);
                        const float actualTrackW = collapseAllWorkspaces ? (overflowBtnW + trackPadX * 2.0f) : fullWorkspaceTrackW;

                        const float centeredX = winMin.x + (width - actualTrackW) * 0.5f;
                        const float maxLeftX = maxTrackRightX - actualTrackW;
                        const float stripX = collapseAllWorkspaces
                            ? maxLeftX
                            : ((maxLeftX >= minAllowedX) ? std::clamp(centeredX, minAllowedX, maxLeftX) : minAllowedX);

                        const ImVec2 trackMin(stripX, winMin.y + 5.0f);
                        const ImVec2 trackMax(stripX + actualTrackW, winMax.y - 5.0f);

                        DrawInsetWell(dl, trackMin, trackMax, ToU32(p.bgInset), ToU32(p.borderDark), 6.0f);

                        ImGui::SetCursorScreenPos(ImVec2(trackMin.x + trackPadX, winMin.y));
                        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(tabGap, 0.0f));
                        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8.0f, 5.0f));

                        if (!collapseAllWorkspaces) {
                            for (size_t i = 0; i < props.workspaces.size(); ++i) {
                                const auto& ws = props.workspaces[i];
                                if (DrawWorkspaceTab(ws.label.StableId(), resolvedLabels[i], ws.selected, tabHeight)) {
                                    if (props.onSelectWorkspace) props.onSelectWorkspace(i);
                                }
                            }
                        } else {
                            ImVec2 overflowMin(0, 0), overflowMax(0, 0);
                            const bool overflowOpen = ImGui::IsPopupOpen("##TitlebarWorkspaceOverflow");
                            if (DrawVerticalDotsButton("##WsOverflowBtn", overflowOpen, props.overflowTooltip, height, tabHeight, overflowMin, overflowMax)) {
                                ImGui::OpenPopup("##TitlebarWorkspaceOverflow");
                            }

                            ImGui::SetNextWindowPos(ImVec2(overflowMax.x, overflowMax.y + 6.0f), ImGuiCond_Always, ImVec2(1.0f, 0.0f));
                            ImGui::SetNextWindowSizeConstraints(ImVec2(180.0f, 0.0f), ImVec2(260.0f, 400.0f));
                            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));
                            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8.0f, 5.0f));
                            ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, theme.metrics.popupRounding);
                            ImGui::PushStyleColor(ImGuiCol_PopupBg, p.bgPopup);
                            ImGui::PushStyleColor(ImGuiCol_Border, p.borderControl);

                            if (ImGui::BeginPopup("##TitlebarWorkspaceOverflow")) {
                                const std::string_view hdr = props.overflowTitle.Resolve();
                                if (!hdr.empty()) {
                                    ScopedFont headerFont(theme.fonts.semiBold, 13.5f);
                                    ImGui::PushStyleColor(ImGuiCol_Text, p.textMuted);
                                    ImGui::TextUnformatted(hdr.data(), hdr.data() + hdr.size());
                                    ImGui::PopStyleColor();
                                    ImGui::Spacing();
                                    ImGui::Separator();
                                    ImGui::Spacing();
                                }

                                for (size_t i = 0; i < props.workspaces.size(); ++i) {
                                    ImGui::PushID(static_cast<int>(i));
                                    if (ImGui::Selectable(resolvedLabels[i].c_str(), props.workspaces[i].selected, 0, ImVec2(0.0f, 26.0f))) {
                                        if (props.onSelectWorkspace) props.onSelectWorkspace(i);
                                    }
                                    ImGui::PopID();
                                }
                                ImGui::EndPopup();
                            }

                            ImGui::PopStyleColor(2);
                            ImGui::PopStyleVar(3);
                        }

                        ImGui::PopStyleVar(2);
                        recordInteractive(trackMin, trackMax);
                    }
                }

                ImGui::SetCursorScreenPos(ImVec2(controlsStartX, winMin.y));
                ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));

                if (DrawWindowControlButton("##WinMinimize", TitlebarWindowButtonKind::Minimize, props.isMaximized, btnWidth, height)) {
                    if (props.onMinimize) props.onMinimize();
                }
                if (DrawWindowControlButton("##WinMaximize", TitlebarWindowButtonKind::Maximize, props.isMaximized, btnWidth, height)) {
                    if (props.onToggleMaximize) props.onToggleMaximize();
                }
                if (DrawWindowControlButton("##WinClose", TitlebarWindowButtonKind::Close, props.isMaximized, btnWidth, height)) {
                    if (props.onClose) props.onClose();
                }

                ImGui::PopStyleVar();
                recordInteractive(ImVec2(controlsStartX, winMin.y), ImVec2(winMax.x, winMax.y));

                ImGui::EndMenuBar();
            }
        }
        ImGui::End();

        ImGui::PopStyleColor(2);
        ImGui::PopStyleVar(4);

        return height;
    }
}
