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
#include <string>
#include <string_view>

namespace Syn::UI
{
    void DrawCenteredGlyph(ImDrawList* dl, const ImVec2& min, const ImVec2& max, const char* glyph, ImU32 color, float fontSize = 0.0f, float yOffset = 0.0f, bool dropShadow = false);
    void DrawCheckerboard(ImDrawList* dl, const ImVec2& min, const ImVec2& max, float cellSize = 8.0f, float rounding = 0.0f);
    void DrawPlayheadNeedle(ImDrawList* dl, float x, float topY, float botY);
    void DrawDiamond(ImDrawList* dl, const ImVec2& center, float radius, ImU32 fillCol, ImU32 borderCol);
    void DrawChevron(ImDrawList* dl, float cx, float cy, bool expanded, ImU32 color);
    std::string TruncateWithEllipsis(std::string_view text, float maxWidth);
}
