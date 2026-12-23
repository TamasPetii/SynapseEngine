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

#include "AnimationSequencerView.h"
#include "Editor/Manager/EditorIcons.h"
#include "Editor/Widgets/Style/EditorTheme.h"
#include "Editor/Widgets/Style/DrawPrimitives.h"
#include "Editor/Widgets/UiWidgets.h"

#include <imgui.h>
#include <algorithm>
#include <cmath>
#include <format>

namespace Syn {
    namespace {
        constexpr float kRulerH = 28.0f;
        constexpr float kRangeBarH = 18.0f;
        constexpr float kRowH = 26.0f;
        constexpr float kSplitterW = 5.0f;

        void BeginStyledPopup() {
            const auto& p = Syn::UI::GetTheme().palette;
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.0f, 9.0f));
            ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 7.0f);
            ImGui::PushStyleColor(ImGuiCol_PopupBg, p.bgPopup);
            ImGui::PushStyleColor(ImGuiCol_Border, p.borderControl);
        }

        void EndStyledPopup() {
            ImGui::PopStyleColor(2);
            ImGui::PopStyleVar(2);
        }

        int32_t ComputeNiceTickStep(float visibleFrames, float timelineWidth) {
            if (timelineWidth <= 1.0f || visibleFrames <= 0.0f) return 10;
            const float targetMajorTicks = std::max(2.0f, timelineWidth / 85.0f);
            const float rawStep = visibleFrames / targetMajorTicks;
            constexpr int32_t kSteps[] = { 1, 2, 5, 10, 20, 25, 50, 100, 200, 250, 500, 1000, 2000, 5000 };
            for (int32_t s : kSteps) {
                if (static_cast<float>(s) >= rawStep) return s;
            }
            return 10000;
        }

        void DrawDiamond(ImDrawList* dl, ImVec2 center, float radius, ImU32 fillCol, ImU32 borderCol) {
            const ImVec2 pts[4] = {
                ImVec2(center.x, center.y - radius),
                ImVec2(center.x + radius, center.y),
                ImVec2(center.x, center.y + radius),
                ImVec2(center.x - radius, center.y)
            };
            dl->AddConvexPolyFilled(pts, 4, fillCol);
            dl->AddPolyline(pts, 4, borderCol, ImDrawFlags_Closed, 1.15f);
        }

        ImVec4 GetChannelAccentColor(AnimationChannelType channel) {
            const auto& p = Syn::UI::GetTheme().palette;
            switch (channel) {
                case AnimationChannelType::Position: return p.axisX;
                case AnimationChannelType::Rotation: return p.axisY;
                case AnimationChannelType::Scale:    return p.axisZ;
                default:                             return p.textSecondary;
            }
        }

        const char* GetChannelLabel(AnimationChannelType channel) {
            switch (channel) {
                case AnimationChannelType::Position: return "Position";
                case AnimationChannelType::Rotation: return "Rotation";
                case AnimationChannelType::Scale:    return "Scale";
                default:                             return "";
            }
        }
    }

    void AnimationSequencerView::ResetViewRange(const AnimationSequencerState& state) {
        _viewStartFrame = static_cast<float>(state.startFrame);
        _viewEndFrame = static_cast<float>(std::max(state.startFrame + 1, state.endFrame));
        _scrollY = 0.0f;
    }

    float AnimationSequencerView::FrameToX(float frame, float timelineLeft, float timelineWidth) const {
        const float span = std::max(1.0f, _viewEndFrame - _viewStartFrame);
        const float pad = 10.0f;
        const float usableW = std::max(1.0f, timelineWidth - pad * 2.0f);
        return timelineLeft + pad + ((frame - _viewStartFrame) / span) * usableW;
    }

    float AnimationSequencerView::XToFrame(float x, float timelineLeft, float timelineWidth) const {
        const float span = std::max(1.0f, _viewEndFrame - _viewStartFrame);
        const float pad = 10.0f;
        const float usableW = std::max(1.0f, timelineWidth - pad * 2.0f);
        return _viewStartFrame + ((x - (timelineLeft + pad)) / usableW) * span;
    }

    void AnimationSequencerView::Draw(AnimationSequencerViewModel& vm) {
        const AnimationSequencerState& state = vm.GetState();

        if (_lastAnimationId != state.activeAnimationId) {
            _lastAnimationId = state.activeAnimationId;
            _isDraggingKey = false;
            _isScrubbing = false;
            _isPanning = false;
            _rangeDragMode = 0;
            ResetViewRange(state);
        }

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));
        const ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;

        if (ImGui::Begin(SYN_ICON_CLOCK " Sequencer", nullptr, windowFlags)) {
            RenderTransportBar(vm, state);
            ImGui::Spacing();

            UI::Card({
                .title = UI::Raw("Timeline"),
                .id    = "seq.timeline",
                .icon  = UI::Icon::Film,
            }, [&] {
                const float areaH = UI::RemainingHeight(12.0f, 120.0f);

                UI::InsetPanel({
                    .id      = "seq.inset",
                    .size    = ImVec2(0.0f, areaH),
                    .padding = ImVec2(0.0f, 0.0f),
                    .flags   = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse,
                }, [&] {
                    if (state.hasAnimation && !state.tracks.empty()) {
                        RenderTimelineArea(vm, state, areaH);
                    } else {
                        UI::EmptyState({
                            .icon  = UI::Icon::Film,
                            .title = UI::Raw("Select an animation to inspect and edit its timeline tracks."),
                        });
                    }
                });
            });
        }

        ImGui::End();
        ImGui::PopStyleVar();
    }

    void AnimationSequencerView::RenderTransportBar(AnimationSequencerViewModel& vm, const AnimationSequencerState& state) {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;
        const float barH = ImGui::GetFrameHeight();
        const float btnW = barH + 2.0f;
        constexpr float kGap = 3.0f;

        ImGui::BeginChild("##SeqTransportBar", ImVec2(0.0f, barH), false,
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

        ImGui::BeginDisabled(!state.hasAnimation);

        UI::IconButton({
            .id      = "seq.first",
            .icon    = UI::Icon::FastBackward,
            .tooltip = UI::Raw("First Frame"),
            .width   = btnW,
            .height  = barH,
            .onClick = [&] { vm.Dispatch(SequencerScrubFrameIntent{ state.startFrame, true }); },
        });
        ImGui::SameLine(0.0f, kGap);
        UI::IconButton({
            .id      = "seq.prev",
            .icon    = UI::Icon::StepBackward,
            .tooltip = UI::Raw("Previous Frame"),
            .width   = btnW,
            .height  = barH,
            .onClick = [&] { vm.Dispatch(SequencerStepFrameIntent{ -1 }); },
        });
        ImGui::SameLine(0.0f, kGap);
        UI::IconButton({
            .id        = "seq.play",
            .icon      = state.isPlaying ? UI::Icon::Pause : UI::Icon::Play,
            .tooltip   = UI::Raw(state.isPlaying ? "Pause" : "Play"),
            .width     = btnW,
            .height    = barH,
            .iconColor = state.isPlaying ? std::optional<ImVec4>(p.success) : std::nullopt,
            .onClick   = [&] { vm.Dispatch(SequencerTogglePlayIntent{}); },
        });
        ImGui::SameLine(0.0f, kGap);
        UI::IconButton({
            .id      = "seq.stop",
            .icon    = UI::Icon::Stop,
            .tooltip = UI::Raw("Stop & Rewind"),
            .width   = btnW,
            .height  = barH,
            .onClick = [&] { vm.Dispatch(SequencerStopIntent{}); },
        });
        ImGui::SameLine(0.0f, kGap);
        UI::IconButton({
            .id      = "seq.next",
            .icon    = UI::Icon::StepForward,
            .tooltip = UI::Raw("Next Frame"),
            .width   = btnW,
            .height  = barH,
            .onClick = [&] { vm.Dispatch(SequencerStepFrameIntent{ 1 }); },
        });
        ImGui::SameLine(0.0f, kGap);
        UI::IconButton({
            .id      = "seq.last",
            .icon    = UI::Icon::FastForward,
            .tooltip = UI::Raw("Last Frame"),
            .width   = btnW,
            .height  = barH,
            .onClick = [&] { vm.Dispatch(SequencerScrubFrameIntent{ state.endFrame, true }); },
        });

        // Frame scrubber & time readout
        ImGui::SameLine(0.0f, 10.0f);
        {
            Syn::UI::ScopedFont mono(theme.fonts.mono);
            int32_t frameVal = state.currentFrame;
            ImGui::SetNextItemWidth(74.0f);
            if (ImGui::DragInt("##SeqFrameDrag", &frameVal, 1.0f, state.startFrame, std::max(state.startFrame, state.endFrame), "%d f")) {
                vm.Dispatch(SequencerScrubFrameIntent{ frameVal, true });
            }
            if (ImGui::IsItemHovered()) {
                ImGui::SetTooltip("Current frame (drag to scrub)");
            }

            ImGui::SameLine(0.0f, 6.0f);
            ImGui::AlignTextToFramePadding();
            ImGui::TextColored(p.textMuted, "/ %d  (%.2fs / %.2fs)", state.endFrame, state.currentTime, state.duration);
        }

        // Speed selector
        ImGui::SameLine(0.0f, 10.0f);
        ImGui::SetNextItemWidth(68.0f);
        const std::string speedLabel = std::format("{:.2g}x", state.playbackSpeed);
        if (ImGui::BeginCombo("##SeqSpeed", speedLabel.c_str(), ImGuiComboFlags_NoArrowButton)) {
            constexpr float kSpeeds[] = { 0.25f, 0.5f, 1.0f, 1.5f, 2.0f };
            for (float spd : kSpeeds) {
                const bool isSel = (std::abs(state.playbackSpeed - spd) < 0.01f);
                const std::string opt = std::format("{:.2g}x", spd);
                if (ImGui::Selectable(opt.c_str(), isSel)) {
                    vm.Dispatch(SequencerSetSpeedIntent{ spd });
                }
                if (isSel) ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Playback speed");
        }

        // Track controls + search + right-aligned actions
        ImGui::SameLine(0.0f, 10.0f);
        UI::IconButton({
            .id      = "seq.expand",
            .icon    = UI::Icon::ExpandAll,
            .tooltip = UI::Raw("Expand All Tracks"),
            .width   = btnW,
            .height  = barH,
            .onClick = [&] { vm.Dispatch(SequencerExpandAllIntent{}); },
        });
        ImGui::SameLine(0.0f, kGap);
        UI::IconButton({
            .id      = "seq.collapse",
            .icon    = UI::Icon::CollapseAll,
            .tooltip = UI::Raw("Collapse All Tracks"),
            .width   = btnW,
            .height  = barH,
            .onClick = [&] { vm.Dispatch(SequencerCollapseAllIntent{}); },
        });

        ImGui::SameLine(0.0f, 6.0f);
        const float rightBtnsW = (btnW * 2.0f) + kGap + 6.0f;
        const float availForSearch = ImGui::GetContentRegionAvail().x - rightBtnsW;
        if (availForSearch >= 70.0f) {
            UI::SearchBar({
                .id          = "seq.search",
                .value       = state.searchQuery,
                .placeholder = UI::Raw("Filter tracks..."),
                .width       = availForSearch,
                .onChange    = [&](std::string q) { vm.Dispatch(SequencerSetSearchIntent{ std::move(q) }); },
            });
            ImGui::SameLine(0.0f, 6.0f);
        }

        const bool canAddKey = (state.selectedTrackIndex >= 0);
        UI::IconButton({
            .id       = "seq.add_key",
            .icon     = UI::Icon::Plus,
            .tooltip  = UI::Raw("Insert Keyframe at Playhead"),
            .disabled = !canAddKey,
            .width    = btnW,
            .height   = barH,
            .onClick  = [&] {
                const AnimationChannelType ch = (state.selectedChannel != AnimationChannelType::None)
                    ? state.selectedChannel
                    : AnimationChannelType::Position;
                vm.Dispatch(SequencerInsertKeyframeIntent{ state.selectedTrackIndex, ch, state.currentFrame });
            },
        });

        ImGui::SameLine(0.0f, kGap);
        UI::IconButton({
            .id      = "seq.fit",
            .icon    = UI::Icon::FitView,
            .tooltip = UI::Raw("Fit Timeline Range"),
            .width   = btnW,
            .height  = barH,
            .onClick = [&] { ResetViewRange(state); },
        });

        ImGui::EndDisabled();
        ImGui::EndChild();
    }

    void AnimationSequencerView::RenderTimelineArea(AnimationSequencerViewModel& vm, const AnimationSequencerState& state, float height) {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;
        ImDrawList* dl = ImGui::GetWindowDrawList();

        const ImVec2 areaOrigin = ImGui::GetCursorScreenPos();
        const float totalW = std::max(200.0f, ImGui::GetContentRegionAvail().x);
        const float totalH = std::max(100.0f, height);

        _leftPaneWidth = std::clamp(_leftPaneWidth, 140.0f, std::max(160.0f, totalW * 0.45f));
        const float timelineLeft = areaOrigin.x + _leftPaneWidth + kSplitterW;
        const float timelineW = std::max(60.0f, totalW - _leftPaneWidth - kSplitterW);
        const float bodyTop = areaOrigin.y + kRulerH;
        const float bodyH = std::max(24.0f, totalH - kRulerH - kRangeBarH);
        const float bodyBot = bodyTop + bodyH;

        // Build flat visible row list (O(tracks), fast!)
        std::vector<FlatTimelineRow> rows;
        rows.reserve(state.visibleTrackIndices.size() * 4);
        for (uint32_t tIdx : state.visibleTrackIndices) {
            const auto& track = state.tracks[tIdx];
            rows.push_back({ tIdx, AnimationChannelType::None });
            if (track.isExpanded) {
                rows.push_back({ tIdx, AnimationChannelType::Position });
                rows.push_back({ tIdx, AnimationChannelType::Rotation });
                rows.push_back({ tIdx, AnimationChannelType::Scale });
            }
        }

        const float totalContentH = static_cast<float>(rows.size()) * kRowH;
        const float maxScrollY = std::max(0.0f, totalContentH - bodyH);
        _scrollY = std::clamp(_scrollY, 0.0f, maxScrollY);

        // Ensure view range is valid
        const float minFrame = static_cast<float>(state.startFrame);
        const float maxFrame = static_cast<float>(std::max(state.startFrame + 1, state.endFrame));
        if (_viewEndFrame <= _viewStartFrame) {
            _viewStartFrame = minFrame;
            _viewEndFrame = maxFrame;
        }
        _viewStartFrame = std::clamp(_viewStartFrame, minFrame, maxFrame - 1.0f);
        _viewEndFrame = std::clamp(_viewEndFrame, _viewStartFrame + 1.0f, maxFrame);

        const ImVec2 mousePos = ImGui::GetMousePos();
        const bool inLeftPane = (mousePos.x >= areaOrigin.x && mousePos.x < areaOrigin.x + _leftPaneWidth &&
                                 mousePos.y >= bodyTop && mousePos.y < bodyBot);
        const bool inTimelineBody = (mousePos.x >= timelineLeft && mousePos.x <= areaOrigin.x + totalW &&
                                     mousePos.y >= bodyTop && mousePos.y < bodyBot);
        const bool inRuler = (mousePos.x >= timelineLeft && mousePos.x <= areaOrigin.x + totalW &&
                              mousePos.y >= areaOrigin.y && mousePos.y < bodyTop);
        const bool inRangeBar = (mousePos.x >= timelineLeft && mousePos.x <= areaOrigin.x + totalW &&
                                 mousePos.y >= bodyBot && mousePos.y <= bodyBot + kRangeBarH);
        const bool windowHovered = ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);

        // Mouse wheel: vertical scroll OR Ctrl+Wheel zoom (or plain wheel over top ruler / bottom range bar)
        if (windowHovered && ImGui::GetIO().MouseWheel != 0.0f) {
            const float wheel = ImGui::GetIO().MouseWheel;
            if ((inTimelineBody && ImGui::GetIO().KeyCtrl) || inRuler || inRangeBar) {
                const float zoomFactor = (wheel > 0.0f) ? 0.82f : 1.22f;
                const float curSpan = _viewEndFrame - _viewStartFrame;
                const float minSpan = std::min(10.0f, maxFrame - minFrame);
                const float newSpan = std::clamp(curSpan * zoomFactor, std::max(1.0f, minSpan), maxFrame - minFrame);

                float pivotFrame = (_viewStartFrame + _viewEndFrame) * 0.5f;
                float ratio = 0.5f;
                if (!inRangeBar) {
                    pivotFrame = XToFrame(mousePos.x, timelineLeft, timelineW);
                    ratio = (curSpan > 1e-4f) ? ((pivotFrame - _viewStartFrame) / curSpan) : 0.5f;
                }

                _viewStartFrame = pivotFrame - ratio * newSpan;
                _viewEndFrame = _viewStartFrame + newSpan;
                if (_viewStartFrame < minFrame) {
                    _viewStartFrame = minFrame;
                    _viewEndFrame = std::min(maxFrame, _viewStartFrame + newSpan);
                }
                if (_viewEndFrame > maxFrame) {
                    _viewEndFrame = maxFrame;
                    _viewStartFrame = std::max(minFrame, _viewEndFrame - newSpan);
                }
            } else if (inLeftPane || inTimelineBody) {
                _scrollY = std::clamp(_scrollY - wheel * kRowH * 2.5f, 0.0f, maxScrollY);
            }
        }

        // Middle-mouse horizontal pan
        if (windowHovered && (inTimelineBody || inRuler) && ImGui::IsMouseClicked(ImGuiMouseButton_Middle)) {
            _isPanning = true;
            _panStartMouseX = mousePos.x;
            _panStartViewStart = _viewStartFrame;
            _panStartViewEnd = _viewEndFrame;
        }
        if (_isPanning) {
            if (ImGui::IsMouseDown(ImGuiMouseButton_Middle)) {
                const float span = _panStartViewEnd - _panStartViewStart;
                const float usableW = std::max(1.0f, timelineW - 20.0f);
                const float deltaFrames = ((_panStartMouseX - mousePos.x) / usableW) * span;
                float newStart = _panStartViewStart + deltaFrames;
                float newEnd = _panStartViewEnd + deltaFrames;
                if (newStart < minFrame) {
                    newEnd += (minFrame - newStart);
                    newStart = minFrame;
                }
                if (newEnd > maxFrame) {
                    newStart -= (newEnd - maxFrame);
                    newEnd = maxFrame;
                }
                _viewStartFrame = std::max(minFrame, newStart);
                _viewEndFrame = std::min(maxFrame, newEnd);
            } else {
                _isPanning = false;
            }
        }

        // 1. Background regions (unified warm-dark inset matching Skeleton Nodes & Entity Hierarchy)
        dl->AddRectFilled(areaOrigin, ImVec2(areaOrigin.x + totalW, bodyTop), Syn::UI::ToU32(p.bgWindow));
        dl->AddRectFilled(ImVec2(areaOrigin.x, bodyTop), ImVec2(areaOrigin.x + totalW, areaOrigin.y + totalH), Syn::UI::ToU32(p.bgInset));

        // Left header corner ("Tracks")
        {
            Syn::UI::ScopedFont hdrFont(theme.fonts.semiBold);
            const std::string hdrText = std::format("Tracks ({})", state.visibleTrackIndices.size());
            const ImVec2 ts = ImGui::CalcTextSize(hdrText.c_str());
            dl->AddText(ImVec2(areaOrigin.x + 10.0f, areaOrigin.y + (kRulerH - ts.y) * 0.5f),
                Syn::UI::ToU32(p.textSecondary), hdrText.c_str());
        }

        // Subtle header bottom divider & pane vertical divider
        dl->AddLine(ImVec2(areaOrigin.x, bodyTop), ImVec2(areaOrigin.x + totalW, bodyTop), Syn::UI::ToU32(p.borderSubtle), 1.0f);
        dl->AddLine(ImVec2(areaOrigin.x + _leftPaneWidth, areaOrigin.y),
            ImVec2(areaOrigin.x + _leftPaneWidth, areaOrigin.y + totalH), Syn::UI::ToU32(p.borderSubtle), 1.0f);

        // Resizable vertical splitter between left track pane and timeline
        ImGui::SetCursorScreenPos(ImVec2(areaOrigin.x + _leftPaneWidth, areaOrigin.y));
        ImGui::InvisibleButton("##SeqPaneSplitter", ImVec2(kSplitterW, totalH));
        if (ImGui::IsItemHovered() || ImGui::IsItemActive()) {
            ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
            dl->AddRectFilled(ImVec2(areaOrigin.x + _leftPaneWidth + 1.0f, areaOrigin.y),
                ImVec2(areaOrigin.x + _leftPaneWidth + kSplitterW - 1.0f, areaOrigin.y + totalH),
                Syn::UI::ToU32(Syn::UI::WithAlpha(p.accent, 0.55f)));
        }
        if (ImGui::IsItemActive()) {
            _leftPaneWidth = std::clamp(_leftPaneWidth + ImGui::GetIO().MouseDelta.x, 140.0f, std::max(160.0f, totalW * 0.45f));
        }

        // 2. Ruler Ticks ONLY inside the top Time Ruler (no distracting vertical grid lines in body)
        const float visibleSpan = _viewEndFrame - _viewStartFrame;
        const int32_t majorStep = ComputeNiceTickStep(visibleSpan, timelineW);
        const int32_t minorDiv = (majorStep >= 10) ? 5 : (majorStep >= 2 ? 2 : 1);
        const float minorStep = static_cast<float>(majorStep) / static_cast<float>(minorDiv);

        const int32_t firstMajor = std::max(state.startFrame, (static_cast<int32_t>(std::floor(_viewStartFrame)) / majorStep) * majorStep);
        const int32_t lastMajor = std::min(state.endFrame, static_cast<int32_t>(std::ceil(_viewEndFrame)));

        dl->PushClipRect(ImVec2(timelineLeft, areaOrigin.y), ImVec2(areaOrigin.x + totalW, bodyTop), true);

        const ImU32 tickMajorCol = Syn::UI::WithAlphaU32(p.textMuted, 0.65f);
        const ImU32 tickMinorCol = Syn::UI::WithAlphaU32(p.textMuted, 0.28f);

        {
            Syn::UI::ScopedFont mono(theme.fonts.mono);
            for (int32_t f = firstMajor; f <= lastMajor; f += majorStep) {
                const float x = std::floor(FrameToX(static_cast<float>(f), timelineLeft, timelineW)) + 0.5f;
                if (x >= timelineLeft - 2.0f && x <= areaOrigin.x + totalW + 2.0f) {
                    dl->AddLine(ImVec2(x, bodyTop - 10.0f), ImVec2(x, bodyTop), tickMajorCol, 1.0f);

                    const std::string lbl = std::to_string(f);
                    dl->AddText(ImVec2(x + 4.0f, areaOrigin.y + 4.0f), Syn::UI::ToU32(p.textMuted), lbl.c_str());
                }

                if (minorDiv > 1) {
                    for (int32_t m = 1; m < minorDiv; ++m) {
                        const float mf = static_cast<float>(f) + static_cast<float>(m) * minorStep;
                        if (mf > maxFrame) break;
                        const float mx = std::floor(FrameToX(mf, timelineLeft, timelineW)) + 0.5f;
                        if (mx >= timelineLeft && mx <= areaOrigin.x + totalW) {
                            dl->AddLine(ImVec2(mx, bodyTop - 5.0f), ImVec2(mx, bodyTop), tickMinorCol, 1.0f);
                        }
                    }
                }
            }
        }
        dl->PopClipRect();

        // Ruler Scrubbing Interaction
        ImGui::SetCursorScreenPos(ImVec2(timelineLeft, areaOrigin.y));
        ImGui::InvisibleButton("##SeqRulerHit", ImVec2(timelineW, kRulerH));
        if (ImGui::IsItemActivated()) {
            _isScrubbing = true;
        }
        if (_isScrubbing) {
            if (ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
                const int32_t f = static_cast<int32_t>(std::lround(XToFrame(mousePos.x, timelineLeft, timelineW)));
                vm.Dispatch(SequencerScrubFrameIntent{ f, true });
            } else {
                _isScrubbing = false;
            }
        }

        // 3. Visible Rows ONLY (Vertical Culling -> O(visible rows)!)
        const int firstRow = std::max(0, static_cast<int>(std::floor(_scrollY / kRowH)));
        const int lastRow = std::min(static_cast<int>(rows.size()) - 1,
            static_cast<int>(std::ceil((_scrollY + bodyH) / kRowH)));

        const int32_t cullMinFrame = static_cast<int32_t>(std::floor(_viewStartFrame)) - 2;
        const int32_t cullMaxFrame = static_cast<int32_t>(std::ceil(_viewEndFrame)) + 2;

        bool hoveredAnyKey = false;
        AnimationKeyframeSelection hoveredKey{};
        int32_t hoveredKeyFrame = 0;

        // Track list left pane clip
        for (int r = firstRow; r <= lastRow; ++r) {
            const FlatTimelineRow& row = rows[r];
            const SequencerTrackEntry& track = state.tracks[row.trackIndex];
            const float rowY = bodyTop + static_cast<float>(r) * kRowH - _scrollY;
            const float rowMidY = rowY + kRowH * 0.5f;
            const bool isGroup = (row.channel == AnimationChannelType::None);
            const bool isRowSelected = (state.selectedTrackIndex == static_cast<int32_t>(row.trackIndex) &&
                                        (isGroup || state.selectedChannel == row.channel));
            const bool isRowHovered = windowHovered && mousePos.y >= std::max(bodyTop, rowY) && mousePos.y < std::min(bodyBot, rowY + kRowH)
                                      && mousePos.x >= areaOrigin.x && mousePos.x <= areaOrigin.x + totalW;

            // --- Left Pane Row (matching TreeRowWidget rounded pill styling, zero divider lines) ---
            dl->PushClipRect(ImVec2(areaOrigin.x, bodyTop), ImVec2(areaOrigin.x + _leftPaneWidth, bodyBot), true);
            {
                const ImVec2 lMin(areaOrigin.x, rowY);
                const ImVec2 lMax(areaOrigin.x + _leftPaneWidth, rowY + kRowH);
                const ImVec2 pillMin(lMin.x + 4.0f, lMin.y + 1.0f);
                const ImVec2 pillMax(lMax.x - 4.0f, lMax.y - 1.0f);
                constexpr float kPillRounding = 5.0f;

                if (isRowSelected) {
                    const ImVec4 topCol = isRowHovered ? Syn::UI::WithAlpha(p.accent, 0.30f) : Syn::UI::WithAlpha(p.accent, 0.22f);
                    const ImVec4 botCol = isRowHovered ? Syn::UI::WithAlpha(p.accentActive, 0.24f) : Syn::UI::WithAlpha(p.accentActive, 0.16f);
                    Syn::UI::DrawVerticalGradientRounded(dl, pillMin, pillMax, Syn::UI::ToU32(topCol), Syn::UI::ToU32(botCol), kPillRounding);
                    dl->AddRect(pillMin, pillMax, Syn::UI::ToU32(Syn::UI::WithAlpha(p.accentBorder, 0.55f)), kPillRounding, 0, 1.0f);
                    dl->AddRectFilled(
                        ImVec2(pillMin.x + 1.0f, pillMin.y + 3.5f),
                        ImVec2(pillMin.x + 3.5f, pillMax.y - 3.5f),
                        Syn::UI::ToU32(p.accentHover),
                        1.5f);
                } else if (isRowHovered) {
                    dl->AddRectFilled(pillMin, pillMax, Syn::UI::ToU32(p.bgSurfaceHover), kPillRounding);
                    dl->AddRect(pillMin, pillMax, Syn::UI::ToU32(p.borderSubtle), kPillRounding, 0, 1.0f);
                }

                if (isGroup) {
                    const float chevX = lMin.x + 10.0f;
                    const char* chevIcon = track.isExpanded ? SYN_ICON_CHEVRON_DOWN : SYN_ICON_CHEVRON_RIGHT;
                    const ImVec2 chevSz = ImGui::CalcTextSize(chevIcon);
                    dl->AddText(ImVec2(chevX, rowMidY - chevSz.y * 0.5f), Syn::UI::ToU32(p.textMuted), chevIcon);

                    const float iconX = chevX + 18.0f;
                    const ImVec2 iconSz = ImGui::CalcTextSize(SYN_ICON_BONE);
                    dl->AddText(ImVec2(iconX, rowMidY - iconSz.y * 0.5f),
                        Syn::UI::ToU32(isRowSelected ? p.accentText : p.textSecondary), SYN_ICON_BONE);

                    const float nameX = iconX + std::max(18.0f, iconSz.x) + 7.0f;
                    const float maxNameW = std::max(20.0f, lMax.x - nameX - 10.0f);
                    const std::string fitted = Syn::UI::TruncateWithEllipsis(track.name, maxNameW);
                    {
                        Syn::UI::ScopedFont lblFont(isRowSelected ? theme.fonts.medium : theme.fonts.regular);
                        const ImVec2 ts = ImGui::CalcTextSize(fitted.c_str());
                        dl->AddText(ImVec2(nameX, rowMidY - ts.y * 0.5f),
                            Syn::UI::ToU32(isRowSelected ? p.textPrimary : p.textSecondary), fitted.c_str());
                    }

                    // Click handling on left pane group row
                    if (inLeftPane && isRowHovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
                        if (mousePos.x < chevX + 18.0f) {
                            vm.Dispatch(SequencerToggleGroupIntent{ row.trackIndex, !track.isExpanded });
                        } else {
                            vm.Dispatch(SequencerSelectTrackIntent{ static_cast<int32_t>(row.trackIndex), AnimationChannelType::None });
                        }
                    }
                    if (inLeftPane && isRowHovered && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
                        vm.Dispatch(SequencerToggleGroupIntent{ row.trackIndex, !track.isExpanded });
                    }
                } else {
                    // Clean indented sub-channel row (colored channel dot + label, no guide lines)
                    const float dotX = lMin.x + 34.0f;
                    const ImVec4 chColor = GetChannelAccentColor(row.channel);
                    dl->AddCircleFilled(ImVec2(dotX, rowMidY), 3.0f, Syn::UI::ToU32(chColor));

                    const char* chLabel = GetChannelLabel(row.channel);
                    const ImVec2 ts = ImGui::CalcTextSize(chLabel);
                    dl->AddText(ImVec2(dotX + 11.0f, rowMidY - ts.y * 0.5f),
                        Syn::UI::ToU32(isRowSelected ? p.textPrimary : p.textMuted), chLabel);

                    if (inLeftPane && isRowHovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
                        vm.Dispatch(SequencerSelectTrackIntent{ static_cast<int32_t>(row.trackIndex), row.channel });
                    }
                }
            }
            dl->PopClipRect();

            // --- Right Timeline Lane (clean dark canvas, subtle hover/selection tint only) ---
            dl->PushClipRect(ImVec2(timelineLeft, bodyTop), ImVec2(areaOrigin.x + totalW, bodyBot), true);
            {
                const ImVec2 rMin(timelineLeft, rowY);
                const ImVec2 rMax(areaOrigin.x + totalW, rowY + kRowH);

                if (isRowSelected) {
                    dl->AddRectFilled(rMin, rMax, Syn::UI::ToU32(Syn::UI::WithAlpha(p.accent, 0.08f)));
                } else if (isRowHovered) {
                    dl->AddRectFilled(rMin, rMax, Syn::UI::ToU32(Syn::UI::WithAlpha(p.bgSurfaceHover, 0.20f)));
                }

                const std::vector<int32_t>* keyFrames = nullptr;
                if (isGroup) {
                    keyFrames = &track.mergedFrames;
                } else if (row.channel == AnimationChannelType::Position) {
                    keyFrames = &track.positionFrames;
                } else if (row.channel == AnimationChannelType::Rotation) {
                    keyFrames = &track.rotationFrames;
                } else if (row.channel == AnimationChannelType::Scale) {
                    keyFrames = &track.scaleFrames;
                }

                if (keyFrames && !keyFrames->empty()) {
                    // Binary search for horizontal culling! O(log N + visible keys)
                    auto itBegin = std::lower_bound(keyFrames->begin(), keyFrames->end(), cullMinFrame);
                    auto itEnd = std::upper_bound(itBegin, keyFrames->end(), cullMaxFrame);

                    const float radius = isGroup ? 4.0f : 5.0f;
                    const ImVec4 chColor = isGroup ? p.textMuted : GetChannelAccentColor(row.channel);
                    float lastDrawnX = -1e9f;

                    for (auto it = itBegin; it != itEnd; ++it) {
                        const int32_t keyIdx = static_cast<int32_t>(std::distance(keyFrames->begin(), it));
                        int32_t frame = *it;

                        const bool isThisDragged = _isDraggingKey && !isGroup &&
                            _dragKey.trackIndex == static_cast<int32_t>(row.trackIndex) &&
                            _dragKey.channel == row.channel &&
                            _dragKey.keyIndex == keyIdx;

                        if (isThisDragged) {
                            frame = _dragPreviewFrame;
                        }

                        const bool isThisSelected = !isGroup &&
                            state.selectedKeyframe.IsValid() &&
                            state.selectedKeyframe.trackIndex == static_cast<int32_t>(row.trackIndex) &&
                            state.selectedKeyframe.channel == row.channel &&
                            state.selectedKeyframe.keyIndex == keyIdx;

                        const float kx = FrameToX(static_cast<float>(frame), timelineLeft, timelineW);

                        // Skip dense overlapping non-selected diamonds (< 2.5px apart) for 1000+ FPS smoothness
                        if (!isThisSelected && !isThisDragged && std::abs(kx - lastDrawnX) < 2.5f) {
                            continue;
                        }
                        lastDrawnX = kx;

                        const float dist = std::hypot(mousePos.x - kx, mousePos.y - rowMidY);
                        const bool isHit = !isGroup && inTimelineBody && dist <= (radius + 3.5f);

                        if (isHit && !_isDraggingKey) {
                            hoveredAnyKey = true;
                            hoveredKey = { static_cast<int32_t>(row.trackIndex), row.channel, keyIdx };
                            hoveredKeyFrame = frame;
                        }

                        ImU32 fillCol = Syn::UI::ToU32(Syn::UI::WithAlpha(chColor, isGroup ? 0.45f : 0.85f));
                        ImU32 borderCol = Syn::UI::ToU32(p.borderDark);

                        if (isThisSelected || isThisDragged) {
                            fillCol = Syn::UI::ToU32(p.accentHover);
                            borderCol = IM_COL32(245, 245, 245, 255);
                        } else if (isHit) {
                            fillCol = IM_COL32(235, 235, 235, 255);
                            borderCol = Syn::UI::ToU32(p.accentHover);
                        }

                        DrawDiamond(dl, ImVec2(kx, rowMidY), (isThisSelected || isHit) ? (radius + 1.0f) : radius, fillCol, borderCol);
                    }
                }

                // Right-click context menu on lane
                if (inTimelineBody && isRowHovered && ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
                    _ctxTrackIndex = static_cast<int32_t>(row.trackIndex);
                    _ctxChannel = isGroup ? AnimationChannelType::Position : row.channel;
                    _ctxKeyIndex = hoveredAnyKey && hoveredKey.trackIndex == static_cast<int32_t>(row.trackIndex) && hoveredKey.channel == row.channel
                        ? hoveredKey.keyIndex : -1;
                    _ctxFrame = std::clamp(static_cast<int32_t>(std::lround(XToFrame(mousePos.x, timelineLeft, timelineW))),
                        state.startFrame, state.endFrame);
                    ImGui::OpenPopup("##SeqLaneCtx");
                }
            }
            dl->PopClipRect();
        }

        // Keyframe Click & Drag Handling
        if (hoveredAnyKey && !_isDraggingKey && !_isScrubbing && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
            vm.Dispatch(SequencerSelectKeyframeIntent{ hoveredKey });
            _isDraggingKey = true;
            _dragKey = hoveredKey;
            _dragPreviewFrame = hoveredKeyFrame;
        }

        if (_isDraggingKey) {
            if (ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
                _dragPreviewFrame = std::clamp(
                    static_cast<int32_t>(std::lround(XToFrame(mousePos.x, timelineLeft, timelineW))),
                    state.startFrame, state.endFrame);
                const float sec = (state.sampleRate > 0.0f) ? (static_cast<float>(_dragPreviewFrame) / state.sampleRate) : 0.0f;
                ImGui::SetTooltip("Frame %d (%.2fs)", _dragPreviewFrame, sec);
            } else {
                vm.Dispatch(SequencerMoveKeyframeIntent{ _dragKey.trackIndex, _dragKey.channel, _dragKey.keyIndex, _dragPreviewFrame });
                _isDraggingKey = false;
            }
        } else if (hoveredAnyKey) {
            const float sec = (state.sampleRate > 0.0f) ? (static_cast<float>(hoveredKeyFrame) / state.sampleRate) : 0.0f;
            ImGui::SetTooltip("%s Key #%d | Frame %d (%.2fs)\nClick to edit, drag to move",
                GetChannelLabel(hoveredKey.channel), hoveredKey.keyIndex + 1, hoveredKeyFrame, sec);
        }

        // Context Menu Popup
        BeginStyledPopup();
        if (ImGui::BeginPopup("##SeqLaneCtx")) {
            if (_ctxTrackIndex >= 0) {
                if (_ctxKeyIndex >= 0) {
                    if (ImGui::MenuItem(SYN_ICON_CLOCK "  Jump Playhead to Key")) {
                        vm.Dispatch(SequencerScrubFrameIntent{ _ctxFrame, true });
                    }
                    if (ImGui::MenuItem(SYN_ICON_TRASH "  Delete Keyframe")) {
                        vm.Dispatch(SequencerDeleteKeyframeIntent{ { _ctxTrackIndex, _ctxChannel, _ctxKeyIndex } });
                    }
                    ImGui::Separator();
                }
                const std::string addAtCurLbl = std::format("{}  Insert {} Key at Playhead ({})",
                    SYN_ICON_PLUS, GetChannelLabel(_ctxChannel), state.currentFrame);
                if (ImGui::MenuItem(addAtCurLbl.c_str())) {
                    vm.Dispatch(SequencerInsertKeyframeIntent{ _ctxTrackIndex, _ctxChannel, state.currentFrame });
                }
                const std::string addAtClickLbl = std::format("{}  Insert {} Key at Frame {}",
                    SYN_ICON_KEY, GetChannelLabel(_ctxChannel), _ctxFrame);
                if (ImGui::MenuItem(addAtClickLbl.c_str())) {
                    vm.Dispatch(SequencerInsertKeyframeIntent{ _ctxTrackIndex, _ctxChannel, _ctxFrame });
                }
            }
            ImGui::EndPopup();
        }
        EndStyledPopup();

        // 4. Playhead Needle + Top Cap (drawn over ruler & rows!)
        dl->PushClipRect(ImVec2(timelineLeft, areaOrigin.y), ImVec2(areaOrigin.x + totalW, bodyBot), true);
        {
            const float playX = std::floor(FrameToX(static_cast<float>(state.currentFrame), timelineLeft, timelineW)) + 0.5f;
            if (playX >= timelineLeft - 8.0f && playX <= areaOrigin.x + totalW + 8.0f) {
                dl->AddLine(ImVec2(playX, areaOrigin.y + 10.0f), ImVec2(playX, bodyBot), Syn::UI::ToU32(p.accentHover), 1.5f);

                const ImVec2 capPts[5] = {
                    ImVec2(playX - 5.5f, areaOrigin.y + 2.0f),
                    ImVec2(playX + 5.5f, areaOrigin.y + 2.0f),
                    ImVec2(playX + 5.5f, areaOrigin.y + 11.0f),
                    ImVec2(playX,        areaOrigin.y + 16.5f),
                    ImVec2(playX - 5.5f, areaOrigin.y + 11.0f)
                };
                dl->AddConvexPolyFilled(capPts, 5, Syn::UI::ToU32(p.accent));
                dl->AddPolyline(capPts, 5, Syn::UI::ToU32(p.accentHover), ImDrawFlags_Closed, 1.0f);
            }
        }
        dl->PopClipRect();

        // Vertical Scrollbar Indicator (subtle studio thumb on far right when scrollable)
        if (maxScrollY > 1.0f) {
            const float sbW = 5.0f;
            const float sbX = areaOrigin.x + totalW - sbW - 2.0f;
            const float thumbFrac = std::clamp(bodyH / totalContentH, 0.08f, 1.0f);
            const float thumbH = bodyH * thumbFrac;
            const float thumbY = bodyTop + (_scrollY / maxScrollY) * (bodyH - thumbH);
            dl->AddRectFilled(ImVec2(sbX, thumbY), ImVec2(sbX + sbW, thumbY + thumbH),
                Syn::UI::WithAlphaU32(p.textMuted, 0.35f), 2.5f);
        }

        // 5. Bottom Sleek Range / Zoom Scrollbar
        RenderRangeScrollbar(state, timelineLeft, timelineW, bodyBot, kRangeBarH);
    }

    void AnimationSequencerView::RenderRangeScrollbar(const AnimationSequencerState& state, float leftX, float width, float y, float height) {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;
        ImDrawList* dl = ImGui::GetWindowDrawList();

        const float minF = static_cast<float>(state.startFrame);
        const float maxF = static_cast<float>(std::max(state.startFrame + 1, state.endFrame));
        const float fullSpan = std::max(1.0f, maxF - minF);

        const ImVec2 barMin(leftX, y);
        const ImVec2 barMax(leftX + width, y + height);
        dl->AddRectFilled(barMin, barMax, Syn::UI::ToU32(p.bgInset));
        dl->AddLine(ImVec2(leftX, y), ImVec2(leftX + width, y), Syn::UI::ToU32(p.borderSubtle), 1.0f);

        const float trackPad = 4.0f;
        const float trackLeft = leftX + trackPad;
        const float trackW = std::max(20.0f, width - trackPad * 2.0f);
        const float t0 = std::clamp((_viewStartFrame - minF) / fullSpan, 0.0f, 1.0f);
        const float t1 = std::clamp((_viewEndFrame - minF) / fullSpan, t0, 1.0f);

        const float handleMinX = trackLeft + t0 * trackW;
        const float handleMaxX = std::max(handleMinX + 22.0f, trackLeft + t1 * trackW);
        const ImVec2 hMin(handleMinX, y + 3.0f);
        const ImVec2 hMax(std::min(trackLeft + trackW, handleMaxX), y + height - 3.0f);

        const ImVec2 mp = ImGui::GetMousePos();
        const bool overBar = ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem) &&
                             mp.x >= barMin.x && mp.x <= barMax.x && mp.y >= barMin.y && mp.y <= barMax.y;
        const bool overLeftGrip  = overBar && std::abs(mp.x - hMin.x) <= 6.0f;
        const bool overRightGrip = overBar && std::abs(mp.x - hMax.x) <= 6.0f;
        const bool overBody      = overBar && mp.x > hMin.x + 6.0f && mp.x < hMax.x - 6.0f;

        if (overLeftGrip || overRightGrip || _rangeDragMode == 2 || _rangeDragMode == 3) {
            ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
        }

        if (overBar && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
            _rangeDragStartMouseX = mp.x;
            _rangeDragStartViewStart = _viewStartFrame;
            _rangeDragStartViewEnd = _viewEndFrame;
            if (overLeftGrip)       _rangeDragMode = 2;
            else if (overRightGrip) _rangeDragMode = 3;
            else if (overBody)      _rangeDragMode = 1;
        }

        if (_rangeDragMode != 0) {
            if (ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
                const float deltaFrames = ((mp.x - _rangeDragStartMouseX) / trackW) * fullSpan;
                const float minSpan = std::min(10.0f, fullSpan);
                if (_rangeDragMode == 1) {
                    const float span = _rangeDragStartViewEnd - _rangeDragStartViewStart;
                    float ns = std::clamp(_rangeDragStartViewStart + deltaFrames, minF, maxF - span);
                    _viewStartFrame = ns;
                    _viewEndFrame = ns + span;
                } else if (_rangeDragMode == 2) {
                    _viewStartFrame = std::clamp(_rangeDragStartViewStart + deltaFrames, minF, _viewEndFrame - minSpan);
                } else if (_rangeDragMode == 3) {
                    _viewEndFrame = std::clamp(_rangeDragStartViewEnd + deltaFrames, _viewStartFrame + minSpan, maxF);
                }
            } else {
                _rangeDragMode = 0;
            }
        }

        const ImU32 handleCol = (_rangeDragMode != 0 || overBody || overLeftGrip || overRightGrip)
            ? Syn::UI::ToU32(p.bgSurfaceHover)
            : Syn::UI::ToU32(p.bgControl);
        dl->AddRectFilled(hMin, hMax, handleCol, 4.0f);
        dl->AddRect(hMin, hMax, Syn::UI::ToU32(p.borderSubtle), 4.0f, 0, 1.0f);

        // Subtle left & right grip pills
        dl->AddRectFilled(ImVec2(hMin.x + 2.0f, hMin.y + 2.5f), ImVec2(hMin.x + 4.5f, hMax.y - 2.5f),
            Syn::UI::ToU32(p.textMuted), 1.0f);
        dl->AddRectFilled(ImVec2(hMax.x - 4.5f, hMin.y + 2.5f), ImVec2(hMax.x - 2.0f, hMax.y - 2.5f),
            Syn::UI::ToU32(p.textMuted), 1.0f);

        // Subtle frame range text centered inside handle if wide enough
        const std::string rangeStr = std::format("{} - {}",
            static_cast<int32_t>(std::lround(_viewStartFrame)),
            static_cast<int32_t>(std::lround(_viewEndFrame)));
        {
            Syn::UI::ScopedFont mono(theme.fonts.mono);
            const ImVec2 ts = ImGui::CalcTextSize(rangeStr.c_str());
            if ((hMax.x - hMin.x) > ts.x + 24.0f) {
                dl->AddText(ImVec2((hMin.x + hMax.x - ts.x) * 0.5f, y + (height - ts.y) * 0.5f),
                    Syn::UI::ToU32(p.textMuted), rangeStr.c_str());
            }
        }
    }
}
