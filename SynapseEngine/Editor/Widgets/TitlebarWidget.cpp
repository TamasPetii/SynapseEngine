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

#include "TitlebarWidget.h"
#include "SurfaceWidgets.h"
#include "Editor/Style/EditorTheme.h"
#include "Editor/Style/DrawPrimitives.h"
#include <algorithm>
#include <cmath>

namespace Syn::UI {

    namespace {
        enum class WindowButtonKind {
            Minimize,
            Maximize,
            Close
        };

        bool DrawWindowControlButton(const char* id,
                                     WindowButtonKind kind,
                                     bool isMaximized,
                                     float width,
                                     float height)
        {
            const auto& p = GetTheme().palette;
            const ImVec2 min = ImGui::GetCursorScreenPos();
            const ImVec2 max(min.x + width, min.y + height);

            const bool clicked = ImGui::InvisibleButton(id, ImVec2(width, height));
            const bool hovered = ImGui::IsItemHovered();
            const bool active = ImGui::IsItemActive();

            ImDrawList* dl = ImGui::GetWindowDrawList();

            if (hovered || active) {
                ImU32 bgCol = 0;
                if (kind == WindowButtonKind::Close) {
                    bgCol = active ? IM_COL32(165, 32, 26, 255) : IM_COL32(198, 43, 32, 255);
                } else {
                    bgCol = ToU32(active ? p.bgControlActive : p.bgControlHover);
                }
                dl->AddRectFilled(min, max, bgCol);
            }

            const ImU32 iconCol = (kind == WindowButtonKind::Close && hovered)
                ? IM_COL32(255, 255, 255, 255)
                : ToU32(hovered ? p.textPrimary : p.textSecondary);

            const float cx = std::floor(min.x + width * 0.5f) + 0.5f;
            const float cy = std::floor(min.y + height * 0.5f) + 0.5f;

            if (kind == WindowButtonKind::Minimize) {
                dl->AddLine(ImVec2(cx - 5.5f, cy), ImVec2(cx + 5.5f, cy), iconCol, 1.25f);
            } else if (kind == WindowButtonKind::Maximize) {
                if (isMaximized) {
                    const ImVec2 frontMin(cx - 5.0f, cy - 3.0f);
                    const ImVec2 frontMax(cx + 3.0f, cy + 5.0f);
                    dl->AddRect(frontMin, frontMax, iconCol, 1.0f, 0, 1.2f);
                    dl->AddLine(ImVec2(cx - 3.0f, cy - 5.0f), ImVec2(cx + 5.0f, cy - 5.0f), iconCol, 1.2f);
                    dl->AddLine(ImVec2(cx + 5.0f, cy - 5.0f), ImVec2(cx + 5.0f, cy + 3.0f), iconCol, 1.2f);
                } else {
                    dl->AddRect(ImVec2(cx - 5.0f, cy - 5.0f), ImVec2(cx + 5.0f, cy + 5.0f), iconCol, 1.0f, 0, 1.2f);
                }
            } else {
                const float r = 4.8f;
                dl->AddLine(ImVec2(cx - r, cy - r), ImVec2(cx + r, cy + r), iconCol, 1.35f);
                dl->AddLine(ImVec2(cx + r, cy - r), ImVec2(cx - r, cy + r), iconCol, 1.35f);
            }

            return clicked;
        }

