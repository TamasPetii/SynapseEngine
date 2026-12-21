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

#include "VideoViewportView.h"
#include "Editor/Manager/EditorIcons.h"
#include "Editor/Style/EditorTheme.h"
#include "Editor/Style/DrawPrimitives.h"
#include "Editor/Widgets/CardWidget.h"
#include "Editor/Widgets/Controls.h"
#include "Editor/Widgets/SurfaceWidgets.h"
#include "Editor/Widgets/ToggleWidget.h"

#include <imgui.h>
#include <algorithm>
#include <cmath>
#include <format>
#include <string>

namespace Syn {
    namespace {
        constexpr float kScrubberH = 44.0f;
        constexpr float kScrubPadX = 12.0f;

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

        std::string FormatTimecode(float seconds) {
            if (seconds < 0.0f) seconds = 0.0f;
            const int totalCs = static_cast<int>(std::lround(seconds * 100.0f));
            const int mins = totalCs / 6000;
            const int secs = (totalCs / 100) % 60;
            const int cs = totalCs % 100;
            return std::format("{:02d}:{:02d}.{:02d}", mins, secs, cs);
        }

        std::string FormatRulerLabel(float seconds) {
            if (seconds < 0.0f) seconds = 0.0f;
            const int totalSec = static_cast<int>(std::lround(seconds));
            const int mins = totalSec / 60;
            const int secs = totalSec % 60;
            return std::format("{}:{:02d}", mins, secs);
        }

        float ComputeNiceTimeStep(float totalSeconds, float widthPx) {
            if (widthPx <= 1.0f || totalSeconds <= 0.0f) return 5.0f;
            const float targetTicks = std::max(2.0f, widthPx / 95.0f);
            const float rawStep = totalSeconds / targetTicks;
            constexpr float kSteps[] = { 1.0f, 2.0f, 5.0f, 10.0f, 15.0f, 30.0f, 60.0f, 120.0f, 300.0f, 600.0f };
            for (float s : kSteps) {
                if (s >= rawStep) return s;
            }
            return 600.0f;
        }

        void DrawMetaPill(ImDrawList* dl, ImVec2& cursor, float barMidY, float pillH, const std::string& text) {
            const auto& theme = Syn::UI::GetTheme();
            const auto& p = theme.palette;
            Syn::UI::ScopedFont mono(theme.fonts.mono);
            const ImVec2 ts = ImGui::CalcTextSize(text.c_str());
            const float pillW = std::ceil(ts.x) + 12.0f;
            const ImVec2 pMin(std::floor(cursor.x), std::round(barMidY - pillH * 0.5f));
            const ImVec2 pMax(pMin.x + pillW, pMin.y + pillH);
            Syn::UI::DrawInsetWell(dl, pMin, pMax, Syn::UI::ToU32(p.bgInset), Syn::UI::ToU32(p.borderSubtle), 4.0f);
            dl->AddText(ImVec2(pMin.x + 6.0f, std::round(barMidY - ts.y * 0.5f)), Syn::UI::ToU32(p.textMuted), text.c_str());
            cursor.x += pillW + 5.0f;
        }
    }

