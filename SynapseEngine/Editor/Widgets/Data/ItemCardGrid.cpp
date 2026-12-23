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

#include "ItemCardGrid.h"
#include "Editor/Widgets/Style/DrawPrimitives.h"
#include "Editor/Widgets/Style/EditorTheme.h"
#include "Editor/Widgets/Containers/Popup.h"
#include "Editor/Widgets/Core/UiContext.h"
#include "Editor/Widgets/Core/UiDrawHelpers.h"
#include <algorithm>
#include <cmath>
#include <string>

namespace Syn::UI
{
    static constexpr float cardPad       = 6.0f;
    static constexpr float cardRounding  = 6.0f;
    static constexpr float imgRounding   = 4.0f;
    static constexpr float cardTextGap   = 6.0f;
    static constexpr int   maxTitleLines = 2;

    const char* ItemCardWidget::Utf8Next(const char* s, const char* end) {
        if (s >= end) return end;

        const unsigned char c = static_cast<unsigned char>(*s);
        int len = 1;
        if (c >= 0xF0) len = 4;
        else if (c >= 0xE0) len = 3;
        else if (c >= 0xC0) len = 2;

        const char* next = s + len;
        return next > end ? end : next;
    }

    const char* ItemCardWidget::ComputeLineEnd(const char* lineStart, const char* textEnd, float maxWidth, const char** outNextStart) {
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

    ImVec4 ItemCardWidget::BlendColor(const ImVec4& base, const ImVec4& tint, float t) {
        return ImVec4(base.x + (tint.x - base.x) * t, base.y + (tint.y - base.y) * t, base.z + (tint.z - base.z) * t, 1.0f);
    }

    float ItemCardWidget::Width(float thumbnailSize) {
        return thumbnailSize + cardPad * 2.0f;
    }

    float ItemCardWidget::Height(float thumbnailSize) {
        return cardPad + thumbnailSize + cardTextGap + ImGui::GetTextLineHeight() * static_cast<float>(maxTitleLines) + cardPad;
    }

    WidgetResult ItemCardWidget::operator()(const ItemCardProps& props) {
        WidgetResult res{};
        if (GetContext().Search().IsDryRun()) return res;

        const auto& theme = GetTheme();
        const auto& p = theme.palette;

        const std::string_view resolvedTitle = props.title.Resolve();
        const std::string_view stableId = !props.id.empty() ? props.id : props.title.StableId();
        ImGui::PushID(stableId.data(), stableId.data() + stableId.size());

        const ImVec2 size(Width(props.thumbnailSize), Height(props.thumbnailSize));
        const ImVec2 min = ImGui::GetCursorScreenPos();
        const ImVec2 max(min.x + size.x, min.y + size.y);

        res.clicked = ImGui::InvisibleButton("##ItemCard", size);
        res.changed = res.clicked;
        res.hovered = ImGui::IsItemHovered();
        const bool active = ImGui::IsItemActive();
        res.doubleClicked = res.hovered && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left);

        if (res.hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Right) && props.onClick) props.onClick();

        if (props.onDragDropSource && ImGui::BeginDragDropSource()) {
            props.onDragDropSource();
            ImGui::EndDragDropSource();
        }

        if (props.onContextMenu) ContextMenu({ .id = "##ItemCardCtx" }, props.onContextMenu);

        ImDrawList* dl = ImGui::GetWindowDrawList();
        DrawSoftShadow(dl, min, max, cardRounding, res.hovered ? 4.5f : 3.0f, 2.0f, res.hovered ? 1.15f : 0.85f);

        ImVec4 topCol = p.bgHeaderTop;
        ImVec4 botCol = p.bgSurface;
        if (props.selected) {
            topCol = BlendColor(p.bgHeaderTop, p.accent, res.hovered ? 0.30f : 0.24f);
            botCol = BlendColor(p.bgSurface, p.accentActive, res.hovered ? 0.24f : 0.18f);
        } else if (active) {
            topCol = p.bgControlActive;
            botCol = p.bgSurface;
        } else if (res.hovered) {
            topCol = p.bgHeaderHoverTop;
            botCol = p.bgSurfaceHover;
        }

