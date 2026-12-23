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

#include "TimelineWidgets.h"
#include "Editor/Widgets/Style/DrawPrimitives.h"
#include "Editor/Widgets/Style/EditorTheme.h"
#include "Editor/Widgets/Core/UiContext.h"
#include "Editor/Widgets/Core/UiDrawHelpers.h"
#include "Editor/Widgets/Core/UiText.h"
#include "Editor/Widgets/Utils/UiFormat.h"
#include <algorithm>
#include <cmath>
#include <format>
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

    static std::string FormatRulerTime(float seconds, float majorStep) {
        if (seconds < 0.0f) seconds = 0.0f;
        if (majorStep < 1.0f) {
            if (seconds >= 60.0f) {
                const int mins = static_cast<int>(seconds) / 60;
                const float rem = seconds - static_cast<float>(mins * 60);
                return std::format("{}:{:04.1f}", mins, rem);
            }
            return std::format("{:.2f}s", seconds);
        }
        const int totalSec = static_cast<int>(std::lround(seconds));
        return std::format("{}:{:02d}", totalSec / 60, totalSec % 60);
    }

    static float ComputeNiceStep(float visibleSeconds, float widthPx, float targetPx, bool allowSubSecond) {
        if (widthPx <= 1.0f || visibleSeconds <= 0.0f) return allowSubSecond ? 1.0f : 5.0f;
        const float targetTicks = std::max(2.0f, widthPx / targetPx);
        const float rawStep = visibleSeconds / targetTicks;

        if (allowSubSecond) {
            constexpr float steps[] = {
                0.01f, 0.02f, 0.05f, 0.1f, 0.25f, 0.5f,
                1.0f, 2.0f, 5.0f, 10.0f, 15.0f, 30.0f,
                60.0f, 120.0f, 300.0f, 600.0f
            };
            for (float s : steps) {
                if (s >= rawStep) return s;
            }
            return 600.0f;
        }

        constexpr float steps[] = { 1.0f, 2.0f, 5.0f, 10.0f, 15.0f, 30.0f, 60.0f, 120.0f, 300.0f, 600.0f };
        for (float s : steps) {
            if (s >= rawStep) return s;
        }
        return 600.0f;
    }

    static float LinearToMeterNorm(float linear) {
        if (linear <= 1e-4f) return 0.0f;
        constexpr float minDb = -48.0f;
        const float db = 20.0f * std::log10(linear);
        return std::clamp((db - minDb) / (0.0f - minDb), 0.0f, 1.0f);
    }

    WaveformCanvasWidget::InteractionState& WaveformCanvasWidget::GetState(std::string_view id) {
        static std::unordered_map<uint64_t, InteractionState> s_states;
        return s_states[HashTextKey(id.empty() ? "wave.default" : id)];
    }

    void WaveformCanvasWidget::operator()(const WaveformCanvasProps& props) {
        if (GetContext().Search().IsDryRun()) return;

        const auto& theme = GetTheme();
        const auto& p = theme.palette;
        ImDrawList* dl = ImGui::GetWindowDrawList();

        constexpr float rulerH = 26.0f;
        constexpr float rangeBarH = 18.0f;
        constexpr float meterW = 36.0f;
        constexpr float wavePadX = 10.0f;

        const ImVec2 areaOrigin = ImGui::GetCursorScreenPos();
        const float totalW = std::max(140.0f, ImGui::GetContentRegionAvail().x);
        const float totalH = std::max(90.0f, props.height);

        const float meterReservedW = (props.showLevelMeter && totalW > 240.0f) ? meterW : 0.0f;
        const float waveLeft = areaOrigin.x;
        const float waveW = std::max(60.0f, totalW - meterReservedW);
        const float bodyTop = areaOrigin.y + rulerH;
        const float bodyH = std::max(30.0f, totalH - rulerH - rangeBarH);
        const float bodyBot = bodyTop + bodyH;

        const float maxTime = std::max(0.01f, props.duration);
        const float minSpan = std::min(0.05f, maxTime);
        float viewStart = props.viewStart;
        float viewEnd = props.viewEnd;

        if (viewEnd <= viewStart || viewEnd > maxTime + 1e-3f) {
            viewStart = 0.0f;
            viewEnd = maxTime;
        }
        viewStart = std::clamp(viewStart, 0.0f, std::max(0.0f, maxTime - minSpan));
        viewEnd = std::clamp(viewEnd, viewStart + minSpan, maxTime);

        const auto timeToX = [&](float sec) -> float {
            const float span = std::max(1e-4f, viewEnd - viewStart);
            const float usableW = std::max(1.0f, waveW - wavePadX * 2.0f);
            return waveLeft + wavePadX + ((sec - viewStart) / span) * usableW;
        };

        const auto xToTime = [&](float x) -> float {
            const float span = std::max(1e-4f, viewEnd - viewStart);
            const float usableW = std::max(1.0f, waveW - wavePadX * 2.0f);
            return viewStart + ((x - (waveLeft + wavePadX)) / usableW) * span;
        };

        auto& st = GetState(props.id);
        const ImVec2 mousePos = ImGui::GetMousePos();
        const bool windowHovered = ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);
        const bool inRuler = (mousePos.x >= waveLeft && mousePos.x <= waveLeft + waveW && mousePos.y >= areaOrigin.y && mousePos.y < bodyTop);
        const bool inWaveBody = (mousePos.x >= waveLeft && mousePos.x <= waveLeft + waveW && mousePos.y >= bodyTop && mousePos.y < bodyBot);
        const bool inRangeBar = (mousePos.x >= waveLeft && mousePos.x <= waveLeft + waveW && mousePos.y >= bodyBot && mousePos.y <= bodyBot + rangeBarH);

        bool rangeChanged = false;

        if (windowHovered && ImGui::GetIO().MouseWheel != 0.0f) {
            const float wheel = ImGui::GetIO().MouseWheel;
            if ((inWaveBody && ImGui::GetIO().KeyCtrl) || inRuler || inRangeBar) {
                const float curSpan = viewEnd - viewStart;
                const float zoomFactor = (wheel > 0.0f) ? 0.80f : 1.25f;
                const float newSpan = std::clamp(curSpan * zoomFactor, minSpan, maxTime);

                float pivotT = (viewStart + viewEnd) * 0.5f;
                float ratio = 0.5f;
                if (!inRangeBar) {
                    pivotT = xToTime(mousePos.x);
                    ratio = (curSpan > 1e-5f) ? ((pivotT - viewStart) / curSpan) : 0.5f;
                }

                viewStart = pivotT - ratio * newSpan;
                viewEnd = viewStart + newSpan;
                if (viewStart < 0.0f) {
                    viewStart = 0.0f;
                    viewEnd = std::min(maxTime, newSpan);
                }
                if (viewEnd > maxTime) {
                    viewEnd = maxTime;
                    viewStart = std::max(0.0f, maxTime - newSpan);
                }
                rangeChanged = true;
            }
        }

        if (windowHovered && (inWaveBody || inRuler) && ImGui::IsMouseClicked(ImGuiMouseButton_Middle)) {
            st.isPanning = true;
            st.panStartMouseX = mousePos.x;
            st.panStartViewStart = viewStart;
            st.panStartViewEnd = viewEnd;
        }
        if (st.isPanning) {
            if (ImGui::IsMouseDown(ImGuiMouseButton_Middle)) {
                const float span = st.panStartViewEnd - st.panStartViewStart;
                const float usableW = std::max(1.0f, waveW - wavePadX * 2.0f);
                const float deltaT = ((st.panStartMouseX - mousePos.x) / usableW) * span;
                float ns = st.panStartViewStart + deltaT;
                float ne = st.panStartViewEnd + deltaT;
                if (ns < 0.0f) { ne -= ns; ns = 0.0f; }
                if (ne > maxTime) { ns -= (ne - maxTime); ne = maxTime; }
                viewStart = std::max(0.0f, ns);
                viewEnd = std::min(maxTime, ne);
                rangeChanged = true;
            } else {
                st.isPanning = false;
            }
        }

        if (rangeChanged && props.onViewRangeChange) props.onViewRangeChange(viewStart, viewEnd);

        // 1. Surfaces
        dl->AddRectFilled(areaOrigin, ImVec2(areaOrigin.x + totalW, bodyTop), ToU32(p.bgWindow));
        dl->AddRectFilled(ImVec2(areaOrigin.x, bodyTop), ImVec2(areaOrigin.x + totalW, areaOrigin.y + totalH), ToU32(p.bgInset));
        dl->AddLine(ImVec2(areaOrigin.x, bodyTop), ImVec2(areaOrigin.x + totalW, bodyTop), ToU32(p.borderSubtle), 1.0f);

        // 2. Top time ruler
        const float visibleSpan = viewEnd - viewStart;
        const float majorStep = ComputeNiceStep(visibleSpan, waveW, 90.0f, true);
        constexpr int minorDiv = 5;
        const float minorStep = majorStep / static_cast<float>(minorDiv);
        const float firstMajor = std::max(0.0f, std::floor(viewStart / majorStep) * majorStep);

        dl->PushClipRect(ImVec2(waveLeft, areaOrigin.y), ImVec2(waveLeft + waveW, bodyTop), true);
        {
            ScopedFont mono(theme.fonts.mono);
            const ImU32 tickMajorCol = WithAlphaU32(p.textMuted, 0.65f);
            const ImU32 tickMinorCol = WithAlphaU32(p.textMuted, 0.28f);

            for (float t = firstMajor; t <= viewEnd + majorStep * 0.5f; t += majorStep) {
                if (t > maxTime + 1e-4f) break;
                const float x = std::floor(timeToX(t)) + 0.5f;
                if (x >= waveLeft - 2.0f && x <= waveLeft + waveW + 2.0f) {
                    dl->AddLine(ImVec2(x, bodyTop - 9.0f), ImVec2(x, bodyTop), tickMajorCol, 1.0f);
                    const std::string lbl = FormatRulerTime(t, majorStep);
                    dl->AddText(ImVec2(x + 4.0f, areaOrigin.y + 4.0f), ToU32(p.textMuted), lbl.c_str(), lbl.c_str() + lbl.size());
                }

                for (int m = 1; m < minorDiv; ++m) {
                    const float mt = t + static_cast<float>(m) * minorStep;
                    if (mt > maxTime) break;
                    const float mx = std::floor(timeToX(mt)) + 0.5f;
                    if (mx >= waveLeft && mx <= waveLeft + waveW) {
                        dl->AddLine(ImVec2(mx, bodyTop - 4.0f), ImVec2(mx, bodyTop), tickMinorCol, 1.0f);
                    }
                }
            }
        }
        dl->PopClipRect();

        // 3. Waveform bars
        const int laneCount = props.stereoSplit ? 2 : 1;
        const float laneH = bodyH / static_cast<float>(laneCount);
        const float playheadX = timeToX(props.currentTime);

        dl->PushClipRect(ImVec2(waveLeft, bodyTop), ImVec2(waveLeft + waveW, bodyBot), true);

        const float drawLeft = waveLeft + wavePadX;
        const float drawRight = waveLeft + waveW - wavePadX;
        const float drawW = std::max(1.0f, drawRight - drawLeft);

        const ImU32 playedFillCol   = ToU32(WithAlpha(p.accent, 0.34f));
        const ImU32 playedEdgeCol   = ToU32(p.accentHover);
        const ImU32 unplayedFillCol = ToU32(WithAlpha(p.textMuted, 0.16f));
        const ImU32 unplayedEdgeCol = ToU32(WithAlpha(p.textSecondary, 0.55f));
        const ImU32 zeroLineCol     = WithAlphaU32(p.borderSubtle, 0.70f);
        const ImU32 dbGuideCol      = WithAlphaU32(p.borderSubtle, 0.28f);

        constexpr float barStride = 2.0f;
        const int numCols = std::max(1, static_cast<int>(drawW / barStride));

        for (int lane = 0; lane < laneCount; ++lane) {
            const float laneTop = bodyTop + static_cast<float>(lane) * laneH;
            const float laneMidY = laneTop + laneH * 0.5f;
            const float maxAmpPx = std::max(4.0f, laneH * 0.44f);
            const int chFilter = props.stereoSplit ? lane : -1;

            if (lane > 0) dl->AddLine(ImVec2(waveLeft, laneTop), ImVec2(waveLeft + waveW, laneTop), ToU32(p.borderSubtle), 1.0f);

            if (props.showDbGuides) {
                const float db6Offset = maxAmpPx * 0.5f;
                dl->AddLine(ImVec2(drawLeft, laneMidY - db6Offset), ImVec2(drawRight, laneMidY - db6Offset), dbGuideCol, 1.0f);
                dl->AddLine(ImVec2(drawLeft, laneMidY + db6Offset), ImVec2(drawRight, laneMidY + db6Offset), dbGuideCol, 1.0f);
            }

            dl->AddLine(ImVec2(drawLeft, laneMidY), ImVec2(drawRight, laneMidY), zeroLineCol, 1.0f);

            if (props.sampleRange) {
                for (int c = 0; c < numCols; ++c) {
                    const float x0 = drawLeft + static_cast<float>(c) * barStride;
                    const float x1 = std::min(drawRight, x0 + barStride);
                    const auto [minAmp, maxAmp] = props.sampleRange(xToTime(x0), xToTime(x1), chFilter);

                    const float yTop = laneMidY - std::clamp(maxAmp, -1.0f, 1.0f) * maxAmpPx;
                    const float yBot = laneMidY - std::clamp(minAmp, -1.0f, 1.0f) * maxAmpPx;
                    const float clampedTop = std::min(yTop, laneMidY - 0.5f);
                    const float clampedBot = std::max(yBot, laneMidY + 0.5f);

                    const bool isPlayed = (x0 <= playheadX);
                    const ImU32 fillCol = isPlayed ? playedFillCol : unplayedFillCol;
                    const ImU32 edgeCol = isPlayed ? playedEdgeCol : unplayedEdgeCol;

                    dl->AddRectFilled(ImVec2(x0, clampedTop), ImVec2(std::max(x0 + 1.2f, x1 - 0.5f), clampedBot), fillCol);
                    dl->AddLine(ImVec2(x0, clampedTop), ImVec2(x1, clampedTop), edgeCol, 1.2f);
                    dl->AddLine(ImVec2(x0, clampedBot), ImVec2(x1, clampedBot), edgeCol, 1.2f);
                }
            }

            if (props.stereoSplit) {
                ScopedFont mono(theme.fonts.mono);
                const char* tag = (lane == 0) ? "L" : "R";
                const ImVec2 tMin(waveLeft + 6.0f, laneTop + 5.0f);
                const ImVec2 tMax(tMin.x + 18.0f, tMin.y + 16.0f);
                DrawInsetWell(dl, tMin, tMax, ToU32(p.bgWindow), ToU32(p.borderSubtle), 3.0f);
                const ImVec2 ts = ImGui::CalcTextSize(tag);
                dl->AddText(ImVec2(tMin.x + (18.0f - ts.x) * 0.5f, tMin.y + (16.0f - ts.y) * 0.5f), ToU32(p.textSecondary), tag);
            }
        }

        // Hover crosshair + timestamp pill
        if (windowHovered && inWaveBody && !st.isScrubbing && !st.isPanning) {
            const float hoverT = std::clamp(xToTime(mousePos.x), 0.0f, props.duration);
            const float hx = std::floor(mousePos.x) + 0.5f;
            dl->AddLine(ImVec2(hx, bodyTop), ImVec2(hx, bodyBot), WithAlphaU32(p.textMuted, 0.35f), 1.0f);

            const std::string hLbl = FormatTimecode(hoverT);
            ScopedFont mono(theme.fonts.mono);
            const ImVec2 ts = ImGui::CalcTextSize(hLbl.c_str(), hLbl.c_str() + hLbl.size());
            const float pillW = ts.x + 10.0f;
            const float pillH = ts.y + 6.0f;
            const float px = std::clamp(hx + 6.0f, waveLeft + 4.0f, waveLeft + waveW - pillW - 4.0f);
            const float py = bodyTop + 6.0f;
            dl->AddRectFilled(ImVec2(px, py), ImVec2(px + pillW, py + pillH), ToU32(WithAlpha(p.bgPopup, 0.92f)), 4.0f);
            dl->AddRect(ImVec2(px, py), ImVec2(px + pillW, py + pillH), ToU32(p.borderControl), 4.0f, 0, 1.0f);
            dl->AddText(ImVec2(px + 5.0f, py + 3.0f), ToU32(p.textPrimary), hLbl.c_str(), hLbl.c_str() + hLbl.size());
        }

        dl->PopClipRect();

        // Scrub hit area across ruler + waveform body
        ImGui::SetCursorScreenPos(ImVec2(waveLeft, areaOrigin.y));
        ImGui::InvisibleButton("##WaveScrubHit", ImVec2(waveW, rulerH + bodyH));
        if (ImGui::IsItemActivated()) st.isScrubbing = true;
        if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
            if (props.onDoubleClick) props.onDoubleClick();
            st.isScrubbing = false;
        }
        if (st.isScrubbing) {
            if (ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
                const float t = std::clamp(xToTime(mousePos.x), 0.0f, props.duration);
                if (props.onSeek) props.onSeek(t);
            } else {
                st.isScrubbing = false;
            }
        }

        // 4. Playhead needle + cap
        PlayheadOverlay({
            .x        = playheadX,
            .clipMinX = waveLeft,
            .clipMaxX = waveLeft + waveW,
            .topY     = areaOrigin.y,
            .botY     = bodyBot,
        });

        // 5. Stereo level meter
        if (meterReservedW > 0.0f) RenderLevelMeter(props, waveLeft + waveW, meterReservedW, areaOrigin.y, totalH, rulerH);

        // 6. Range scrollbar
        std::string rangeId(props.id.empty() ? "wave.range" : props.id);
        rangeId.append(".range");
        RangeScrollbar({
            .id          = rangeId,
            .leftX       = waveLeft,
            .width       = waveW,
            .y           = bodyBot,
            .height      = rangeBarH,
            .fullMin     = 0.0f,
            .fullMax     = maxTime,
            .viewStart   = viewStart,
            .viewEnd     = viewEnd,
            .minSpan     = minSpan,
            .centerLabel = std::format("{} - {}", FormatTimecode(viewStart), FormatTimecode(viewEnd)),
            .onChange    = props.onViewRangeChange,
        });
    }

    void WaveformCanvasWidget::RenderLevelMeter(const WaveformCanvasProps& props, float leftX, float width, float topY, float height, float rulerH) {
        const auto& theme = GetTheme();
        const auto& p = theme.palette;
        ImDrawList* dl = ImGui::GetWindowDrawList();

        dl->AddLine(ImVec2(leftX, topY), ImVec2(leftX, topY + height), ToU32(p.borderSubtle), 1.0f);

        {
            ScopedFont mono(theme.fonts.mono);
            const ImVec2 ts = ImGui::CalcTextSize("dB");
            dl->AddText(ImVec2(leftX + (width - ts.x) * 0.5f, topY + (rulerH - ts.y) * 0.5f), ToU32(p.textMuted), "dB");
        }

        const float meterTop = topY + rulerH + 8.0f;
        const float meterBot = topY + height - 22.0f;
        const float meterH = std::max(20.0f, meterBot - meterTop);

        constexpr float padX = 7.0f;
        constexpr float gap = 4.0f;
        const float barW = std::max(4.0f, (width - padX * 2.0f - gap) * 0.5f);

        const float levels[2] = { LinearToMeterNorm(props.liveLevelLeft), LinearToMeterNorm(props.liveLevelRight) };
        const float peaks[2] = { LinearToMeterNorm(props.peakHoldLeft), LinearToMeterNorm(props.peakHoldRight) };
        const char* labels[2] = { "L", "R" };

        for (int ch = 0; ch < 2; ++ch) {
            const float bx = leftX + padX + static_cast<float>(ch) * (barW + gap);
            DrawInsetWell(dl, ImVec2(bx, meterTop), ImVec2(bx + barW, meterBot), ToU32(p.bgDeepest), ToU32(p.borderDark), 2.5f);

            const float fillNorm = levels[ch];
            if (fillNorm > 0.005f) {
                const auto drawZone = [&](float z0, float z1, const ImVec4& col) {
                    const float clampedTop = std::min(fillNorm, z1);
                    if (clampedTop <= z0) return;
                    const float y0 = meterBot - 1.0f - clampedTop * (meterH - 2.0f);
                    const float y1 = meterBot - 1.0f - z0 * (meterH - 2.0f);
                    dl->AddRectFilled(ImVec2(bx + 1.0f, y0), ImVec2(bx + barW - 1.0f, y1), ToU32(col), 1.5f);
                };

                drawZone(0.00f, 0.72f, p.success);
                drawZone(0.72f, 0.90f, p.warning);
                drawZone(0.90f, 1.00f, p.error);
            }

            if (peaks[ch] > 0.02f) {
                const float py = meterBot - 1.0f - peaks[ch] * (meterH - 2.0f);
                const ImVec4 peakCol = (peaks[ch] > 0.90f) ? p.error : (peaks[ch] > 0.72f ? p.warning : p.textPrimary);
                dl->AddLine(ImVec2(bx + 1.0f, py), ImVec2(bx + barW - 1.0f, py), ToU32(peakCol), 1.5f);
            }

            ScopedFont mono(theme.fonts.mono);
            const ImVec2 ls = ImGui::CalcTextSize(labels[ch]);
            dl->AddText(ImVec2(bx + (barW - ls.x) * 0.5f, meterBot + 4.0f), ToU32(p.textMuted), labels[ch]);
        }
    }

    bool& VideoStageWidget::GetScrubState(std::string_view id) {
        static std::unordered_map<uint64_t, bool> s_scrubbing;
        return s_scrubbing[HashTextKey(id.empty() ? "video.default" : id)];
    }

    void VideoStageWidget::operator()(const VideoStageProps& props) {
        if (GetContext().Search().IsDryRun()) return;

        const auto& theme = GetTheme();
        const auto& p = theme.palette;
        ImDrawList* dl = ImGui::GetWindowDrawList();

        constexpr float scrubberH = 44.0f;
        const ImVec2 origin = ImGui::GetCursorScreenPos();
        const float totalW = std::max(140.0f, ImGui::GetContentRegionAvail().x);
        const float totalH = std::max(100.0f, props.height);

        const float stageH = std::max(60.0f, totalH - scrubberH);
        const ImVec2 stageMin = origin;
        const ImVec2 stageMax(origin.x + totalW, origin.y + stageH);

        dl->AddRectFilled(stageMin, stageMax, ToU32(p.bgDeepest));

        if (props.frame != 0) {
            constexpr float pad = 8.0f;
            const float innerW = std::max(16.0f, totalW - pad * 2.0f);
            const float innerH = std::max(16.0f, stageH - pad * 2.0f);

            float drawW = innerW;
            float drawH = innerH;
            if (!props.fillViewport && props.width > 0 && props.heightPx > 0) {
                const float aspect = static_cast<float>(props.width) / static_cast<float>(props.heightPx);
                if (innerW / innerH > aspect) drawW = innerH * aspect;
                else drawH = innerW / aspect;
            }

            const ImVec2 imgMin(std::floor(stageMin.x + (totalW - drawW) * 0.5f), std::floor(stageMin.y + (stageH - drawH) * 0.5f));
            const ImVec2 imgMax(imgMin.x + std::floor(drawW), imgMin.y + std::floor(drawH));

            dl->AddImageRounded(props.frame, imgMin, imgMax, ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f), IM_COL32_WHITE, 4.0f);
            dl->AddRect(imgMin, imgMax, ToU32(p.borderSubtle), 4.0f, 0, 1.0f);

            if (props.showSafeGuides) {
                const float w = imgMax.x - imgMin.x;
                const float h = imgMax.y - imgMin.y;
                dl->AddRect(ImVec2(imgMin.x + w * 0.05f, imgMin.y + h * 0.05f), ImVec2(imgMax.x - w * 0.05f, imgMax.y - h * 0.05f), WithAlphaU32(p.textPrimary, 0.30f), 0.0f, 0, 1.0f);
                dl->AddRect(ImVec2(imgMin.x + w * 0.10f, imgMin.y + h * 0.10f), ImVec2(imgMax.x - w * 0.10f, imgMax.y - h * 0.10f), WithAlphaU32(p.accentHover, 0.35f), 0.0f, 0, 1.0f);
            }

            if (props.showFrameHud) {
                ScopedFont mono(theme.fonts.mono);
                const std::string hud = std::format("Frame #{}  |  {}x{}  |  {:.1f} fps", props.decodedFrameIndex, props.width, props.heightPx, props.frameRate);
                const ImVec2 ts = ImGui::CalcTextSize(hud.c_str(), hud.c_str() + hud.size());
                const ImVec2 hMin(imgMin.x + 8.0f, imgMin.y + 8.0f);
                const ImVec2 hMax(hMin.x + ts.x + 14.0f, hMin.y + ts.y + 8.0f);
                dl->AddRectFilled(hMin, hMax, ToU32(WithAlpha(p.bgDeepest, 0.78f)), 4.0f);
                dl->AddRect(hMin, hMax, ToU32(p.borderSubtle), 4.0f, 0, 1.0f);
                dl->AddText(ImVec2(hMin.x + 7.0f, hMin.y + 4.0f), ToU32(p.textSecondary), hud.c_str(), hud.c_str() + hud.size());
            }
        } else {
            const std::string_view waitMsg = props.decodingText.Resolve();
            const ImVec2 ts = ImGui::CalcTextSize(waitMsg.data(), waitMsg.data() + waitMsg.size());
            dl->AddText(ImVec2(stageMin.x + (totalW - ts.x) * 0.5f, stageMin.y + (stageH - ts.y) * 0.5f), ToU32(p.textMuted), waitMsg.data(), waitMsg.data() + waitMsg.size());
        }

        ImGui::SetCursorScreenPos(stageMin);
        ImGui::InvisibleButton("##VideoStageHit", ImVec2(totalW, stageH));
        if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left) && props.onDoubleClick) {
            props.onDoubleClick();
        }

        RenderScrubber(props, origin.x, totalW, stageMax.y, scrubberH);
    }

    void VideoStageWidget::RenderScrubber(const VideoStageProps& props, float leftX, float width, float topY, float height) {
        const auto& theme = GetTheme();
        const auto& p = theme.palette;
        ImDrawList* dl = ImGui::GetWindowDrawList();

        constexpr float scrubPadX = 12.0f;
        const ImVec2 barMin(leftX, topY);
        const ImVec2 barMax(leftX + width, topY + height);
        dl->AddRectFilled(barMin, barMax, ToU32(p.bgWindow));
        dl->AddLine(ImVec2(leftX, topY), ImVec2(leftX + width, topY), ToU32(p.borderSubtle), 1.0f);

        const float trackLeft = leftX + scrubPadX;
        const float trackRight = leftX + width - scrubPadX;
        const float trackW = std::max(20.0f, trackRight - trackLeft);
        const float maxDur = std::max(0.01f, props.duration);

        const float rulerBot = topY + 20.0f;
        const float trackY = topY + 31.0f;
        constexpr float trackH = 6.0f;

        if (props.duration > 0.0f) {
            const float step = ComputeNiceStep(props.duration, trackW, 95.0f, false);
            ScopedFont mono(theme.fonts.mono);
            const ImU32 tickCol = WithAlphaU32(p.textMuted, 0.55f);

            for (float t = 0.0f; t <= props.duration + 0.01f; t += step) {
                const float norm = std::clamp(t / maxDur, 0.0f, 1.0f);
                const float x = std::floor(trackLeft + norm * trackW) + 0.5f;
                dl->AddLine(ImVec2(x, rulerBot - 5.0f), ImVec2(x, rulerBot), tickCol, 1.0f);
                const std::string lbl = FormatRulerTime(t, 1.0f);
                const ImVec2 ts = ImGui::CalcTextSize(lbl.c_str(), lbl.c_str() + lbl.size());
                if (x + ts.x + 4.0f < trackRight + 6.0f) {
                    dl->AddText(ImVec2(x + 3.0f, topY + 3.0f), ToU32(p.textMuted), lbl.c_str(), lbl.c_str() + lbl.size());
                }
            }
        }

        const ImVec2 railMin(trackLeft, trackY - trackH * 0.5f);
        const ImVec2 railMax(trackRight, trackY + trackH * 0.5f);
        DrawInsetWell(dl, railMin, railMax, ToU32(p.bgDeepest), ToU32(p.borderDark), 3.0f);

        const float progress = (props.duration > 0.0f) ? std::clamp(props.currentTime / maxDur, 0.0f, 1.0f) : 0.0f;
        const float playX = trackLeft + progress * trackW;

        if (playX > trackLeft + 1.0f) {
            dl->AddRectFilled(
                ImVec2(railMin.x + 1.0f, railMin.y + 1.0f),
                ImVec2(std::min(railMax.x - 1.0f, playX), railMax.y - 1.0f),
                ToU32(p.accent),
                2.5f
            );
        }

        const float px = std::floor(playX) + 0.5f;
        dl->AddLine(ImVec2(px, rulerBot - 2.0f), ImVec2(px, trackY + trackH * 0.5f + 2.0f), ToU32(p.accentHover), 1.5f);
        dl->AddCircleFilled(ImVec2(px, trackY), 5.5f, ToU32(p.accentHover));
        dl->AddCircle(ImVec2(px, trackY), 5.5f, ToU32(p.borderDark), 16, 1.0f);

        ImGui::SetCursorScreenPos(barMin);
        ImGui::InvisibleButton("##VideoScrubHit", ImVec2(width, height));
        const ImVec2 mp = ImGui::GetMousePos();
        bool& isScrubbing = GetScrubState(props.id);

        if (props.canSeek) {
            if (ImGui::IsItemHovered() && !isScrubbing) {
                const float hoverNorm = std::clamp((mp.x - trackLeft) / trackW, 0.0f, 1.0f);
                const float hoverT = hoverNorm * props.duration;
                const float hx = std::floor(trackLeft + hoverNorm * trackW) + 0.5f;
                dl->AddLine(ImVec2(hx, topY + 2.0f), ImVec2(hx, barMax.y - 2.0f), WithAlphaU32(p.textMuted, 0.35f), 1.0f);

                ScopedFont mono(theme.fonts.mono);
                const std::string hLbl = FormatTimecode(hoverT);
                const ImVec2 ts = ImGui::CalcTextSize(hLbl.c_str(), hLbl.c_str() + hLbl.size());
                const float pw = ts.x + 10.0f;
                const float ph = ts.y + 6.0f;
                const float pillX = std::clamp(hx - pw * 0.5f, leftX + 4.0f, leftX + width - pw - 4.0f);
                const float pillY = topY - ph - 4.0f;
                dl->AddRectFilled(ImVec2(pillX, pillY), ImVec2(pillX + pw, pillY + ph), ToU32(WithAlpha(p.bgPopup, 0.94f)), 4.0f);
                dl->AddRect(ImVec2(pillX, pillY), ImVec2(pillX + pw, pillY + ph), ToU32(p.borderControl), 4.0f, 0, 1.0f);
                dl->AddText(ImVec2(pillX + 5.0f, pillY + 3.0f), ToU32(p.textPrimary), hLbl.c_str(), hLbl.c_str() + hLbl.size());
            }

            if (ImGui::IsItemActivated()) isScrubbing = true;
            if (isScrubbing) {
                if (ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
                    const float norm = std::clamp((mp.x - trackLeft) / trackW, 0.0f, 1.0f);
                    if (props.onSeek) props.onSeek(norm * props.duration);
                } else {
                    isScrubbing = false;
                }
            }
        } else {
            isScrubbing = false;
        }
    }
}
