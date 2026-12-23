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

#include "ProgressBar.h"
#include "Editor/Widgets/Style/DrawPrimitives.h"
#include "Editor/Widgets/Style/EditorTheme.h"
#include "Editor/Widgets/Core/UiContext.h"
#include <algorithm>

namespace Syn::UI
{
    void ProgressBarWidget::operator()(const ProgressBarProps& props) {
        if (GetContext().Search().IsDryRun()) return;

        const auto& theme = GetTheme();
        const auto& p = theme.palette;

        const float w = (props.width < 0.0f) ? std::max(1.0f, ImGui::GetContentRegionAvail().x) : props.width;
        const float h = (props.height > 0.0f) ? props.height : 16.0f;
        const ImVec2 min = ImGui::GetCursorScreenPos();
        const ImVec2 max(min.x + w, min.y + h);
        ImGui::Dummy(ImVec2(w, h));

        ImDrawList* dl = ImGui::GetWindowDrawList();
        const float rounding = std::min(theme.metrics.controlRounding, h * 0.5f);
        DrawInsetWell(dl, min, max, ToU32(p.bgInset), ToU32(p.borderDark), rounding);

        const float innerW = (w - 2.0f) * std::clamp(props.fraction, 0.0f, 1.0f);
        if (innerW > 1.5f) {
            const ImVec4 base = props.fillColor.value_or(p.accent);
            const ImVec4 top(std::min(1.0f, base.x * 1.15f), std::min(1.0f, base.y * 1.15f), std::min(1.0f, base.z * 1.15f), base.w);
            const ImVec4 bot(base.x * 0.80f, base.y * 0.80f, base.z * 0.80f, base.w);

            DrawVerticalGradientRounded(
                dl,
                ImVec2(min.x + 1.0f, min.y + 1.0f),
                ImVec2(min.x + 1.0f + innerW, max.y - 1.0f),
                ToU32(top),
                ToU32(bot),
                std::max(0.0f, rounding - 1.0f),
                ImDrawFlags_RoundCornersAll
            );
        }

        const std::string_view overlay = props.overlay.Resolve();
        if (!overlay.empty()) {
            const ImVec2 textSize = ImGui::CalcTextSize(overlay.data(), overlay.data() + overlay.size());
            const ImVec2 textPos(min.x + (w - textSize.x) * 0.5f, min.y + (h - textSize.y) * 0.5f);
            dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), textPos, ToU32(p.textPrimary), overlay.data(), overlay.data() + overlay.size());
        }
    }
}