        // Antigravity-style clickable logo + chevron dropdown button for compact titlebar mode.
        bool DrawCompactLogoMenuButton(const char* id,
                                       ImTextureID logoTexture,
                                       bool popupOpen,
                                       float barHeight,
                                       ImVec2& outPillMin,
                                       ImVec2& outPillMax)
        {
            const auto& p = GetTheme().palette;
            constexpr float kBtnWidth = 52.0f;
            constexpr float kPillHeight = 32.0f;
            constexpr float kLogoSize = 21.0f;

            const ImVec2 rowMin = ImGui::GetCursorScreenPos();
            const float offsetY = std::max(0.0f, (barHeight - kPillHeight) * 0.5f);
            outPillMin = ImVec2(rowMin.x, rowMin.y + offsetY);
            outPillMax = ImVec2(rowMin.x + kBtnWidth, outPillMin.y + kPillHeight);

            const bool clicked = ImGui::InvisibleButton(id, ImVec2(kBtnWidth, barHeight));
            const bool hovered = ImGui::IsItemHovered();
            const bool active = ImGui::IsItemActive();

            ImDrawList* dl = ImGui::GetWindowDrawList();
            constexpr float kRounding = 7.0f;

            if (popupOpen || hovered || active) {
                const ImVec4 topCol = (popupOpen || active) ? p.bgHeaderTop : p.bgControlHover;
                const ImVec4 botCol = (popupOpen || active) ? p.bgSurface : p.bgControl;
                const ImVec4 borderCol = popupOpen ? p.borderControl : p.borderSubtle;
                DrawBeveledPanel(dl, outPillMin, outPillMax, ToU32(topCol), ToU32(botCol), ToU32(borderCol), kRounding, ImDrawFlags_RoundCornersAll, !active);
            } else {
                dl->AddRectFilled(outPillMin, outPillMax, ToU32(p.bgSurface), kRounding);
                dl->AddRect(outPillMin, outPillMax, ToU32(p.borderSubtle), kRounding, 0, 1.0f);
            }

            const float logoX = outPillMin.x + 8.0f;
            const float logoY = outPillMin.y + (kPillHeight - kLogoSize) * 0.5f;
            if (logoTexture) {
                dl->AddImage(logoTexture, ImVec2(logoX, logoY), ImVec2(logoX + kLogoSize, logoY + kLogoSize));
            } else {
                const float cx = logoX + kLogoSize * 0.5f;
                const float cy = logoY + kLogoSize * 0.5f;
                dl->AddCircleFilled(ImVec2(cx, cy), 5.0f, ToU32(p.accent), 12);
            }

            // Crisp vector down-chevron next to logo
            const float chevCx = outPillMax.x - 13.0f;
            const float chevCy = outPillMin.y + kPillHeight * 0.5f + 0.5f;
            const ImVec2 chevPts[3] = {
                ImVec2(chevCx - 3.5f, chevCy - 1.8f),
                ImVec2(chevCx,        chevCy + 2.0f),
                ImVec2(chevCx + 3.5f, chevCy - 1.8f)
            };
            const ImU32 chevCol = ToU32((popupOpen || hovered) ? p.textPrimary : p.textSecondary);
            dl->AddPolyline(chevPts, 3, chevCol, ImDrawFlags_None, 1.45f);

            return clicked;
        }

        // Crisp vertical 3-dots overflow trigger inside the workspace bar.
        bool DrawVerticalDotsButton(const char* id,
                                    bool popupOpen,
                                    float barHeight,
                                    float pillHeight,
                                    ImVec2& outPillMin,
                                    ImVec2& outPillMax)
        {
            const auto& p = GetTheme().palette;
            constexpr float kBtnWidth = 28.0f;

            const ImVec2 rowMin = ImGui::GetCursorScreenPos();
            const float offsetY = std::max(0.0f, (barHeight - pillHeight) * 0.5f);
            outPillMin = ImVec2(rowMin.x, rowMin.y + offsetY);
            outPillMax = ImVec2(rowMin.x + kBtnWidth, outPillMin.y + pillHeight);

            const bool clicked = ImGui::InvisibleButton(id, ImVec2(kBtnWidth, barHeight));
            const bool hovered = ImGui::IsItemHovered();
            const bool active = ImGui::IsItemActive();

            ImDrawList* dl = ImGui::GetWindowDrawList();
            constexpr float kRounding = 4.5f;

            if (popupOpen || hovered || active) {
                const ImU32 bgCol = ToU32((popupOpen || active) ? p.bgHeaderTop : p.bgControl);
                dl->AddRectFilled(outPillMin, outPillMax, bgCol, kRounding);
                dl->AddRect(outPillMin, outPillMax, ToU32(popupOpen ? p.borderControl : p.borderSubtle), kRounding, 0, 1.0f);
            }

            const ImU32 dotCol = ToU32((popupOpen || hovered) ? p.textPrimary : p.textSecondary);
            const float cx = std::floor(outPillMin.x + kBtnWidth * 0.5f) + 0.5f;
            const float cy = std::floor(outPillMin.y + pillHeight * 0.5f) + 0.5f;
            constexpr float kDotR = 1.65f;
            constexpr float kDotStep = 5.0f;

            dl->AddCircleFilled(ImVec2(cx, cy - kDotStep), kDotR, dotCol, 10);
            dl->AddCircleFilled(ImVec2(cx, cy),            kDotR, dotCol, 10);
            dl->AddCircleFilled(ImVec2(cx, cy + kDotStep), kDotR, dotCol, 10);

            if (hovered && !popupOpen) {
                ImGui::SetTooltip("More Workspaces");
            }

            return clicked;
        }
    }