        const ImU32 borderCol = props.selected ? ToU32(p.accentBorder) : (res.hovered ? ToU32(p.borderControl) : ToU32(p.borderDark));
        DrawBeveledPanel(dl, min, max, ToU32(topCol), ToU32(botCol), borderCol, cardRounding, ImDrawFlags_RoundCornersAll, !active);
        if (props.selected) dl->AddRect(min, max, ToU32(WithAlpha(p.accentHover, 0.85f)), cardRounding, 0, 1.5f);

        const ImVec2 imgMin(min.x + cardPad, min.y + cardPad);
        const ImVec2 imgMax(imgMin.x + props.thumbnailSize, imgMin.y + props.thumbnailSize);

        if (props.texture != 0) {
            dl->AddImageRounded(props.texture, imgMin, imgMax, props.uv0, props.uv1, ToU32(props.imageTint), imgRounding);
        } else {
            DrawInsetWell(dl, imgMin, imgMax, ToU32(p.bgInset), ToU32(p.borderDark), imgRounding);

            if (props.accentColor.has_value()) {
                DrawVerticalGradientRounded(dl, ImVec2(imgMin.x + 1.0f, imgMin.y + 1.0f), ImVec2(imgMax.x - 1.0f, imgMax.y - 1.0f), WithAlphaU32(*props.accentColor, res.hovered ? 0.12f : 0.07f), WithAlphaU32(*props.accentColor, 0.0f), std::max(1.0f, imgRounding - 1.0f));
            }

            if (props.glyph && props.glyph[0] != '\0') {
                const float glyphFontSize = std::clamp(props.thumbnailSize * 0.42f, 22.0f, 62.0f);
                const ImVec4 gCol = props.glyphColor.value_or((props.selected || res.hovered) ? p.textPrimary : p.textSecondary);
                DrawCenteredGlyph(dl, imgMin, imgMax, props.glyph, ToU32(gCol), glyphFontSize, props.accentColor.has_value() ? -1.5f : 0.0f, true);
            }
        }

        if (props.accentColor.has_value()) {
            dl->AddRectFilled(ImVec2(imgMin.x + 1.0f, imgMax.y - 2.5f), ImVec2(imgMax.x - 1.0f, imgMax.y), ToU32(*props.accentColor), imgRounding, ImDrawFlags_RoundCornersBottom);
        }

