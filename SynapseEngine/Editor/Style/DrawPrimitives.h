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

#pragma once
#include <imgui.h>

namespace Syn::UI {

    // Draws a smooth multi-layered ambient + drop shadow behind a rounded rectangle.
    void DrawSoftShadow(ImDrawList* dl,
                        const ImVec2& min,
                        const ImVec2& max,
                        float rounding,
                        float spread = 4.0f,
                        float offsetY = 2.0f,
                        float opacity = 1.0f);

    // Draws a vertical linear gradient inside a rounded rectangle (approximated cleanly with clipped strips or multicolor rect).
    void DrawVerticalGradientRounded(ImDrawList* dl,
                                     const ImVec2& min,
                                     const ImVec2& max,
                                     ImU32 topCol,
                                     ImU32 botCol,
                                     float rounding,
                                     ImDrawFlags drawFlags = ImDrawFlags_RoundCornersAll);

    // Draws a crisp 1px Qt-style top specular bevel highlight inside a rounded rectangle.
    void DrawTopHighlight(ImDrawList* dl,
                          const ImVec2& min,
                          const ImVec2& max,
                          float rounding,
                          ImU32 col);

    // Draws a Qt-style elevated beveled panel (vertical gradient + 1px top highlight + dark outer border).
    void DrawBeveledPanel(ImDrawList* dl,
                          const ImVec2& min,
                          const ImVec2& max,
                          ImU32 topCol,
                          ImU32 botCol,
                          ImU32 borderCol,
                          float rounding,
                          ImDrawFlags drawFlags = ImDrawFlags_RoundCornersAll,
                          bool drawTopHighlight = true);

    // Draws a Qt-style recessed inset well (dark fill + subtle top inner shadow + crisp outline).
    void DrawInsetWell(ImDrawList* dl,
                       const ImVec2& min,
                       const ImVec2& max,
                       ImU32 bgCol,
                       ImU32 borderCol,
                       float rounding);

    // Draws a subtle 2px Qt etched horizontal separator (1px dark groove + 1px soft bottom catch-light).
    void DrawEtchedSeparator(ImDrawList* dl, float minX, float maxX, float y);

    // Draws a clean continuous 1px tree-hierarchy branch line with a smooth rounded bottom-left elbow.
    // When connectDown is true, extends the vertical spine all the way to botY for unbroken sibling lines.
    void DrawTreeBranchLine(ImDrawList* dl,
                            float x,
                            float topY,
                            float botY,
                            float cy,
                            float branchW,
                            ImU32 col,
                            bool connectDown = false,
                            float rounding = 3.0f);

}
