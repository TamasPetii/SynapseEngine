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

#include "TexturePreview.h"
#include "Editor/Style/DrawPrimitives.h"
#include "Editor/Style/EditorTheme.h"
#include "Editor/Widgets/New/Core/UiContext.h"
#include "Editor/Widgets/New/Core/UiDrawHelpers.h"
#include <algorithm>

namespace Syn::UI
{
    void TexturePreviewWidget::operator()(const TexturePreviewProps& props) {
        if (GetContext().Search().IsDryRun()) return;

        const auto& theme = GetTheme();
        const auto& p = theme.palette;

        const float availW = std::max(40.0f, ImGui::GetContentRegionAvail().x);
        const float boxH = std::max(40.0f, props.maxHeight);
        const ImVec2 boxMin = ImGui::GetCursorScreenPos();
        const ImVec2 boxMax(boxMin.x + availW, boxMin.y + boxH);
        ImGui::Dummy(ImVec2(availW, boxH));

        ImDrawList* dl = ImGui::GetWindowDrawList();
        DrawInsetWell(dl, boxMin, boxMax, ToU32(p.bgInset), ToU32(p.borderDark), theme.metrics.insetRounding);

        if (props.texture == 0) {
            DrawCenteredGlyph(dl, boxMin, boxMax, props.emptyIcon, ToU32(p.textMuted), 34.0f);
            return;
        }

        constexpr float pad = 6.0f;
        const float innerW = std::max(1.0f, availW - pad * 2.0f);
        const float innerH = std::max(1.0f, boxH - pad * 2.0f);
        const float aspect = std::max(0.01f, props.aspectRatio);

        float drawW = innerW;
        float drawH = drawW / aspect;
        if (drawH > innerH) {
            drawH = innerH;
            drawW = drawH * aspect;
        }

        const ImVec2 imgMin(boxMin.x + (availW - drawW) * 0.5f, boxMin.y + (boxH - drawH) * 0.5f);
        const ImVec2 imgMax(imgMin.x + drawW, imgMin.y + drawH);

        if (props.showCheckerboard) DrawCheckerboard(dl, imgMin, imgMax, props.checkerCellSize, 3.0f);
        dl->AddImageRounded(props.texture, imgMin, imgMax, props.uv0, props.uv1, ToU32(props.tint), 3.0f);
        dl->AddRect(imgMin, imgMax, ToU32(p.borderSubtle), 3.0f, 0, 1.0f);
    }
}
