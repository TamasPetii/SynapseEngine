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
#include <cstring>
#include <algorithm>

namespace Syn::UI {

    namespace {
        constexpr float kPadding = 6.0f;
        constexpr float kRounding = 6.0f;
        constexpr float kImageRounding = 4.0f;
        constexpr float kTextGap = 5.0f;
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
            const char* lastSpace = nullptr;
            while (s < textEnd) {
                const char* next = Utf8Next(s, textEnd);
                if (ImGui::CalcTextSize(lineStart, next).x > maxWidth && s > lineStart) {
                    if (lastSpace && lastSpace > lineStart) {
                        *outNextStart = lastSpace + 1;
                        return lastSpace;
                    }
                    *outNextStart = s;
                    return s;
                }
                if (*s == ' ') lastSpace = s;
                s = next;
            }
            *outNextStart = textEnd;
            return textEnd;
        }
    }

    float ItemCardWidth(float thumbnailSize) {
        return thumbnailSize + kPadding * 2.0f;
    }

    float ItemCardHeight(float thumbnailSize) {
        return kPadding + thumbnailSize + kTextGap + ImGui::GetTextLineHeight() * kMaxTitleLines + kPadding;
    }

    bool ItemCard(const ItemCardDesc& desc, float thumbnailSize) {
        const auto& p = GetTheme().palette;

        const char* idStr = desc.id ? desc.id : desc.title;
        ImGui::PushID(idStr);

        const ImVec2 size(ItemCardWidth(thumbnailSize), ItemCardHeight(thumbnailSize));
        const ImVec2 min = ImGui::GetCursorScreenPos();
        const ImVec2 max(min.x + size.x, min.y + size.y);

        bool clicked = ImGui::InvisibleButton("##ItemCard", size);
        const bool hovered = ImGui::IsItemHovered();
        const bool active = ImGui::IsItemActive();
        const bool doubleClicked = hovered && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left);

        if (desc.events.onDragDropSource) {
            if (ImGui::BeginDragDropSource()) {
                desc.events.onDragDropSource();
                ImGui::EndDragDropSource();
            }
        }

        ImDrawList* dl = ImGui::GetWindowDrawList();

        // Soft ambient drop shadow
        DrawSoftShadow(dl, min, max, kRounding, hovered ? 4.5f : 3.0f, 2.0f, hovered ? 1.15f : 0.85f);

        // Beveled surface background
        ImVec4 topCol = p.bgHeaderTop;
        ImVec4 botCol = p.bgSurface;
        if (desc.selected) {
            topCol = ImVec4(0.180f, 0.245f, 0.340f, 1.0f);
            botCol = ImVec4(0.145f, 0.196f, 0.275f, 1.0f);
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
            dl->AddRect(min, max, ToU32(p.accent), kRounding, 0, 1.5f);
        }

        // Thumbnail
        const ImVec2 imgMin(min.x + kPadding, min.y + kPadding);
        const ImVec2 imgMax(imgMin.x + thumbnailSize, imgMin.y + thumbnailSize);
        if (desc.texture) {
            dl->AddImageRounded(desc.texture, imgMin, imgMax,
                desc.uv0, desc.uv1,
                ImGui::ColorConvertFloat4ToU32(desc.imageTint),
                kImageRounding);
        }
        else {
            DrawInsetWell(dl, imgMin, imgMax, ToU32(p.bgInset), ToU32(p.borderDark), kImageRounding);
        }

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
                dl->AddText(ImVec2(x, textY), colText, lineStart, lineEnd);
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
                        if (ImGui::CalcTextSize(lineStart, next).x + ellipsisW
                    > maxTextWidth) break;
                    lineEnd = next;
                    s = next;
                    }
                    w = ImGui::CalcTextSize(lineStart, lineEnd).x + ellipsisW;
                }

                const float x = min.x + kPadding
                    + std::max(0.0f, (maxTextWidth - w) * 0.5f);
                dl->AddText(ImVec2(x, textY), colText, lineStart, lineEnd);
                if (truncated) {
                    const float usedW = ImGui::CalcTextSize(lineStart, lineEnd).x;
                    dl->AddText(ImVec2(x + usedW, textY), colText, "...");
                }
                lineStart = textEnd;
            }
            textY += lineHeight;
        }
        if (lineStart < textEnd) truncated = true;

        if (truncated && hovered && !active) {
            ImGui::SetTooltip("%s", desc.title);
        }

        if (doubleClicked && desc.events.onDoubleClick) desc.events.onDoubleClick();
        else if (clicked && desc.events.onClick)        desc.events.onClick();

        ImGui::PopID();
        return clicked;
    }
}