    void VideoViewportView::Draw(VideoViewportViewModel& vm) {
        const VideoViewportState& state = vm.GetState();

        if (_lastVideoId != state.activeVideoId) {
            _lastVideoId = state.activeVideoId;
            _isScrubbing = false;
        }

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));
        const ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;

        if (ImGui::Begin(SYN_ICON_VIDEO " Video Player", nullptr, windowFlags)) {
            const bool hasVideo = (state.activeVideoId != INVALID_VIDEO_ID);
            const bool playerActive = ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) ||
                                      ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows);

            if (hasVideo && playerActive && !ImGui::GetIO().WantTextInput) {
                if (ImGui::IsKeyPressed(ImGuiKey_Space, false)) {
                    vm.Dispatch(VideoViewportTogglePlayIntent{});
                } else if (ImGui::IsKeyPressed(ImGuiKey_RightArrow, false) && !state.isPlaying) {
                    vm.Dispatch(VideoViewportStepFrameIntent{});
                }
            }

            const float mainContentBottomY = ImGui::GetWindowPos().y + ImGui::GetWindowContentRegionMax().y;

            RenderHeaderBar(vm, state);
            ImGui::Spacing();

            if (Syn::UI::BeginCard("Playback", SYN_ICON_FILM, _cardState)) {
                const float areaH = std::max(140.0f, mainContentBottomY - ImGui::GetCursorScreenPos().y - 12.0f);

                if (Syn::UI::BeginInsetPanel("##VideoPlayerInset", ImVec2(0.0f, areaH), ImVec2(0.0f, 0.0f),
                    ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse))
                {
                    if (hasVideo) {
                        RenderVideoStage(vm, state, areaH);
                    } else {
                        const auto& p = Syn::UI::GetTheme().palette;
                        const char* msg = "Select a video clip from Video Resources to preview and play.";
                        const ImVec2 ts = ImGui::CalcTextSize(msg);
                        const ImVec2 avail = ImGui::GetContentRegionAvail();
                        ImGui::SetCursorPos(ImVec2(
                            std::max(12.0f, (avail.x - ts.x) * 0.5f),
                            std::max(18.0f, (avail.y - ts.y) * 0.45f)
                        ));
                        ImGui::TextColored(p.textMuted, "%s", msg);
                    }
                }
                Syn::UI::EndInsetPanel();
            }
            Syn::UI::EndCard();
        }

        ImGui::End();
        ImGui::PopStyleVar();
    }

    void VideoViewportView::RenderHeaderBar(VideoViewportViewModel& vm, const VideoViewportState& state) {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;
        const float barH = ImGui::GetFrameHeight();
        const ImVec2 btnSize(barH + 2.0f, barH);
        constexpr float kGap = 3.0f;
        constexpr float kSpeedW = 54.0f;
        const bool hasVideo = (state.activeVideoId != INVALID_VIDEO_ID);

        ImGui::BeginChild("##VideoPlayerHeaderBar", ImVec2(0.0f, barH), false,
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 origin = ImGui::GetCursorScreenPos();
        const float availW = ImGui::GetContentRegionAvail().x;
        const float midY = std::floor(origin.y + barH * 0.5f);
        const float pillH = std::max(20.0f, barH - 6.0f);

        // Center transport cluster (6 buttons: Start, SkipBack, Play/Pause, Stop, SkipFwd, StepFrame)
        const float centerClusterW = (btnSize.x * 6.0f) + (kGap * 5.0f);

        const std::string timeStr = (state.duration > 0.0f)
            ? std::format("{} / {}", FormatTimecode(state.currentTime), FormatTimecode(state.duration))
            : FormatTimecode(state.currentTime);
        ImVec2 timeTs{};
        {
            Syn::UI::ScopedFont mono(theme.fonts.mono);
            timeTs = ImGui::CalcTextSize(timeStr.c_str());
        }

        // Right controls: Loop + Speed + FitToggle + Settings
        const float playbackOptsW =
            btnSize.x + kGap + kSpeedW + 8.0f +
            btnSize.x + kGap + btnSize.x;

        const float idealCenterX = std::floor((availW - centerClusterW) * 0.5f);
        const float rightSpaceFromCenter = availW - (idealCenterX + centerClusterW + 12.0f);
        const bool showTimeInBar = (rightSpaceFromCenter >= playbackOptsW + timeTs.x + 12.0f);
        const float rightClusterW = playbackOptsW + (showTimeInBar ? (timeTs.x + 12.0f) : 0.0f);

        float centerX = idealCenterX;
        if (centerX + centerClusterW + 10.0f > availW - rightClusterW) {
            centerX = std::max(0.0f, availW - rightClusterW - centerClusterW - 10.0f);
        }

        // --- 1. Left Cluster: Icon + Clip Name + Format Pills ---
        const float leftMaxX = origin.x + std::max(0.0f, centerX - 12.0f);
        ImVec2 leftCursor(origin.x + 2.0f, origin.y);

        if (leftMaxX > leftCursor.x + 40.0f) {
            dl->PushClipRect(origin, ImVec2(leftMaxX, origin.y + barH), true);
            if (hasVideo) {
                const ImVec2 iconSz = ImGui::CalcTextSize(SYN_ICON_FILM);
                dl->AddText(ImVec2(std::floor(leftCursor.x), std::round(midY - iconSz.y * 0.5f)),
                    Syn::UI::ToU32(p.accentText), SYN_ICON_FILM);
                leftCursor.x += std::ceil(iconSz.x) + 8.0f;

                const std::string title = state.videoName.empty() ? "Video Clip" : state.videoName;
                float titleW = 0.0f;
                {
                    Syn::UI::ScopedFont bold(theme.fonts.semiBold);
                    const float availTitleW = std::max(40.0f, leftMaxX - leftCursor.x - 4.0f);
                    const std::string fitted = Syn::UI::EllipsizeText(title, availTitleW);
                    const ImVec2 ts = ImGui::CalcTextSize(fitted.c_str());
                    dl->AddText(ImVec2(std::floor(leftCursor.x), std::round(midY - ts.y * 0.5f)),
                        Syn::UI::ToU32(p.textPrimary), fitted.c_str());
                    titleW = ts.x;
                }
                leftCursor.x += std::ceil(titleW) + 10.0f;

                if (!state.extension.empty() && leftCursor.x + 48.0f < leftMaxX) {
                    DrawMetaPill(dl, leftCursor, midY, pillH, state.extension);
                }
                if (state.width > 0 && state.height > 0 && leftCursor.x + 84.0f < leftMaxX) {
                    DrawMetaPill(dl, leftCursor, midY, pillH, std::format("{}x{}", state.width, state.height));
                }
                if (state.frameRate > 0.0 && leftCursor.x + 62.0f < leftMaxX) {
                    DrawMetaPill(dl, leftCursor, midY, pillH, std::format("{:.1f} fps", state.frameRate));
                }
            } else {
                const ImVec2 ts = ImGui::CalcTextSize("No video selected");
                dl->AddText(ImVec2(std::floor(leftCursor.x), std::round(midY - ts.y * 0.5f)),
                    Syn::UI::ToU32(p.textMuted), "No video selected");
            }
            dl->PopClipRect();
        }

        // --- 2. Center Cluster: Centered Transport Controls ---
        ImGui::SetCursorPos(ImVec2(centerX, 0.0f));
        ImGui::BeginDisabled(!hasVideo);
        if (Syn::UI::IconButton("##VideoJumpStart", SYN_ICON_FAST_BACKWARD, "Jump to Start", false, btnSize)) {
            vm.Dispatch(VideoViewportSeekIntent{ 0.0f });
        }
        ImGui::SameLine(0.0f, kGap);
        const std::string backTip = std::format("Skip Back {:.0f}s", _skipStepSeconds);
        if (Syn::UI::IconButton("##VideoStepBack", SYN_ICON_STEP_BACKWARD, backTip.c_str(), false, btnSize)) {
            vm.Dispatch(VideoViewportSkipIntent{ -_skipStepSeconds });
        }
        ImGui::SameLine(0.0f, kGap);
        if (Syn::UI::IconButton("##VideoPlayPause",
            state.isPlaying ? SYN_ICON_PAUSE : SYN_ICON_PLAY,
            state.isPlaying ? "Pause (Space)" : "Play (Space)",
            false, btnSize,
            state.isPlaying ? &p.success : nullptr))
        {
            vm.Dispatch(VideoViewportTogglePlayIntent{});
        }
        ImGui::SameLine(0.0f, kGap);
        if (Syn::UI::IconButton("##VideoStop", SYN_ICON_STOP, "Stop & Rewind", false, btnSize)) {
            vm.Dispatch(VideoViewportStopIntent{});
        }
        ImGui::SameLine(0.0f, kGap);
        const std::string fwdTip = std::format("Skip Forward {:.0f}s", _skipStepSeconds);
        if (Syn::UI::IconButton("##VideoStepFwd", SYN_ICON_STEP_FORWARD, fwdTip.c_str(), false, btnSize)) {
            vm.Dispatch(VideoViewportSkipIntent{ _skipStepSeconds });
        }
        ImGui::SameLine(0.0f, kGap);
        if (Syn::UI::IconButton("##VideoStepOne", SYN_ICON_FAST_FORWARD, "Step +1 Frame (Right Arrow)", false, btnSize)) {
            vm.Dispatch(VideoViewportStepFrameIntent{});
        }
        ImGui::EndDisabled();

        // --- 3. Right Cluster: Timecode + Loop + Speed + FitMode + Settings ---
        const float rightStartX = std::max(centerX + centerClusterW + 8.0f, availW - rightClusterW);
        float rx = rightStartX;

        if (showTimeInBar) {
            Syn::UI::ScopedFont mono(theme.fonts.mono);
            dl->AddText(
                ImVec2(std::floor(origin.x + rx), std::round(midY - timeTs.y * 0.5f)),
                Syn::UI::ToU32(state.isPlaying ? p.textPrimary : p.textSecondary),
                timeStr.c_str());
            rx += timeTs.x + 12.0f;
        }

        ImGui::SetCursorPos(ImVec2(rx, 0.0f));
        ImGui::BeginDisabled(!hasVideo);
        if (Syn::UI::IconButton("##VideoLoop", SYN_ICON_LOOP,
            state.isLooping ? "Loop Playback (On)" : "Loop Playback (Off)",
            state.isLooping, btnSize,
            state.isLooping ? &p.accentHover : nullptr))
        {
            vm.Dispatch(VideoViewportToggleLoopIntent{});
        }

        ImGui::SameLine(0.0f, kGap);
        ImGui::SetNextItemWidth(kSpeedW);
        const std::string speedLabel = std::format("{:.2g}x", state.playbackSpeed);
        if (ImGui::BeginCombo("##VideoSpeed", speedLabel.c_str(), ImGuiComboFlags_NoArrowButton)) {
            constexpr float kSpeeds[] = { 0.25f, 0.5f, 0.75f, 1.0f, 1.25f, 1.5f, 2.0f };
            for (float spd : kSpeeds) {
                const bool isSel = (std::abs(state.playbackSpeed - spd) < 0.01f);
                const std::string opt = std::format("{:.2g}x", spd);
                if (ImGui::Selectable(opt.c_str(), isSel)) {
                    vm.Dispatch(VideoViewportSetSpeedIntent{ spd });
                }
                if (isSel) ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Playback speed");
        }
        ImGui::EndDisabled();

        ImGui::SameLine(0.0f, 8.0f);
        const bool isFill = (_fitMode == VideoDisplayFitMode::FillViewport);
        if (Syn::UI::IconButton("##VideoFitToggle", SYN_ICON_FIT_VIEW,
            isFill ? "Switch to Aspect Fit" : "Switch to Fill Viewport",
            isFill, btnSize,
            isFill ? &p.accentHover : nullptr))
        {
            _fitMode = isFill ? VideoDisplayFitMode::AspectFit : VideoDisplayFitMode::FillViewport;
        }

        ImGui::SameLine(0.0f, kGap);
        if (Syn::UI::IconButton("##VideoPlayerSettings", SYN_ICON_COG, "Video Player Settings", false, btnSize)) {
            ImGui::OpenPopup("VideoPlayerSettingsPopup");
        }
        RenderSettingsPopup();

        ImGui::EndChild();
    }

    void VideoViewportView::RenderSettingsPopup() {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;

        BeginStyledPopup();
        ImGui::SetNextWindowSizeConstraints(ImVec2(260.0f, 0.0f), ImVec2(320.0f, 360.0f));
        if (ImGui::BeginPopup("VideoPlayerSettingsPopup")) {
            {
                Syn::UI::ScopedFont titleFont(theme.fonts.semiBold);
                ImGui::TextColored(p.textPrimary, "Video Player Settings");
            }
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            ImGui::TextColored(p.textSecondary, "Viewport Scaling");
            const float halfW = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
            if (Syn::UI::ToggleButton("Aspect Fit", _fitMode == VideoDisplayFitMode::AspectFit, ImVec2(halfW, 26.0f))) {
                _fitMode = VideoDisplayFitMode::AspectFit;
            }
            ImGui::SameLine();
            if (Syn::UI::ToggleButton("Fill", _fitMode == VideoDisplayFitMode::FillViewport, ImVec2(halfW, 26.0f))) {
                _fitMode = VideoDisplayFitMode::FillViewport;
            }

            ImGui::Spacing();

            ImGui::TextColored(p.textSecondary, "Skip Step");
            const float thirdW = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x * 2.0f) / 3.0f;
            if (Syn::UI::ToggleButton("1s", std::abs(_skipStepSeconds - 1.0f) < 0.1f, ImVec2(thirdW, 24.0f))) _skipStepSeconds = 1.0f;
            ImGui::SameLine();
            if (Syn::UI::ToggleButton("5s", std::abs(_skipStepSeconds - 5.0f) < 0.1f, ImVec2(thirdW, 24.0f))) _skipStepSeconds = 5.0f;
            ImGui::SameLine();
            if (Syn::UI::ToggleButton("10s", std::abs(_skipStepSeconds - 10.0f) < 0.1f, ImVec2(thirdW, 24.0f))) _skipStepSeconds = 10.0f;

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            Syn::UI::ToggleSwitch("Frame Info Overlay", &_showFrameHud);
            ImGui::Spacing();
            Syn::UI::ToggleSwitch("Safe Area Guides", &_showSafeGuides);

            ImGui::EndPopup();
        }
        EndStyledPopup();
    }

    void VideoViewportView::RenderVideoStage(VideoViewportViewModel& vm, const VideoViewportState& state, float height) {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;
        ImDrawList* dl = ImGui::GetWindowDrawList();

        const ImVec2 origin = ImGui::GetCursorScreenPos();
        const float totalW = std::max(140.0f, ImGui::GetContentRegionAvail().x);
        const float totalH = std::max(100.0f, height);

        const float stageH = std::max(60.0f, totalH - kScrubberH);
        const ImVec2 stageMin = origin;
        const ImVec2 stageMax(origin.x + totalW, origin.y + stageH);

        // Deep studio theater background for video frame
        dl->AddRectFilled(stageMin, stageMax, Syn::UI::ToU32(p.bgDeepest));

        if (state.frameHandle != InvalidTextureHandle) {
            constexpr float kPad = 8.0f;
            const float innerW = std::max(16.0f, totalW - kPad * 2.0f);
            const float innerH = std::max(16.0f, stageH - kPad * 2.0f);

            float drawW = innerW;
            float drawH = innerH;
            if (_fitMode == VideoDisplayFitMode::AspectFit && state.width > 0 && state.height > 0) {
                const float aspect = static_cast<float>(state.width) / static_cast<float>(state.height);
                if (innerW / innerH > aspect) {
                    drawW = innerH * aspect;
                } else {
                    drawH = innerW / aspect;
                }
            }

            const ImVec2 imgMin(
                std::floor(stageMin.x + (totalW - drawW) * 0.5f),
                std::floor(stageMin.y + (stageH - drawH) * 0.5f));
            const ImVec2 imgMax(imgMin.x + std::floor(drawW), imgMin.y + std::floor(drawH));

            dl->AddImageRounded(state.frameHandle, imgMin, imgMax, ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f), IM_COL32_WHITE, 4.0f);
            dl->AddRect(imgMin, imgMax, Syn::UI::ToU32(p.borderSubtle), 4.0f, 0, 1.0f);

            // Optional Broadcast Title (80%) & Action (90%) Safe Area Guides
            if (_showSafeGuides) {
                const float w = imgMax.x - imgMin.x;
                const float h = imgMax.y - imgMin.y;
                const ImU32 actionCol = Syn::UI::WithAlphaU32(p.textPrimary, 0.30f);
                const ImU32 titleCol  = Syn::UI::WithAlphaU32(p.accentHover, 0.35f);
                dl->AddRect(ImVec2(imgMin.x + w * 0.05f, imgMin.y + h * 0.05f),
                            ImVec2(imgMax.x - w * 0.05f, imgMax.y - h * 0.05f), actionCol, 0.0f, 0, 1.0f);
                dl->AddRect(ImVec2(imgMin.x + w * 0.10f, imgMin.y + h * 0.10f),
                            ImVec2(imgMax.x - w * 0.10f, imgMax.y - h * 0.10f), titleCol, 0.0f, 0, 1.0f);
            }

            // Optional minimal top-left Frame HUD badge
            if (_showFrameHud) {
                Syn::UI::ScopedFont mono(theme.fonts.mono);
                const std::string hud = std::format("Frame #{}  |  {}x{}  |  {:.1f} fps",
                    state.decodedFrameIndex, state.width, state.height, state.frameRate);
                const ImVec2 ts = ImGui::CalcTextSize(hud.c_str());
                const ImVec2 hMin(imgMin.x + 8.0f, imgMin.y + 8.0f);
                const ImVec2 hMax(hMin.x + ts.x + 14.0f, hMin.y + ts.y + 8.0f);
                dl->AddRectFilled(hMin, hMax, Syn::UI::ToU32(Syn::UI::WithAlpha(p.bgDeepest, 0.78f)), 4.0f);
                dl->AddRect(hMin, hMax, Syn::UI::ToU32(p.borderSubtle), 4.0f, 0, 1.0f);
                dl->AddText(ImVec2(hMin.x + 7.0f, hMin.y + 4.0f), Syn::UI::ToU32(p.textSecondary), hud.c_str());
            }
        } else {
            const char* waitMsg = "Decoding video stream...";
            const ImVec2 ts = ImGui::CalcTextSize(waitMsg);
            dl->AddText(
                ImVec2(stageMin.x + (totalW - ts.x) * 0.5f, stageMin.y + (stageH - ts.y) * 0.5f),
                Syn::UI::ToU32(p.textMuted), waitMsg);
        }

        // Double-click on video canvas toggles Play/Pause
        ImGui::SetCursorScreenPos(stageMin);
        ImGui::InvisibleButton("##VideoStageHit", ImVec2(totalW, stageH));
        if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
            vm.Dispatch(VideoViewportTogglePlayIntent{});
        }

        // Bottom Interactive Scrubber Bar
        RenderScrubberBar(vm, state, origin.x, totalW, stageMax.y, kScrubberH);
    }

    void VideoViewportView::RenderScrubberBar(VideoViewportViewModel& vm, const VideoViewportState& state,
                                              float leftX, float width, float topY, float height)
    {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;
        ImDrawList* dl = ImGui::GetWindowDrawList();

        const ImVec2 barMin(leftX, topY);
        const ImVec2 barMax(leftX + width, topY + height);
        dl->AddRectFilled(barMin, barMax, Syn::UI::ToU32(p.bgWindow));
        dl->AddLine(ImVec2(leftX, topY), ImVec2(leftX + width, topY), Syn::UI::ToU32(p.borderSubtle), 1.0f);

        const float trackLeft = leftX + kScrubPadX;
        const float trackRight = leftX + width - kScrubPadX;
        const float trackW = std::max(20.0f, trackRight - trackLeft);
        const float maxDur = std::max(0.01f, state.duration);
        const bool canSeek = (state.duration > 0.0f && !state.isNetworkStream);

        const float rulerBot = topY + 20.0f;
        const float trackY = topY + 31.0f;
        constexpr float kTrackH = 6.0f;

        // Top mini time ruler ticks
        if (state.duration > 0.0f) {
            const float step = ComputeNiceTimeStep(state.duration, trackW);
            Syn::UI::ScopedFont mono(theme.fonts.mono);
            const ImU32 tickCol = Syn::UI::WithAlphaU32(p.textMuted, 0.55f);

            for (float t = 0.0f; t <= state.duration + 0.01f; t += step) {
                const float norm = std::clamp(t / maxDur, 0.0f, 1.0f);
                const float x = std::floor(trackLeft + norm * trackW) + 0.5f;
                dl->AddLine(ImVec2(x, rulerBot - 5.0f), ImVec2(x, rulerBot), tickCol, 1.0f);
                const std::string lbl = FormatRulerLabel(t);
                const ImVec2 ts = ImGui::CalcTextSize(lbl.c_str());
                if (x + ts.x + 4.0f < trackRight + 6.0f) {
                    dl->AddText(ImVec2(x + 3.0f, topY + 3.0f), Syn::UI::ToU32(p.textMuted), lbl.c_str());
                }
            }
        }

        // Sleek progress rail
        const ImVec2 railMin(trackLeft, trackY - kTrackH * 0.5f);
        const ImVec2 railMax(trackRight, trackY + kTrackH * 0.5f);
        Syn::UI::DrawInsetWell(dl, railMin, railMax, Syn::UI::ToU32(p.bgDeepest), Syn::UI::ToU32(p.borderDark), 3.0f);

        const float progress = (state.duration > 0.0f) ? std::clamp(state.currentTime / maxDur, 0.0f, 1.0f) : 0.0f;
        const float playX = trackLeft + progress * trackW;

        if (playX > trackLeft + 1.0f) {
            dl->AddRectFilled(
                ImVec2(railMin.x + 1.0f, railMin.y + 1.0f),
                ImVec2(std::min(railMax.x - 1.0f, playX), railMax.y - 1.0f),
                Syn::UI::ToU32(p.accent),
                2.5f);
        }

        // Playhead thumb + vertical tick
        const float px = std::floor(playX) + 0.5f;
        dl->AddLine(ImVec2(px, rulerBot - 2.0f), ImVec2(px, trackY + kTrackH * 0.5f + 2.0f), Syn::UI::ToU32(p.accentHover), 1.5f);
        dl->AddCircleFilled(ImVec2(px, trackY), 5.5f, Syn::UI::ToU32(p.accentHover));
        dl->AddCircle(ImVec2(px, trackY), 5.5f, Syn::UI::ToU32(p.borderDark), 16, 1.0f);

        // Hover preview timestamp + click/drag scrubbing
        ImGui::SetCursorScreenPos(barMin);
        ImGui::InvisibleButton("##VideoScrubHit", ImVec2(width, height));
        const ImVec2 mp = ImGui::GetMousePos();

        if (canSeek) {
            if (ImGui::IsItemHovered() && !_isScrubbing) {
                const float hoverNorm = std::clamp((mp.x - trackLeft) / trackW, 0.0f, 1.0f);
                const float hoverT = hoverNorm * state.duration;
                const float hx = std::floor(trackLeft + hoverNorm * trackW) + 0.5f;
                dl->AddLine(ImVec2(hx, topY + 2.0f), ImVec2(hx, barMax.y - 2.0f), Syn::UI::WithAlphaU32(p.textMuted, 0.35f), 1.0f);

                Syn::UI::ScopedFont mono(theme.fonts.mono);
                const std::string hLbl = FormatTimecode(hoverT);
                const ImVec2 ts = ImGui::CalcTextSize(hLbl.c_str());
                const float pw = ts.x + 10.0f;
                const float ph = ts.y + 6.0f;
                const float pillX = std::clamp(hx - pw * 0.5f, leftX + 4.0f, leftX + width - pw - 4.0f);
                const float pillY = topY - ph - 4.0f;
                dl->AddRectFilled(ImVec2(pillX, pillY), ImVec2(pillX + pw, pillY + ph), Syn::UI::ToU32(Syn::UI::WithAlpha(p.bgPopup, 0.94f)), 4.0f);
                dl->AddRect(ImVec2(pillX, pillY), ImVec2(pillX + pw, pillY + ph), Syn::UI::ToU32(p.borderControl), 4.0f, 0, 1.0f);
                dl->AddText(ImVec2(pillX + 5.0f, pillY + 3.0f), Syn::UI::ToU32(p.textPrimary), hLbl.c_str());
            }

            if (ImGui::IsItemActivated()) {
                _isScrubbing = true;
            }
            if (_isScrubbing) {
                if (ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
                    const float norm = std::clamp((mp.x - trackLeft) / trackW, 0.0f, 1.0f);
                    vm.Dispatch(VideoViewportSeekIntent{ norm * state.duration });
                } else {
                    _isScrubbing = false;
                }
            }
        }
    }
}