        if (!props.badge.empty() && props.thumbnailSize >= 64.0f) {
            ImFont* badgeFont = theme.fonts.mono ? theme.fonts.mono : ImGui::GetFont();
            ScopedFont monoBadge(badgeFont, std::clamp(props.thumbnailSize * 0.125f, 10.5f, 12.0f));
            const ImVec2 bTextSize = ImGui::CalcTextSize(props.badge.data(), props.badge.data() + props.badge.size());
            const float pillW = bTextSize.x + 9.0f;
            const float pillH = bTextSize.y + 3.0f;

            if (pillW < props.thumbnailSize - 8.0f) {
                const ImVec2 pillMax(imgMax.x - 4.0f, imgMin.y + 4.0f + pillH);
                const ImVec2 pillMin(pillMax.x - pillW, imgMin.y + 4.0f);
                dl->AddRectFilled(pillMin, pillMax, ToU32(WithAlpha(p.bgDeepest, 0.86f)), 3.0f);
                dl->AddRect(pillMin, pillMax, ToU32(WithAlpha(p.borderSubtle, 0.22f)), 3.0f, 0, 1.0f);
                dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), ImVec2(std::floor(pillMin.x + 4.5f), std::floor(pillMin.y + 1.5f)), ToU32(p.textSecondary), props.badge.data(), props.badge.data() + props.badge.size());
            }
        }

        const ImU32 colText = ToU32((props.selected || res.hovered) ? p.textPrimary : p.textSecondary);
        const char* textEnd = resolvedTitle.data() + resolvedTitle.size();
        const float maxTextW = props.thumbnailSize;
        const float lineH = ImGui::GetTextLineHeight();
        float textY = imgMax.y + cardTextGap;

        bool truncated = false;
        const char* lineStart = resolvedTitle.data();

        for (int line = 0; line < maxTitleLines && lineStart < textEnd; ++line) {
            if (line < maxTitleLines - 1) {
                const char* nextStart = textEnd;
                const char* lineEnd = ComputeLineEnd(lineStart, textEnd, maxTextW, &nextStart);
                const float x = min.x + cardPad + std::max(0.0f, (maxTextW - ImGui::CalcTextSize(lineStart, lineEnd).x) * 0.5f);
                dl->AddText(ImVec2(std::floor(x), std::floor(textY)), colText, lineStart, lineEnd);
                lineStart = nextStart;
            } else {
                float w = ImGui::CalcTextSize(lineStart, textEnd).x;
                const char* lineEnd = textEnd;

                if (w > maxTextW) {
                    truncated = true;
                    const float ellipsisW = ImGui::CalcTextSize("...").x;
                    const char* s = lineStart;
                    lineEnd = lineStart;
                    while (s < textEnd) {
                        const char* next = Utf8Next(s, textEnd);
                        if (ImGui::CalcTextSize(lineStart, next).x + ellipsisW > maxTextW) break;
                        lineEnd = next;
                        s = next;
                    }
                    w = ImGui::CalcTextSize(lineStart, lineEnd).x + ellipsisW;
                }

                const float x = min.x + cardPad + std::max(0.0f, (maxTextW - w) * 0.5f);
                dl->AddText(ImVec2(std::floor(x), std::floor(textY)), colText, lineStart, lineEnd);
                if (truncated) dl->AddText(ImVec2(std::floor(x + ImGui::CalcTextSize(lineStart, lineEnd).x), std::floor(textY)), colText, "...");
                lineStart = textEnd;
            }
            textY += lineH;
        }
        if (lineStart < textEnd) truncated = true;

        if (res.hovered && !active) {
            if (props.onHover) props.onHover();
            else if (truncated) ImGui::SetTooltip("%.*s", static_cast<int>(resolvedTitle.size()), resolvedTitle.data());
        }

        if (res.doubleClicked && props.onDoubleClick) props.onDoubleClick();
        else if (res.clicked && props.onClick) props.onClick();

        ImGui::PopID();
        return res;
    }

    void ItemCardGridWidget::operator()(const ItemCardGridProps& props, UiFn<void(int)> drawItem) {
        if (props.itemCount <= 0 || !drawItem) return;

        const float availW = std::max(1.0f, ImGui::GetContentRegionAvail().x);
        const float cardW = ItemCardWidget::Width(props.thumbnailSize);
        const float cardH = ItemCardWidget::Height(props.thumbnailSize);
        const float stepW = cardW + props.spacing;
        const int cols = std::max(1, static_cast<int>(std::floor((availW + props.spacing) / std::max(1.0f, stepW))));
        const int rows = (props.itemCount + cols - 1) / cols;

        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(props.spacing, props.spacing));
        ImGuiListClipper clipper;
        clipper.Begin(rows, cardH + props.spacing);

        while (clipper.Step()) {
            for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row) {
                const int startIdx = row * cols;
                const int endIdx = std::min(startIdx + cols, props.itemCount);
                for (int i = startIdx; i < endIdx; ++i) {
                    if (i > startIdx) ImGui::SameLine(0.0f, props.spacing);
                    drawItem(i);
                }
            }
        }

        ImGui::PopStyleVar();
    }
}
