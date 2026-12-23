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

#include "TimelineWidgets.h"
#include "Editor/Style/EditorTheme.h"
#include "Editor/Widgets/New/Core/UiContext.h"
#include "Editor/Widgets/New/Core/UiDrawHelpers.h"
#include "Editor/Widgets/New/Core/UiText.h"
#include <algorithm>
#include <cmath>
#include <unordered_map>

namespace Syn::UI
{
    RangeScrollbarWidget::DragState& RangeScrollbarWidget::GetDragState(std::string_view id) {
        static std::unordered_map<uint64_t, DragState> s_states;
        return s_states[HashTextKey(id.empty() ? "range.default" : id)];
    }

    bool RangeScrollbarWidget::operator()(const RangeScrollbarProps& props) {
        if (GetContext().Search().IsDryRun()) return false;

        const auto& theme = GetTheme();
        const auto& p = theme.palette;
        ImDrawList* dl = ImGui::GetWindowDrawList();

        const float fullSpan = std::max(0.001f, props.fullMax - props.fullMin);
        const ImVec2 barMin(props.leftX, props.y);
        const ImVec2 barMax(props.leftX + props.width, props.y + props.height);

        dl->AddRectFilled(barMin, barMax, ToU32(p.bgInset));
        dl->AddLine(ImVec2(props.leftX, props.y), ImVec2(props.leftX + props.width, props.y), ToU32(p.borderSubtle), 1.0f);

        constexpr float trackPad = 4.0f;
        const float trackLeft = props.leftX + trackPad;
        const float trackW = std::max(20.0f, props.width - trackPad * 2.0f);

        float nextStart = props.viewStart;
        float nextEnd = props.viewEnd;

        const float t0 = std::clamp((nextStart - props.fullMin) / fullSpan, 0.0f, 1.0f);
        const float t1 = std::clamp((nextEnd - props.fullMin) / fullSpan, t0, 1.0f);

        const float handleMinX = trackLeft + t0 * trackW;
        const float handleMaxX = std::max(handleMinX + 22.0f, trackLeft + t1 * trackW);
        const ImVec2 hMin(handleMinX, props.y + 3.0f);
        const ImVec2 hMax(std::min(trackLeft + trackW, handleMaxX), props.y + props.height - 3.0f);

        const ImVec2 mp = ImGui::GetMousePos();
        const bool overBar = ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem)
            && mp.x >= barMin.x && mp.x <= barMax.x && mp.y >= barMin.y && mp.y <= barMax.y;
        const bool overLeftGrip  = overBar && std::abs(mp.x - hMin.x) <= 6.0f;
        const bool overRightGrip = overBar && std::abs(mp.x - hMax.x) <= 6.0f;
        const bool overBody      = overBar && mp.x > hMin.x + 6.0f && mp.x < hMax.x - 6.0f;

        auto& drag = GetDragState(props.id);
        if (overLeftGrip || overRightGrip || drag.mode == 2 || drag.mode == 3) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);

        if (overBar && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
            drag.startMouseX = mp.x;
            drag.startViewStart = nextStart;
            drag.startViewEnd = nextEnd;

            if (overLeftGrip) drag.mode = 2;
            else if (overRightGrip) drag.mode = 3;
            else if (overBody) drag.mode = 1;
        }

        bool changed = false;
        if (drag.mode != 0) {
            if (ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
                const float delta = ((mp.x - drag.startMouseX) / trackW) * fullSpan;
                const float minSpan = std::min(props.minSpan, fullSpan);

                if (drag.mode == 1) {
                    const float span = drag.startViewEnd - drag.startViewStart;
                    nextStart = std::clamp(drag.startViewStart + delta, props.fullMin, props.fullMax - span);
                    nextEnd = nextStart + span;
                } else if (drag.mode == 2) {
                    nextStart = std::clamp(drag.startViewStart + delta, props.fullMin, nextEnd - minSpan);
                } else if (drag.mode == 3) {
                    nextEnd = std::clamp(drag.startViewEnd + delta, nextStart + minSpan, props.fullMax);
                }

                changed = (std::abs(nextStart - props.viewStart) > 1e-5f || std::abs(nextEnd - props.viewEnd) > 1e-5f);
            } else {
                drag.mode = 0;
            }
        }

        const ImU32 handleCol = ToU32((drag.mode != 0 || overBody || overLeftGrip || overRightGrip) ? p.bgSurfaceHover : p.bgControl);
        dl->AddRectFilled(hMin, hMax, handleCol, 4.0f);
        dl->AddRect(hMin, hMax, ToU32(p.borderSubtle), 4.0f, 0, 1.0f);

        dl->AddRectFilled(ImVec2(hMin.x + 2.0f, hMin.y + 2.5f), ImVec2(hMin.x + 4.5f, hMax.y - 2.5f), ToU32(p.textMuted), 1.0f);
        dl->AddRectFilled(ImVec2(hMax.x - 4.5f, hMin.y + 2.5f), ImVec2(hMax.x - 2.0f, hMax.y - 2.5f), ToU32(p.textMuted), 1.0f);

        if (!props.centerLabel.empty()) {
            ScopedFont mono(theme.fonts.mono);
            const ImVec2 ts = ImGui::CalcTextSize(props.centerLabel.c_str(), props.centerLabel.c_str() + props.centerLabel.size());
            if ((hMax.x - hMin.x) > ts.x + 24.0f) {
                dl->AddText(ImVec2((hMin.x + hMax.x - ts.x) * 0.5f, props.y + (props.height - ts.y) * 0.5f), ToU32(p.textMuted), props.centerLabel.c_str(), props.centerLabel.c_str() + props.centerLabel.size());
            }
        }

        if (changed && props.onChange) props.onChange(nextStart, nextEnd);
        return changed;
    }

    void PlayheadOverlayWidget::operator()(const PlayheadOverlayProps& props) {
        if (GetContext().Search().IsDryRun()) return;
        if (props.x < props.clipMinX - 8.0f || props.x > props.clipMaxX + 8.0f) return;

        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->PushClipRect(ImVec2(props.clipMinX, props.topY), ImVec2(props.clipMaxX, props.botY), true);
        DrawPlayheadNeedle(dl, props.x, props.topY, props.botY);
        dl->PopClipRect();
    }
}
