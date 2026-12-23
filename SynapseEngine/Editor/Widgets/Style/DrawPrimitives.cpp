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

#include "DrawPrimitives.h"
#include "EditorTheme.h"
#include <algorithm>
#include <cmath>

namespace Syn::UI {

    void DrawSoftShadow(ImDrawList* dl,
                        const ImVec2& min,
                        const ImVec2& max,
                        float rounding,
                        float spread,
                        float offsetY,
                        float opacity)
    {
        if (!dl || spread <= 0.0f || opacity <= 0.0f) return;

        constexpr int kLayers = 4;
        for (int i = 0; i < kLayers; ++i) {
            const float t = static_cast<float>(i + 1) / static_cast<float>(kLayers);
            const float expand = spread * t;
            const float falloff = (1.0f - t * 0.72f);
            const int alpha = static_cast<int>(std::clamp(22.0f * falloff * opacity, 1.0f, 255.0f));

            dl->AddRectFilled(
                ImVec2(min.x - expand, min.y - expand * 0.5f + offsetY),
                ImVec2(max.x + expand, max.y + expand + offsetY),
                IM_COL32(0, 0, 0, alpha),
                rounding + expand * 0.75f
            );
        }
    }

    void DrawVerticalGradientRounded(ImDrawList* dl,
                                     const ImVec2& min,
                                     const ImVec2& max,
                                     ImU32 topCol,
                                     ImU32 botCol,
                                     float rounding,
                                     ImDrawFlags drawFlags)
    {
        if (!dl || max.x <= min.x || max.y <= min.y) return;

        // Draw base rounded shape with average color, then shade vertices cleanly for exact rounded vertical gradient.
        const int vtxStart = dl->VtxBuffer.Size;
        dl->AddRectFilled(min, max, IM_COL32(255, 255, 255, 255), rounding, drawFlags);
        const int vtxEnd = dl->VtxBuffer.Size;

        const ImVec4 cTop = ImGui::ColorConvertU32ToFloat4(topCol);
        const ImVec4 cBot = ImGui::ColorConvertU32ToFloat4(botCol);
        const float height = std::max(1.0f, max.y - min.y);

        for (int i = vtxStart; i < vtxEnd; ++i) {
            ImDrawVert& v = dl->VtxBuffer[i];
            const float vtxAlpha = static_cast<float>((v.col >> IM_COL32_A_SHIFT) & 0xFF) / 255.0f;
            const float t = std::clamp((v.pos.y - min.y) / height, 0.0f, 1.0f);
            const ImVec4 col(
                cTop.x + (cBot.x - cTop.x) * t,
                cTop.y + (cBot.y - cTop.y) * t,
                cTop.z + (cBot.z - cTop.z) * t,
                (cTop.w + (cBot.w - cTop.w) * t) * vtxAlpha
            );
            v.col = ImGui::ColorConvertFloat4ToU32(col);
        }
    }

    void DrawTopHighlight(ImDrawList* dl,
                          const ImVec2& min,
                          const ImVec2& max,
                          float rounding,
                          ImU32 col)
    {
        if (!dl || max.x - min.x <= 4.0f) return;
        const float inset = std::min(rounding * 0.65f, (max.x - min.x) * 0.25f);
        dl->AddLine(
            ImVec2(min.x + inset + 1.0f, min.y + 1.0f),
            ImVec2(max.x - inset - 1.0f, min.y + 1.0f),
            col,
            1.0f
        );
    }

    void DrawBeveledPanel(ImDrawList* dl,
                          const ImVec2& min,
                          const ImVec2& max,
                          ImU32 topCol,
                          ImU32 botCol,
                          ImU32 borderCol,
                          float rounding,
                          ImDrawFlags drawFlags,
                          bool drawTopHighlight)
    {
        if (!dl) return;

        DrawVerticalGradientRounded(dl, min, max, topCol, botCol, rounding, drawFlags);

        if (drawTopHighlight) {
            DrawTopHighlight(dl, min, max, rounding, ToU32(GetTheme().palette.highlightTop));
        }

        if ((borderCol >> 24) > 0) {
            dl->AddRect(min, max, borderCol, rounding, drawFlags, 1.0f);
        }
    }

    void DrawInsetWell(ImDrawList* dl,
                       const ImVec2& min,
                       const ImVec2& max,
                       ImU32 bgCol,
                       ImU32 borderCol,
                       float rounding)
    {
        if (!dl || max.x <= min.x || max.y <= min.y) return;

        const auto& p = GetTheme().palette;

        dl->AddRectFilled(min, max, bgCol, rounding);

        // Subtle inner top shadow for recessed depth
        const float shadowH = std::min(4.0f, (max.y - min.y) * 0.35f);
        DrawVerticalGradientRounded(
            dl,
            ImVec2(min.x + 1.0f, min.y + 1.0f),
            ImVec2(max.x - 1.0f, min.y + 1.0f + shadowH),
            ToU32(p.innerShadowTop),
            IM_COL32(0, 0, 0, 0),
            std::max(0.0f, rounding - 1.0f),
            ImDrawFlags_RoundCornersTop
        );

        // Subtle bottom catch-light
        const float inset = std::min(rounding * 0.65f, (max.x - min.x) * 0.25f);
        dl->AddLine(
            ImVec2(min.x + inset + 1.0f, max.y),
            ImVec2(max.x - inset - 1.0f, max.y),
            ToU32(p.separatorLight),
            1.0f
        );

        dl->AddRect(min, max, borderCol, rounding, 0, 1.0f);
    }

    void DrawEtchedSeparator(ImDrawList* dl, float minX, float maxX, float y) {
        if (!dl || maxX <= minX) return;
        const auto& p = GetTheme().palette;
        dl->AddLine(ImVec2(minX, y), ImVec2(maxX, y), ToU32(p.separatorDark), 1.0f);
        dl->AddLine(ImVec2(minX, y + 1.0f), ImVec2(maxX, y + 1.0f), ToU32(p.separatorLight), 1.0f);
    }

    void DrawTreeBranchLine(ImDrawList* dl,
                            float x,
                            float topY,
                            float botY,
                            float cy,
                            float branchW,
                            ImU32 col,
                            bool connectDown,
                            float rounding)
    {
        if (!dl || cy <= topY || branchW <= 0.0f) return;

        const float sx = std::floor(x) + 0.5f;
        const float sy = std::floor(cy) + 0.5f;
        const float st = std::floor(topY) + 0.5f;
        const float sb = std::floor(botY) + 0.5f;
        const float r = std::clamp(rounding, 0.0f, std::min((sy - st) * 0.5f, branchW * 0.5f));

        if (connectDown && sb > st) {
            dl->AddLine(ImVec2(sx, st), ImVec2(sx, sb), col, 1.0f);
        }

        dl->PathClear();
        if (!connectDown) {
            dl->PathLineTo(ImVec2(sx, st));
        }
        if (r > 0.5f) {
            dl->PathLineTo(ImVec2(sx, sy - r));
            dl->PathArcTo(ImVec2(sx + r, sy - r), r, 3.14159265f, 1.57079632f, 4);
            dl->PathLineTo(ImVec2(sx + branchW, sy));
        } else {
            dl->PathLineTo(ImVec2(sx, sy));
            dl->PathLineTo(ImVec2(sx + branchW, sy));
        }
        dl->PathStroke(col, ImDrawFlags_None, 1.0f);
    }

}
