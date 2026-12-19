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

#include "ItemCardWidget.h"
#include "Editor/Style/EditorTheme.h"
#include "Editor/Style/DrawPrimitives.h"
#include <imgui_internal.h>
#include <algorithm>
#include <cmath>
#include <cstring>

namespace Syn::UI {

    namespace {
        constexpr float kPadding = 6.0f;
        constexpr float kRounding = 6.0f;
        constexpr float kImageRounding = 4.0f;
        constexpr float kTextGap = 6.0f;
        constexpr int   kMaxTitleLines = 2;

        const char* Utf8Next(const char* s, const char* end) {
            if (s >= end) return end;
            unsigned char c = static_cast<unsigned char>(*s);
            int len = 1;
            if (c >= 0xF0)      len = 4;
            else if (c >= 0xE0) len = 3;
            else if (c >= 0xC0) len = 2;
            const char* n = s + len;
            return n > end ? end : n;
        }

        const char* ComputeLineEnd(const char* lineStart, const char* textEnd,
            float maxWidth, const char** outNextStart) {
            const char* s = lineStart;
            const char* lastBreak = nullptr;
            while (s < textEnd) {
                const char* next = Utf8Next(s, textEnd);
                if (ImGui::CalcTextSize(lineStart, next).x > maxWidth && s > lineStart) {
                    if (lastBreak && lastBreak > lineStart) {
                        if (*lastBreak == ' ') {
                            *outNextStart = lastBreak + 1;
                            return lastBreak;
                        }
                        if (*lastBreak == '.') {
                            *outNextStart = lastBreak;
                            return lastBreak;
                        }
                        *outNextStart = lastBreak + 1;
                        return lastBreak + 1;
                    }
                    *outNextStart = s;
                    return s;
                }
                if (*s == ' ' || *s == '_' || *s == '-' || *s == '.') lastBreak = s;
                s = next;
            }
            *outNextStart = textEnd;
            return textEnd;
        }

        ImVec4 BlendColor(const ImVec4& base, const ImVec4& tint, float t) {
            return ImVec4(
                base.x + (tint.x - base.x) * t,
                base.y + (tint.y - base.y) * t,
                base.z + (tint.z - base.z) * t,
                1.0f
            );
        }
    }

    float ItemCardWidth(float thumbnailSize) {
        return thumbnailSize + kPadding * 2.0f;
    }

    float ItemCardHeight(float thumbnailSize) {
        return kPadding + thumbnailSize + kTextGap + ImGui::GetTextLineHeight() * kMaxTitleLines + kPadding;
    }

