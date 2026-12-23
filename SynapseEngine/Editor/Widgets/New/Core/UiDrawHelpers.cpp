// Copyright (C) 2026 Tamu{00E1}s Pu{00E9}ter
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

#include "UiDrawHelpers.h"
#include "Editor/Style/EditorTheme.h"
#include <algorithm>
#include <cmath>
#include <imgui_internal.h>

namespace Syn::UI
{
    void DrawCenteredGlyph(ImDrawList* dl, const ImVec2& min, const ImVec2& max, const char* glyph, ImU32 color, float fontSize, float yOffset, bool dropShadow) {
        if (!dl || !glyph || glyph[0] == '\0') return;

        const float w = max.x - min.x;
        const float h = max.y - min.y;
        const bool useScaled = (fontSize > 0.0f);
        ScopedFont scaledFont(useScaled ? ImGui::GetFont() : nullptr, useScaled ? fontSize : 0.0f);

        const ImVec2 rawSize = ImGui::CalcTextSize(glyph);
        ImVec2 pos(min.x + (w - rawSize.x) * 0.5f, min.y + (h - rawSize.y) * 0.5f + yOffset);

        unsigned int codepoint = 0;
        const int bytes = ImTextCharFromUtf8(&codepoint, glyph, nullptr);

        if (bytes > 0 && glyph[bytes] == '\0' && codepoint != 0) {
            if (ImFontBaked* baked = ImGui::GetFontBaked()) {
                if (const ImFontGlyph* g = baked->FindGlyphNoFallback(static_cast<ImWchar>(codepoint))) {
                    const float cx = (g->X0 + g->X1) * 0.5f;
                    const float cy = (g->Y0 + g->Y1) * 0.5f;
                    pos.x = std::floor(min.x + w * 0.5f - cx);
                    pos.y = std::floor(min.y + h * 0.5f + yOffset - cy);
                }
            }
        }

        if (dropShadow) dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), ImVec2(pos.x, pos.y + 1.5f), IM_COL32(0, 0, 0, 110), glyph);

        dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), pos, color, glyph);
    }

    void DrawCheckerboard(ImDrawList* dl, const ImVec2& min, const ImVec2& max, float cellSize, float rounding) {
        if (!dl || max.x <= min.x || max.y <= min.y) return;

        const float step = std::max(2.0f, cellSize);
        const ImU32 darkCol = IM_COL32(28, 26, 24, 255);
        const ImU32 lightCol = IM_COL32(46, 43, 39, 255);

        dl->AddRectFilled(min, max, darkCol, rounding);
        dl->PushClipRect(min, max, true);

        const int cols = static_cast<int>(std::ceil((max.x - min.x) / step));
        const int rows = static_cast<int>(std::ceil((max.y - min.y) / step));

        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                if (((r + c) & 1) == 0) continue;

                const float x0 = min.x + static_cast<float>(c) * step;
                const float y0 = min.y + static_cast<float>(r) * step;
                dl->AddRectFilled(ImVec2(x0, y0), ImVec2(std::min(max.x, x0 + step), std::min(max.y, y0 + step)), lightCol);
            }
        }

        dl->PopClipRect();
    }

    void DrawPlayheadNeedle(ImDrawList* dl, float x, float topY, float botY) {
        if (!dl) return;

        const auto& p = GetTheme().palette;
        const float px = std::floor(x) + 0.5f;

        dl->AddLine(ImVec2(px, topY + 10.0f), ImVec2(px, botY), ToU32(p.accentHover), 1.5f);

        const ImVec2 capPts[5] = {
            ImVec2(px - 5.5f, topY + 2.0f),
            ImVec2(px + 5.5f, topY + 2.0f),
            ImVec2(px + 5.5f, topY + 10.5f),
            ImVec2(px,        topY + 16.0f),
            ImVec2(px - 5.5f, topY + 10.5f)
        };
        dl->AddConvexPolyFilled(capPts, 5, ToU32(p.accent));
        dl->AddPolyline(capPts, 5, ToU32(p.accentHover), ImDrawFlags_Closed, 1.0f);
    }

    void DrawDiamond(ImDrawList* dl, const ImVec2& center, float radius, ImU32 fillCol, ImU32 borderCol) {
        if (!dl) return;

        const ImVec2 pts[4] = {
            ImVec2(center.x,          center.y - radius),
            ImVec2(center.x + radius, center.y),
            ImVec2(center.x,          center.y + radius),
            ImVec2(center.x - radius, center.y)
        };
        dl->AddConvexPolyFilled(pts, 4, fillCol);
        dl->AddPolyline(pts, 4, borderCol, ImDrawFlags_Closed, 1.0f);
    }

    void DrawChevron(ImDrawList* dl, float cx, float cy, bool expanded, ImU32 color) {
        if (!dl) return;

        const float x = std::floor(cx) + 0.5f;
        const float y = std::floor(cy) + 0.5f;

        if (expanded) {
            const ImVec2 pts[3] = {
                ImVec2(x - 3.5f, y - 1.5f),
                ImVec2(x,        y + 2.2f),
                ImVec2(x + 3.5f, y - 1.5f)
            };
            dl->AddPolyline(pts, 3, color, ImDrawFlags_None, 1.5f);
        } else {
            const ImVec2 pts[3] = {
                ImVec2(x - 1.5f, y - 3.5f),
                ImVec2(x + 2.2f, y),
                ImVec2(x - 1.5f, y + 3.5f)
            };
            dl->AddPolyline(pts, 3, color, ImDrawFlags_None, 1.5f);
        }
    }

    std::string TruncateWithEllipsis(std::string_view text, float maxWidth) {
        if (text.empty() || maxWidth <= 0.0f) return {};

        const float fullWidth = ImGui::CalcTextSize(text.data(), text.data() + text.size()).x;
        if (fullWidth <= maxWidth) return std::string(text);

        constexpr std::string_view ellipsis = "...";
        const float ellipsisW = ImGui::CalcTextSize(ellipsis.data(), ellipsis.data() + ellipsis.size()).x;
        if (ellipsisW >= maxWidth) return std::string(ellipsis);

        const float targetW = maxWidth - ellipsisW;
        size_t lo = 0;
        size_t hi = text.size();

        while (lo < hi) {
            const size_t mid = lo + (hi - lo + 1) / 2;
            if (ImGui::CalcTextSize(text.data(), text.data() + mid).x <= targetW)
                lo = mid;
            else
                hi = mid - 1;
        }

        while (lo > 0 && (static_cast<unsigned char>(text[lo]) & 0xC0u) == 0x80u) --lo;

        std::string result;
        result.reserve(lo + ellipsis.size());
        result.append(text.substr(0, lo));
        result.append(ellipsis);
        return result;
    }
}