    bool TitlebarHitTestState::IsDragArea(int clientX, int clientY) const {
        if (anyPopupOpen) return false;
        if (clientY < 0 || static_cast<float>(clientY) >= barHeight) return false;

        const float x = static_cast<float>(clientX);
        const float y = static_cast<float>(clientY);
        for (const auto& rect : interactiveRects) {
            if (x >= rect.x && x <= rect.z && y >= rect.y && y <= rect.w) {
                return false;
            }
        }
        return true;
    }

    float DrawTitlebar(const TitlebarDesc& desc, TitlebarHitTestState& outHitTest) {
        const auto& theme = GetTheme();
        const auto& p = theme.palette;

        ImGuiViewport* viewport = ImGui::GetMainViewport();
        const float height = desc.height;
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

        // Pre-measure workspace tab widths so we can compute exact responsive breakpoints
        constexpr float kTabPadX = 14.0f;
        constexpr float kTabGap = 3.0f;
        constexpr float kTabHeight = 30.0f;
        constexpr float kTrackPadX = 5.0f;
        constexpr float kOverflowBtnW = 28.0f;

        float allTabsContentW = 0.0f;
        for (size_t i = 0; i < desc.workspaces.size(); ++i) {
            const auto& ws = desc.workspaces[i];
            ScopedFont font(ws.selected ? theme.fonts.semiBold : theme.fonts.medium);
            allTabsContentW += ImGui::CalcTextSize(ws.label).x + kTabPadX * 2.0f;
            if (i > 0) allTabsContentW += kTabGap;
        }
        const float fullWorkspaceTrackW = desc.workspaces.empty() ? 0.0f : (allTabsContentW + kTrackPadX * 2.0f);

        // Measure full branding width
        constexpr float kLeftPad = 12.0f;
        constexpr float kLogoSize = 24.0f;
        constexpr float kBtnWidth = 46.0f;
        constexpr float kControlsWidth = kBtnWidth * 3.0f;

        float brandTextW = 0.0f;
        const bool hasPrimary = (desc.brandPrimary && desc.brandPrimary[0] != '\0');
        const bool hasSub = (desc.brandSecondary && desc.brandSecondary[0] != '\0');
        if (hasPrimary) {
            ScopedFont brandFont(theme.fonts.semiBold, 19.5f);
            brandTextW += ImGui::CalcTextSize(desc.brandPrimary).x;
        }
        if (hasSub) {
            ScopedFont subFont(theme.fonts.medium, 12.5f);
            brandTextW += 6.0f + ImGui::CalcTextSize(desc.brandSecondary).x;
        }
        const float fullBrandW = (desc.logoTexture ? (kLogoSize + 10.0f) : 0.0f) + brandTextW + 24.0f;
        const float inlineMenusW = desc.onDrawMenus ? outHitTest.measuredInlineMenusWidth : 0.0f;

        // Responsive stage evaluation (SYNAPSE brand always stays visible)
        const float usableBarW = std::max(0.0f, width - kLeftPad - kControlsWidth - 16.0f);
        const float neededFullW = fullBrandW + inlineMenusW + (fullWorkspaceTrackW > 0.0f ? (24.0f + fullWorkspaceTrackW) : 0.0f);

        const bool useCompactMenus = desc.onDrawMenus && (usableBarW < neededFullW);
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

            // Rich deep obsidian titlebar gradient + crisp etched bottom divider
            DrawVerticalGradientRounded(
                dl,
                winMin,
                winMax,
                ToU32(ImVec4(0.067f, 0.075f, 0.094f, 1.0f)),
                ToU32(p.bgDeepest),
                0.0f
            );
            DrawEtchedSeparator(dl, winMin.x, winMax.x, winMax.y - 1.5f);

            if (ImGui::BeginMenuBar()) {
                float leftSectionEndX = winMin.x + kLeftPad;
                ImVec2 appMenuBtnMin(0, 0);
                ImVec2 appMenuBtnMax(0, 0);

                // --- 1. Left Branding & Menus (Inline or Antigravity-style Compact Logo Dropdown) ---
                if (useCompactMenus) {
                    ImGui::SetCursorScreenPos(ImVec2(leftSectionEndX, winMin.y));
                    const bool appMenuOpen = ImGui::IsPopupOpen("##TitlebarAppMenuPopup");
                    if (DrawCompactLogoMenuButton("##TitlebarAppMenuBtn", desc.logoTexture, appMenuOpen, height, appMenuBtnMin, appMenuBtnMax)) {
                        ImGui::OpenPopup("##TitlebarAppMenuPopup");
                    }
                    recordInteractive(appMenuBtnMin, appMenuBtnMax);
                    leftSectionEndX = appMenuBtnMax.x + 10.0f;

                    if (showBrandWithCompact && hasPrimary) {
                        ScopedFont brandFont(theme.fonts.semiBold, 19.0f);
                        const ImVec2 primarySize = ImGui::CalcTextSize(desc.brandPrimary);
                        const float primaryY = winMin.y + (height - primarySize.y) * 0.5f - 0.5f;
                        dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), ImVec2(leftSectionEndX, primaryY), ToU32(p.textPrimary), desc.brandPrimary);
                        leftSectionEndX += primarySize.x + 12.0f;
                    }

                    // Render vertical dropdown menu popup right beneath the logo button
                    ImGui::SetNextWindowPos(ImVec2(appMenuBtnMin.x, appMenuBtnMax.y + 4.0f), ImGuiCond_Always);
                    ImGui::SetNextWindowSizeConstraints(ImVec2(180.0f, 0.0f), ImVec2(320.0f, 520.0f));
                    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));
                    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8.0f, 5.0f));
                    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(10.0f, 6.0f));
                    ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 8.0f);
                    ImGui::PushStyleColor(ImGuiCol_PopupBg, p.bgPopup);
                    ImGui::PushStyleColor(ImGuiCol_Border, p.borderControl);

                    if (ImGui::BeginPopup("##TitlebarAppMenuPopup")) {
                        if (hasPrimary) {
                            ScopedFont headerFont(theme.fonts.semiBold, 14.0f);
                            ImGui::TextColored(p.textMuted, "%s", desc.brandPrimary);
                            ImGui::Spacing();
                            ImGui::Separator();
                            ImGui::Spacing();
                        }
                        if (desc.onDrawMenus) {
                            desc.onDrawMenus();
                        }
                        ImGui::EndPopup();
                    }

                    ImGui::PopStyleColor(2);
                    ImGui::PopStyleVar(4);
                } else {
                    float brandX = winMin.x + kLeftPad;
                    if (desc.logoTexture) {
                        const float logoY = winMin.y + (height - kLogoSize) * 0.5f;
                        dl->AddImage(desc.logoTexture, ImVec2(brandX, logoY), ImVec2(brandX + kLogoSize, logoY + kLogoSize));
                        brandX += kLogoSize + 10.0f;
                    }

                    if (hasPrimary) {
                        ScopedFont brandFont(theme.fonts.semiBold, 19.5f);
                        const ImVec2 primarySize = ImGui::CalcTextSize(desc.brandPrimary);
                        const float primaryY = winMin.y + (height - primarySize.y) * 0.5f - 0.5f;
                        dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), ImVec2(brandX, primaryY), ToU32(p.textPrimary), desc.brandPrimary);
                        brandX += primarySize.x + (hasSub ? 6.0f : 14.0f);
                    }

                    if (hasSub) {
                        ScopedFont subFont(theme.fonts.medium, 12.5f);
                        const ImVec2 subSize = ImGui::CalcTextSize(desc.brandSecondary);
                        const float subY = winMin.y + (height - subSize.y) * 0.5f + 2.0f;
                        dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), ImVec2(brandX, subY), ToU32(p.accentText), desc.brandSecondary);
                        brandX += subSize.x + 14.0f;
                    }

                    dl->AddLine(
                        ImVec2(brandX, winMin.y + 11.0f),
                        ImVec2(brandX, winMax.y - 11.0f),
                        ToU32(p.borderSubtle),
                        1.0f
                    );
                    brandX += 10.0f;

                    ImGui::SetCursorScreenPos(ImVec2(brandX, winMin.y));
                    const float menusStartX = ImGui::GetCursorScreenPos().x;
                    if (desc.onDrawMenus) {
                        // Restore proper popup padding & sleek border for dropdowns opened from inline menus
                        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));
                        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(10.0f, 6.0f));
                        ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 8.0f);
                        ImGui::PushStyleColor(ImGuiCol_PopupBg, p.bgPopup);
                        ImGui::PushStyleColor(ImGuiCol_Border, p.borderControl);

                        desc.onDrawMenus();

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

                // --- 2. Far-Right Window Controls geometry ---
                const float controlsStartX = winMax.x - kControlsWidth;

                // --- 3. Responsive Workspace Switcher (All Inline OR Single Vertical 3-Dots Menu) ---
                if (!desc.workspaces.empty()) {
                    const float minAllowedX = leftSectionEndX + 14.0f;
                    const float maxTrackRightX = controlsStartX - 14.0f;
                    const float availTrackW = maxTrackRightX - minAllowedX;

                    if (availTrackW >= (kOverflowBtnW + kTrackPadX * 2.0f)) {
                        const bool collapseAllWorkspaces = (fullWorkspaceTrackW > availTrackW);
                        const float actualTrackW = collapseAllWorkspaces
                            ? (kOverflowBtnW + kTrackPadX * 2.0f)
                            : fullWorkspaceTrackW;

                        const float centeredX = winMin.x + (width - actualTrackW) * 0.5f;
                        const float maxLeftX = maxTrackRightX - actualTrackW;
                        const float stripX = collapseAllWorkspaces
                            ? maxLeftX
                            : ((maxLeftX >= minAllowedX) ? std::clamp(centeredX, minAllowedX, maxLeftX) : minAllowedX);

                        const ImVec2 trackMin(stripX, winMin.y + 5.0f);
                        const ImVec2 trackMax(stripX + actualTrackW, winMax.y - 5.0f);

                        DrawInsetWell(dl, trackMin, trackMax, ToU32(p.bgInset), ToU32(p.borderDark), 6.0f);

                        ImGui::SetCursorScreenPos(ImVec2(trackMin.x + kTrackPadX, winMin.y));
                        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(kTabGap, 0.0f));
                        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8.0f, 5.0f));

                        if (!collapseAllWorkspaces) {
                            for (const auto& ws : desc.workspaces) {
                                if (DrawWorkspaceTab(ws.label, ws.selected, kTabHeight)) {
                                    if (ws.onSelect) ws.onSelect();
                                }
                            }
                        } else {
                            ImVec2 overflowMin(0, 0), overflowMax(0, 0);
                            const bool overflowOpen = ImGui::IsPopupOpen("##TitlebarWorkspaceOverflow");
                            if (DrawVerticalDotsButton("##WsOverflowBtn", overflowOpen, height, kTabHeight, overflowMin, overflowMax)) {
                                ImGui::OpenPopup("##TitlebarWorkspaceOverflow");
                            }

                            ImGui::SetNextWindowPos(ImVec2(overflowMax.x, overflowMax.y + 6.0f), ImGuiCond_Always, ImVec2(1.0f, 0.0f));
                            ImGui::SetNextWindowSizeConstraints(ImVec2(180.0f, 0.0f), ImVec2(260.0f, 400.0f));
                            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));
                            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8.0f, 5.0f));
                            ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 8.0f);
                            ImGui::PushStyleColor(ImGuiCol_PopupBg, p.bgPopup);
                            ImGui::PushStyleColor(ImGuiCol_Border, p.borderControl);

                            if (ImGui::BeginPopup("##TitlebarWorkspaceOverflow")) {
                                {
                                    ScopedFont headerFont(theme.fonts.semiBold, 13.5f);
                                    ImGui::TextColored(p.textMuted, "WORKSPACES");
                                }
                                ImGui::Spacing();
                                ImGui::Separator();
                                ImGui::Spacing();

                                for (const auto& ws : desc.workspaces) {
                                    if (ImGui::Selectable(ws.label, ws.selected, 0, ImVec2(0.0f, 26.0f))) {
                                        if (ws.onSelect) ws.onSelect();
                                    }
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

                // --- 4. Far-Right Window Chrome Controls ---
                ImGui::SetCursorScreenPos(ImVec2(controlsStartX, winMin.y));
                ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));

                if (DrawWindowControlButton("##WinMinimize", WindowButtonKind::Minimize, desc.isMaximized, kBtnWidth, height)) {
                    if (desc.onMinimize) desc.onMinimize();
                }
                if (DrawWindowControlButton("##WinMaximize", WindowButtonKind::Maximize, desc.isMaximized, kBtnWidth, height)) {
                    if (desc.onToggleMaximize) desc.onToggleMaximize();
                }
                if (DrawWindowControlButton("##WinClose", WindowButtonKind::Close, desc.isMaximized, kBtnWidth, height)) {
                    if (desc.onClose) desc.onClose();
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