    bool ItemCard(const ItemCardDesc& desc, float thumbnailSize) {
        const auto& theme = GetTheme();
        const auto& p = theme.palette;

        const char* idStr = desc.id ? desc.id : desc.title;
        ImGui::PushID(idStr);

        const ImVec2 size(ItemCardWidth(thumbnailSize), ItemCardHeight(thumbnailSize));
        const ImVec2 min = ImGui::GetCursorScreenPos();
        const ImVec2 max(min.x + size.x, min.y + size.y);

        const bool clicked = ImGui::InvisibleButton("##ItemCard", size);
        const bool hovered = ImGui::IsItemHovered();
        const bool active = ImGui::IsItemActive();
        const bool doubleClicked = hovered && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left);
        const bool rightClicked = hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Right);

        if (rightClicked && desc.events.onClick) {
            desc.events.onClick();
        }

        if (desc.events.onDragDropSource) {
            if (ImGui::BeginDragDropSource()) {
                desc.events.onDragDropSource();
                ImGui::EndDragDropSource();
            }
        }

        if (desc.events.onContextMenu) {
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));
            ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 7.0f);
            ImGui::PushStyleColor(ImGuiCol_PopupBg, p.bgPopup);
            ImGui::PushStyleColor(ImGuiCol_Border, p.borderControl);
            if (ImGui::BeginPopupContextItem("##ItemCardCtx")) {
                desc.events.onContextMenu();
                ImGui::EndPopup();
            }
            ImGui::PopStyleColor(2);
            ImGui::PopStyleVar(2);
        }

        ImDrawList* dl = ImGui::GetWindowDrawList();

        // Soft ambient drop shadow
        DrawSoftShadow(dl, min, max, kRounding, hovered ? 4.5f : 3.0f, 2.0f, hovered ? 1.15f : 0.85f);

        // Theme-aligned warm charcoal beveled card surface
        ImVec4 topCol = p.bgHeaderTop;
        ImVec4 botCol = p.bgSurface;
        if (desc.selected) {
            topCol = BlendColor(p.bgHeaderTop, p.accent, hovered ? 0.30f : 0.24f);
            botCol = BlendColor(p.bgSurface, p.accentActive, hovered ? 0.24f : 0.18f);
        } else if (active) {
            topCol = p.bgControlActive;
            botCol = p.bgSurface;
        } else if (hovered) {
            topCol = p.bgHeaderHoverTop;
            botCol = p.bgSurfaceHover;
        }

        const ImU32 borderCol = desc.selected
            ? ToU32(p.accentBorder)
            : (hovered ? ToU32(p.borderControl) : ToU32(p.borderDark));

        DrawBeveledPanel(dl, min, max, ToU32(topCol), ToU32(botCol), borderCol, kRounding, ImDrawFlags_RoundCornersAll, !active);
        if (desc.selected) {
            dl->AddRect(min, max, ToU32(WithAlpha(p.accentHover, 0.85f)), kRounding, 0, 1.5f);
        }

        // Preview well
        const ImVec2 imgMin(min.x + kPadding, min.y + kPadding);
        const ImVec2 imgMax(imgMin.x + thumbnailSize, imgMin.y + thumbnailSize);

        if (desc.texture) {
            dl->AddImageRounded(desc.texture, imgMin, imgMax,
                desc.uv0, desc.uv1,
                ImGui::ColorConvertFloat4ToU32(desc.imageTint),
                kImageRounding);
        } else {
            DrawInsetWell(dl, imgMin, imgMax, ToU32(p.bgInset), ToU32(p.borderDark), kImageRounding);

            // Subtle studio top tint matching asset category
            if (desc.accentColor.w > 0.0f) {
                const ImU32 topTint = WithAlphaU32(desc.accentColor, hovered ? 0.12f : 0.07f);
                const ImU32 botTint = WithAlphaU32(desc.accentColor, 0.00f);
                DrawVerticalGradientRounded(
                    dl,
                    ImVec2(imgMin.x + 1.0f, imgMin.y + 1.0f),
                    ImVec2(imgMax.x - 1.0f, imgMax.y - 1.0f),
                    topTint,
                    botTint,
                    std::max(1.0f, kImageRounding - 1.0f)
                );
            }

            // Crisp centered vector glyph (dynamically scaled via ImGui font atlas)
            if (desc.glyph && desc.glyph[0] != '\0') {
                const float glyphFontSize = std::clamp(thumbnailSize * 0.42f, 22.0f, 62.0f);
                ImFont* iconFont = theme.fonts.regular ? theme.fonts.regular : ImGui::GetFont();
                const ImVec4 gCol = (desc.glyphColor.w > 0.0f)
                    ? desc.glyphColor
                    : (desc.selected || hovered ? p.textPrimary : p.textSecondary);

                {
                    ScopedFont scaledIcon(iconFont, glyphFontSize);
                    const ImVec2 rawSize = ImGui::CalcTextSize(desc.glyph);
                    const float centerYOffset = (desc.accentColor.w > 0.0f) ? -1.5f : 0.0f;
                    ImVec2 glyphPos(
                        imgMin.x + (thumbnailSize - rawSize.x) * 0.5f,
                        imgMin.y + (thumbnailSize - rawSize.y) * 0.5f + centerYOffset
                    );

                    // Exact visible ink centering (eliminates FontAwesome advance/offset bias)
                    unsigned int codepoint = 0;
                    const int bytes = ImTextCharFromUtf8(&codepoint, desc.glyph, nullptr);
                    if (bytes > 0 && desc.glyph[bytes] == '\0' && codepoint != 0) {
                        if (ImFontBaked* baked = ImGui::GetFontBaked()) {
                            if (const ImFontGlyph* g = baked->FindGlyphNoFallback(static_cast<ImWchar>(codepoint))) {
                                const float cx = (g->X0 + g->X1) * 0.5f;
                                const float cy = (g->Y0 + g->Y1) * 0.5f;
                                glyphPos.x = std::floor(imgMin.x + thumbnailSize * 0.5f - cx);
                                glyphPos.y = std::floor(imgMin.y + thumbnailSize * 0.5f + centerYOffset - cy);
                            }
                        }
                    }

                    // Soft glyph shadow for tactile depth
                    dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), ImVec2(glyphPos.x, glyphPos.y + 1.5f), IM_COL32(0, 0, 0, 110), desc.glyph);
                    dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), glyphPos, ToU32(gCol), desc.glyph);
                }
            }
        }

        // Studio bottom category strip along preview well edge (Unreal / Godot style)
        if (desc.accentColor.w > 0.0f) {
            constexpr float kStripH = 2.5f;
            dl->AddRectFilled(
                ImVec2(imgMin.x + 1.0f, imgMax.y - kStripH),
                ImVec2(imgMax.x - 1.0f, imgMax.y),
                ToU32(desc.accentColor),
                kImageRounding,
                ImDrawFlags_RoundCornersBottom
            );
        }

        // Compact corner extension pill badge in mono font
        if (desc.badge && desc.badge[0] != '\0' && thumbnailSize >= 64.0f) {
            ImFont* badgeFont = theme.fonts.mono ? theme.fonts.mono : ImGui::GetFont();
            const float badgeFontSize = std::clamp(thumbnailSize * 0.125f, 10.5f, 12.0f);
            {
                ScopedFont monoBadge(badgeFont, badgeFontSize);
                const ImVec2 bTextSize = ImGui::CalcTextSize(desc.badge);
                const float padX = 4.5f;
                const float padY = 1.5f;
                const float pillW = bTextSize.x + padX * 2.0f;
                const float pillH = bTextSize.y + padY * 2.0f;

                if (pillW < thumbnailSize - 8.0f) {
                    const ImVec2 pillMax(imgMax.x - 4.0f, imgMin.y + 4.0f + pillH);
                    const ImVec2 pillMin(pillMax.x - pillW, imgMin.y + 4.0f);

                    dl->AddRectFilled(pillMin, pillMax, ToU32(WithAlpha(p.bgDeepest, 0.86f)), 3.0f);
                    dl->AddRect(pillMin, pillMax, ToU32(WithAlpha(p.borderSubtle, 0.22f)), 3.0f, 0, 1.0f);
                    dl->AddText(
                        ImGui::GetFont(),
                        ImGui::GetFontSize(),
                        ImVec2(std::floor(pillMin.x + padX), std::floor(pillMin.y + padY)),
                        ToU32(p.textSecondary),
                        desc.badge
                    );
                }
            }
        }

        // Card title (up to 2 lines, centered, ellipsis on overflow)
        const ImU32 colText = ToU32(desc.selected || hovered ? p.textPrimary : p.textSecondary);
        const char* text = desc.title;
        const char* textEnd = text + std::strlen(text);
        const float maxTextWidth = thumbnailSize;
        const float lineHeight = ImGui::GetTextLineHeight();
        float textY = imgMax.y + kTextGap;

        bool truncated = false;
        const char* lineStart = text;

        for (int line = 0; line < kMaxTitleLines && lineStart < textEnd; ++line) {
            const bool lastLine = (line == kMaxTitleLines - 1);

            if (!lastLine) {
                const char* nextStart = textEnd;
                const char* lineEnd = ComputeLineEnd(lineStart, textEnd,
                    maxTextWidth, &nextStart);
                const float w = ImGui::CalcTextSize(lineStart, lineEnd).x;
                const float x = min.x + kPadding
                    + std::max(0.0f, (maxTextWidth - w) * 0.5f);
                dl->AddText(ImVec2(std::floor(x), std::floor(textY)), colText, lineStart, lineEnd);
                lineStart = nextStart;
            }
            else {
                float w = ImGui::CalcTextSize(lineStart, textEnd).x;
                const char* lineEnd = textEnd;

                if (w > maxTextWidth) {
                    truncated = true;
                    const float ellipsisW = ImGui::CalcTextSize("...").x;
                    const char* s = lineStart;
                    lineEnd = lineStart;
                    while (s < textEnd) {
                        const char* next = Utf8Next(s, textEnd);
                        if (ImGui::CalcTextSize(lineStart, next).x + ellipsisW > maxTextWidth) break;
                        lineEnd = next;
                        s = next;
                    }
                    w = ImGui::CalcTextSize(lineStart, lineEnd).x + ellipsisW;
                }

                const float x = min.x + kPadding
                    + std::max(0.0f, (maxTextWidth - w) * 0.5f);
                dl->AddText(ImVec2(std::floor(x), std::floor(textY)), colText, lineStart, lineEnd);
                if (truncated) {
                    const float usedW = ImGui::CalcTextSize(lineStart, lineEnd).x;
                    dl->AddText(ImVec2(std::floor(x + usedW), std::floor(textY)), colText, "...");
                }
                lineStart = textEnd;
            }
            textY += lineHeight;
        }
        if (lineStart < textEnd) truncated = true;

        if (hovered && !active) {
            if (desc.events.onTooltip) {
                desc.events.onTooltip();
            } else if (truncated) {
                ImGui::SetTooltip("%s", desc.title);
            }
        }

        if (doubleClicked && desc.events.onDoubleClick) desc.events.onDoubleClick();
        else if (clicked && desc.events.onClick)        desc.events.onClick();

        ImGui::PopID();
        return clicked;
    }
}
