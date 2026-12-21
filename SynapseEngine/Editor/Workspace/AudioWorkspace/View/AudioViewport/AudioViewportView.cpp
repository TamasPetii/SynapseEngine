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

#include "AudioViewportView.h"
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
        constexpr float kRulerH = 26.0f;
        constexpr float kRangeBarH = 18.0f;
        constexpr float kMeterW = 36.0f;
        constexpr float kWavePadX = 10.0f;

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

        std::string FormatRulerLabel(float seconds, float majorStep) {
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
            const int mins = totalSec / 60;
            const int secs = totalSec % 60;
            return std::format("{}:{:02d}", mins, secs);
        }

        float ComputeNiceTimeStep(float visibleSeconds, float widthPx) {
            if (widthPx <= 1.0f || visibleSeconds <= 0.0f) return 1.0f;
            const float targetTicks = std::max(2.0f, widthPx / 90.0f);
            const float rawStep = visibleSeconds / targetTicks;
            constexpr float kSteps[] = {
                0.01f, 0.02f, 0.05f, 0.1f, 0.25f, 0.5f,
                1.0f, 2.0f, 5.0f, 10.0f, 15.0f, 30.0f,
                60.0f, 120.0f, 300.0f, 600.0f
            };
            for (float s : kSteps) {
                if (s >= rawStep) return s;
            }
            return 600.0f;
        }

        // Sample min/max amplitude in [t0, t1] seconds from either precomputed waveform or raw PCM
        void SampleAudioRange(const CpuAudioData& data, float t0, float t1, float duration,
                              int channelFilter, float& outMin, float& outMax)
        {
            outMin = 0.0f;
            outMax = 0.0f;
            if (duration <= 0.0f || data.sampleRate == 0 || data.totalFrames == 0) return;

            const uint64_t f0 = std::min(static_cast<uint64_t>(std::max(0.0f, t0) * static_cast<float>(data.sampleRate)), data.totalFrames - 1);
            const uint64_t f1 = std::min(static_cast<uint64_t>(std::max(0.0f, t1) * static_cast<float>(data.sampleRate)) + 1, data.totalFrames);
            const uint64_t frameSpan = (f1 > f0) ? (f1 - f0) : 1;

            // Use precomputed waveform for fast merged view when not zoomed in tightly
            const bool canUseWaveform = (channelFilter < 0) && !data.waveform.empty() &&
                                        (frameSpan >= std::max<uint64_t>(1, data.totalFrames / std::max<size_t>(1, data.waveform.size())));

            if (canUseWaveform) {
                const size_t wfN = data.waveform.size();
                const size_t i0 = std::min(wfN - 1, static_cast<size_t>((std::max(0.0f, t0) / duration) * static_cast<float>(wfN)));
                const size_t i1 = std::min(wfN, std::max(i0 + 1, static_cast<size_t>((std::max(0.0f, t1) / duration) * static_cast<float>(wfN))));
                for (size_t i = i0; i < i1; ++i) {
                    outMin = std::min(outMin, data.waveform[i].minAmp);
                    outMax = std::max(outMax, data.waveform[i].maxAmp);
                }
                return;
            }

            // Direct PCM sampling (exact for deep zoom and stereo channel split)
            if (data.samples.empty() || data.channels == 0) return;
            const uint32_t ch = data.channels;
            const uint64_t step = std::max<uint64_t>(1, frameSpan / 48);

            for (uint64_t f = f0; f < f1; f += step) {
                const size_t base = static_cast<size_t>(f) * ch;
                if (base >= data.samples.size()) break;

                float s = 0.0f;
                if (channelFilter >= 0 && static_cast<uint32_t>(channelFilter) < ch && (base + channelFilter) < data.samples.size()) {
                    s = data.samples[base + channelFilter];
                } else {
                    for (uint32_t c = 0; c < ch && (base + c) < data.samples.size(); ++c) {
                        s += data.samples[base + c];
                    }
                    s /= static_cast<float>(ch);
                }

                outMin = std::min(outMin, s);
                outMax = std::max(outMax, s);
            }
        }

        float LinearToMeterNorm(float linear) {
            if (linear <= 1e-4f) return 0.0f;
            constexpr float kMinDb = -48.0f;
            const float db = 20.0f * std::log10(linear);
            return std::clamp((db - kMinDb) / (0.0f - kMinDb), 0.0f, 1.0f);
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

    void AudioViewportView::ResetViewRange(const AudioViewportState& state) {
        _viewStartTime = 0.0f;
        _viewEndTime = std::max(0.01f, state.duration);
    }

    float AudioViewportView::TimeToX(float seconds, float leftX, float width) const {
        const float span = std::max(1e-4f, _viewEndTime - _viewStartTime);
        const float usableW = std::max(1.0f, width - kWavePadX * 2.0f);
        return leftX + kWavePadX + ((seconds - _viewStartTime) / span) * usableW;
    }

    float AudioViewportView::XToTime(float x, float leftX, float width) const {
        const float span = std::max(1e-4f, _viewEndTime - _viewStartTime);
        const float usableW = std::max(1.0f, width - kWavePadX * 2.0f);
        return _viewStartTime + ((x - (leftX + kWavePadX)) / usableW) * span;
    }

    void AudioViewportView::Draw(AudioViewportViewModel& vm) {
        const AudioViewportState& state = vm.GetState();

        if (_lastAudioId != state.activeAudioId) {
            _lastAudioId = state.activeAudioId;
            _isScrubbing = false;
            _isPanning = false;
            _rangeDragMode = 0;
            ResetViewRange(state);
        }

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));
        const ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;

        if (ImGui::Begin(SYN_ICON_WAVEFORM " Audio Player", nullptr, windowFlags)) {
            const bool hasAudio = (state.currentAudioData != nullptr && state.duration > 0.0f);

            // Spacebar play/pause shortcut when player is focused or hovered
            if (hasAudio &&
                (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) || ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows)) &&
                !ImGui::GetIO().WantTextInput &&
                ImGui::IsKeyPressed(ImGuiKey_Space, false))
            {
                vm.Dispatch(AudioViewportTogglePlayIntent{});
            }

            const float mainContentBottomY = ImGui::GetWindowPos().y + ImGui::GetWindowContentRegionMax().y;

            RenderHeaderBar(vm, state);
            ImGui::Spacing();

            if (Syn::UI::BeginCard("Waveform", SYN_ICON_WAVEFORM, _cardState)) {
                const float areaH = std::max(120.0f, mainContentBottomY - ImGui::GetCursorScreenPos().y - 12.0f);

                if (Syn::UI::BeginInsetPanel("##AudioPlayerInset", ImVec2(0.0f, areaH), ImVec2(0.0f, 0.0f),
                    ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse))
                {
                    if (hasAudio) {
                        RenderWaveformArea(vm, state, areaH);
                    } else {
                        const auto& p = Syn::UI::GetTheme().palette;
                        const char* msg = "Select an audio clip from Audio Resources to inspect and play.";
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

    void AudioViewportView::RenderHeaderBar(AudioViewportViewModel& vm, const AudioViewportState& state) {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;
        const float barH = ImGui::GetFrameHeight();
        const ImVec2 btnSize(barH + 2.0f, barH);
        constexpr float kGap = 3.0f;
        constexpr float kSpeedW = 54.0f;
        constexpr float kVolSliderW = 92.0f;
        const bool hasAudio = (state.currentAudioData != nullptr && state.duration > 0.0f);

        ImGui::BeginChild("##AudioPlayerHeaderBar", ImVec2(0.0f, barH), false,
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 origin = ImGui::GetCursorScreenPos();
        const float availW = ImGui::GetContentRegionAvail().x;
        const float midY = std::floor(origin.y + barH * 0.5f);
        const float pillH = std::max(20.0f, barH - 6.0f);

        // Measure center transport cluster and right utility cluster so transport stays mathematically centered
        const float centerClusterW = (btnSize.x * 6.0f) + (kGap * 5.0f);

        const std::string timeStr = std::format("{} / {}",
            FormatTimecode(state.currentTime),
            FormatTimecode(state.duration));
        ImVec2 timeTs{};
        {
            Syn::UI::ScopedFont mono(theme.fonts.mono);
            timeTs = ImGui::CalcTextSize(timeStr.c_str());
        }

        const float playbackOptsW =
            btnSize.x + kGap + kSpeedW + 8.0f +       // Loop + Speed
            btnSize.x + 4.0f + kVolSliderW + 8.0f +   // Mute + Volume
            btnSize.x + kGap + btnSize.x;             // Fit + Settings

        const float idealCenterX = std::floor((availW - centerClusterW) * 0.5f);
        const float rightSpaceFromCenter = availW - (idealCenterX + centerClusterW + 12.0f);
        const bool showTimeInBar = (rightSpaceFromCenter >= playbackOptsW + timeTs.x + 12.0f);
        const float rightClusterW = playbackOptsW + (showTimeInBar ? (timeTs.x + 12.0f) : 0.0f);

        float centerX = idealCenterX;
        if (centerX + centerClusterW + 10.0f > availW - rightClusterW) {
            centerX = std::max(0.0f, availW - rightClusterW - centerClusterW - 10.0f);
        }

        // --- 1. Left Cluster: Icon + Track Name + Metadata Pills (exact single horizontal centerline) ---
        const float leftMaxX = origin.x + std::max(0.0f, centerX - 12.0f);
        ImVec2 leftCursor(origin.x + 2.0f, origin.y);

        if (leftMaxX > leftCursor.x + 40.0f) {
            dl->PushClipRect(origin, ImVec2(leftMaxX, origin.y + barH), true);
            if (state.currentAudioData) {
                const ImVec2 iconSz = ImGui::CalcTextSize(SYN_ICON_MUSIC);
                dl->AddText(ImVec2(std::floor(leftCursor.x), std::round(midY - iconSz.y * 0.5f)),
                    Syn::UI::ToU32(p.accentText), SYN_ICON_MUSIC);
                leftCursor.x += std::ceil(iconSz.x) + 8.0f;

                const std::string title = state.audioName.empty() ? "Audio Clip" : state.audioName;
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

                // Format pills only if they cleanly fit before center transport
                if (!state.extension.empty() && leftCursor.x + 46.0f < leftMaxX) {
                    DrawMetaPill(dl, leftCursor, midY, pillH, state.extension);
                }
                if (state.currentAudioData->sampleRate > 0 && leftCursor.x + 68.0f < leftMaxX) {
                    DrawMetaPill(dl, leftCursor, midY, pillH,
                        std::format("{:.1f} kHz", static_cast<double>(state.currentAudioData->sampleRate) / 1000.0));
                }
                if (state.currentAudioData->channels > 0 && leftCursor.x + 56.0f < leftMaxX) {
                    const std::string chLbl = (state.currentAudioData->channels == 1) ? "Mono"
                        : (state.currentAudioData->channels == 2 ? "Stereo" : std::format("{}ch", state.currentAudioData->channels));
                    DrawMetaPill(dl, leftCursor, midY, pillH, chLbl);
                }
            } else {
                const ImVec2 ts = ImGui::CalcTextSize("No audio selected");
                dl->AddText(ImVec2(std::floor(leftCursor.x), std::round(midY - ts.y * 0.5f)),
                    Syn::UI::ToU32(p.textMuted), "No audio selected");
            }
            dl->PopClipRect();
        }

        // --- 2. Center Cluster: Centered Media Transport Controls ---
        ImGui::SetCursorPos(ImVec2(centerX, 0.0f));
        ImGui::BeginDisabled(!hasAudio);
        if (Syn::UI::IconButton("##AudioJumpStart", SYN_ICON_FAST_BACKWARD, "Jump to Start", false, btnSize)) {
            vm.Dispatch(AudioViewportSeekIntent{ 0.0f });
        }
        ImGui::SameLine(0.0f, kGap);
        const std::string backTip = std::format("Skip Back {:.0f}s", _skipStepSeconds);
        if (Syn::UI::IconButton("##AudioStepBack", SYN_ICON_STEP_BACKWARD, backTip.c_str(), false, btnSize)) {
            vm.Dispatch(AudioViewportSkipIntent{ -_skipStepSeconds });
        }
        ImGui::SameLine(0.0f, kGap);
        if (Syn::UI::IconButton("##AudioPlayPause",
            state.isPlaying ? SYN_ICON_PAUSE : SYN_ICON_PLAY,
            state.isPlaying ? "Pause (Space)" : "Play (Space)",
            false, btnSize,
            state.isPlaying ? &p.success : nullptr))
        {
            vm.Dispatch(AudioViewportTogglePlayIntent{});
        }
        ImGui::SameLine(0.0f, kGap);
        if (Syn::UI::IconButton("##AudioStop", SYN_ICON_STOP, "Stop & Rewind", false, btnSize)) {
            vm.Dispatch(AudioViewportStopIntent{});
        }
        ImGui::SameLine(0.0f, kGap);
        const std::string fwdTip = std::format("Skip Forward {:.0f}s", _skipStepSeconds);
        if (Syn::UI::IconButton("##AudioStepFwd", SYN_ICON_STEP_FORWARD, fwdTip.c_str(), false, btnSize)) {
            vm.Dispatch(AudioViewportSkipIntent{ _skipStepSeconds });
        }
        ImGui::SameLine(0.0f, kGap);
        if (Syn::UI::IconButton("##AudioJumpEnd", SYN_ICON_FAST_FORWARD, "Jump to End", false, btnSize)) {
            vm.Dispatch(AudioViewportSeekIntent{ state.duration });
        }
        ImGui::EndDisabled();

        // --- 3. Right Cluster: Timecode + Loop + Speed + Mute + Volume + Fit + Settings ---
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
        if (Syn::UI::IconButton("##AudioLoop", SYN_ICON_LOOP,
            state.isLooping ? "Loop Playback (On)" : "Loop Playback (Off)",
            state.isLooping, btnSize,
            state.isLooping ? &p.accentHover : nullptr))
        {
            vm.Dispatch(AudioViewportToggleLoopIntent{});
        }

        ImGui::SameLine(0.0f, kGap);
        ImGui::SetNextItemWidth(kSpeedW);
        const std::string speedLabel = std::format("{:.2g}x", state.playbackSpeed);
        if (ImGui::BeginCombo("##AudioSpeed", speedLabel.c_str(), ImGuiComboFlags_NoArrowButton)) {
            constexpr float kSpeeds[] = { 0.25f, 0.5f, 0.75f, 1.0f, 1.25f, 1.5f, 2.0f };
            for (float spd : kSpeeds) {
                const bool isSel = (std::abs(state.playbackSpeed - spd) < 0.01f);
                const std::string opt = std::format("{:.2g}x", spd);
                if (ImGui::Selectable(opt.c_str(), isSel)) {
                    vm.Dispatch(AudioViewportSetSpeedIntent{ spd });
                }
                if (isSel) ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Playback speed / pitch");
        }

        ImGui::SameLine(0.0f, 8.0f);
        const char* volIcon = SYN_ICON_VOLUME_UP;
        if (state.isMuted || state.volume <= 0.001f) volIcon = SYN_ICON_VOLUME_MUTE;
        else if (state.volume < 0.5f) volIcon = SYN_ICON_VOLUME_DOWN;

        if (Syn::UI::IconButton("##AudioMute", volIcon, state.isMuted ? "Unmute" : "Mute",
            state.isMuted, btnSize,
            state.isMuted ? &p.warning : nullptr))
        {
            vm.Dispatch(AudioViewportToggleMuteIntent{});
        }

        ImGui::SameLine(0.0f, 4.0f);
        float volPct = state.isMuted ? 0.0f : (state.volume * 100.0f);
        ImGui::SetNextItemWidth(kVolSliderW);
        if (Syn::UI::SliderFloat("##AudioVolume", &volPct, 0.0f, 100.0f, "%.0f%%")) {
            vm.Dispatch(AudioViewportSetVolumeIntent{ volPct / 100.0f });
        }

        ImGui::SameLine(0.0f, 8.0f);
        ImGui::BeginDisabled(!hasAudio);
        if (Syn::UI::IconButton("##AudioFitView", SYN_ICON_FIT_VIEW, "Fit Waveform Range", false, btnSize)) {
            ResetViewRange(state);
        }
        ImGui::EndDisabled();

        ImGui::SameLine(0.0f, kGap);
        if (Syn::UI::IconButton("##AudioPlayerSettings", SYN_ICON_COG, "Audio Player Settings", false, btnSize)) {
            ImGui::OpenPopup("AudioPlayerSettingsPopup");
        }
        RenderSettingsPopup(state);

        ImGui::EndChild();
    }

    void AudioViewportView::RenderSettingsPopup(const AudioViewportState& state) {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;

        BeginStyledPopup();
        ImGui::SetNextWindowSizeConstraints(ImVec2(260.0f, 0.0f), ImVec2(320.0f, 360.0f));
        if (ImGui::BeginPopup("AudioPlayerSettingsPopup")) {
            {
                Syn::UI::ScopedFont titleFont(theme.fonts.semiBold);
                ImGui::TextColored(p.textPrimary, "Audio Player Settings");
            }
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            ImGui::TextColored(p.textSecondary, "Waveform Display");
            const float halfW = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
            if (Syn::UI::ToggleButton("Mirrored", _displayMode == WaveformDisplayMode::Mirrored, ImVec2(halfW, 26.0f))) {
                _displayMode = WaveformDisplayMode::Mirrored;
            }
            ImGui::SameLine();
            const bool canStereo = (state.currentAudioData == nullptr || state.currentAudioData->channels >= 2);
            ImGui::BeginDisabled(!canStereo);
            if (Syn::UI::ToggleButton("Stereo L/R", _displayMode == WaveformDisplayMode::StereoSplit, ImVec2(halfW, 26.0f))) {
                _displayMode = WaveformDisplayMode::StereoSplit;
            }
            ImGui::EndDisabled();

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

            Syn::UI::ToggleSwitch("Live Level Meter", &_showLevelMeter);
            ImGui::Spacing();
            Syn::UI::ToggleSwitch("dB Reference Guides", &_showDbGuides);

            ImGui::EndPopup();
        }
        EndStyledPopup();
    }

    void AudioViewportView::RenderWaveformArea(AudioViewportViewModel& vm, const AudioViewportState& state, float height) {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;
        ImDrawList* dl = ImGui::GetWindowDrawList();

        const ImVec2 areaOrigin = ImGui::GetCursorScreenPos();
        const float totalW = std::max(140.0f, ImGui::GetContentRegionAvail().x);
        const float totalH = std::max(90.0f, height);

        const float meterReservedW = (_showLevelMeter && totalW > 240.0f) ? kMeterW : 0.0f;
        const float waveLeft = areaOrigin.x;
        const float waveW = std::max(60.0f, totalW - meterReservedW);
        const float bodyTop = areaOrigin.y + kRulerH;
        const float bodyH = std::max(30.0f, totalH - kRulerH - kRangeBarH);
        const float bodyBot = bodyTop + bodyH;

        // Validate visible time window
        const float maxTime = std::max(0.01f, state.duration);
        if (_viewEndTime <= _viewStartTime || _viewEndTime > maxTime + 1e-3f) {
            _viewStartTime = 0.0f;
            _viewEndTime = maxTime;
        }
        const float minSpan = std::min(0.05f, maxTime);
        _viewStartTime = std::clamp(_viewStartTime, 0.0f, std::max(0.0f, maxTime - minSpan));
        _viewEndTime = std::clamp(_viewEndTime, _viewStartTime + minSpan, maxTime);

        const ImVec2 mousePos = ImGui::GetMousePos();
        const bool windowHovered = ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);
        const bool inRuler = (mousePos.x >= waveLeft && mousePos.x <= waveLeft + waveW &&
                              mousePos.y >= areaOrigin.y && mousePos.y < bodyTop);
        const bool inWaveBody = (mousePos.x >= waveLeft && mousePos.x <= waveLeft + waveW &&
                                 mousePos.y >= bodyTop && mousePos.y < bodyBot);
        const bool inRangeBar = (mousePos.x >= waveLeft && mousePos.x <= waveLeft + waveW &&
                                 mousePos.y >= bodyBot && mousePos.y <= bodyBot + kRangeBarH);

        // Mouse wheel zoom: Ctrl+Wheel in waveform, or plain wheel over top ruler OR bottom range bar
        if (windowHovered && ImGui::GetIO().MouseWheel != 0.0f) {
            const float wheel = ImGui::GetIO().MouseWheel;
            if ((inWaveBody && ImGui::GetIO().KeyCtrl) || inRuler || inRangeBar) {
                const float curSpan = _viewEndTime - _viewStartTime;
                const float zoomFactor = (wheel > 0.0f) ? 0.80f : 1.25f;
                const float newSpan = std::clamp(curSpan * zoomFactor, minSpan, maxTime);

                float pivotT = (_viewStartTime + _viewEndTime) * 0.5f;
                float ratio = 0.5f;
                if (!inRangeBar) {
                    pivotT = XToTime(mousePos.x, waveLeft, waveW);
                    ratio = (curSpan > 1e-5f) ? ((pivotT - _viewStartTime) / curSpan) : 0.5f;
                }

                _viewStartTime = pivotT - ratio * newSpan;
                _viewEndTime = _viewStartTime + newSpan;
                if (_viewStartTime < 0.0f) {
                    _viewStartTime = 0.0f;
                    _viewEndTime = std::min(maxTime, newSpan);
                }
                if (_viewEndTime > maxTime) {
                    _viewEndTime = maxTime;
                    _viewStartTime = std::max(0.0f, maxTime - newSpan);
                }
            }
        }

        // Middle-mouse horizontal pan
        if (windowHovered && (inWaveBody || inRuler) && ImGui::IsMouseClicked(ImGuiMouseButton_Middle)) {
            _isPanning = true;
            _panStartMouseX = mousePos.x;
            _panStartViewStart = _viewStartTime;
            _panStartViewEnd = _viewEndTime;
        }
        if (_isPanning) {
            if (ImGui::IsMouseDown(ImGuiMouseButton_Middle)) {
                const float span = _panStartViewEnd - _panStartViewStart;
                const float usableW = std::max(1.0f, waveW - kWavePadX * 2.0f);
                const float deltaT = ((_panStartMouseX - mousePos.x) / usableW) * span;
                float ns = _panStartViewStart + deltaT;
                float ne = _panStartViewEnd + deltaT;
                if (ns < 0.0f) { ne -= ns; ns = 0.0f; }
                if (ne > maxTime) { ns -= (ne - maxTime); ne = maxTime; }
                _viewStartTime = std::max(0.0f, ns);
                _viewEndTime = std::min(maxTime, ne);
            } else {
                _isPanning = false;
            }
        }

        // 1. Unified warm-dark surfaces
        dl->AddRectFilled(areaOrigin, ImVec2(areaOrigin.x + totalW, bodyTop), Syn::UI::ToU32(p.bgWindow));
        dl->AddRectFilled(ImVec2(areaOrigin.x, bodyTop), ImVec2(areaOrigin.x + totalW, areaOrigin.y + totalH), Syn::UI::ToU32(p.bgInset));
        dl->AddLine(ImVec2(areaOrigin.x, bodyTop), ImVec2(areaOrigin.x + totalW, bodyTop), Syn::UI::ToU32(p.borderSubtle), 1.0f);

        // 2. Top Time Ruler ticks ONLY (no vertical grid lines across waveform body)
        const float visibleSpan = _viewEndTime - _viewStartTime;
        const float majorStep = ComputeNiceTimeStep(visibleSpan, waveW);
        constexpr int kMinorDiv = 5;
        const float minorStep = majorStep / static_cast<float>(kMinorDiv);

        const float firstMajor = std::max(0.0f, std::floor(_viewStartTime / majorStep) * majorStep);

        dl->PushClipRect(ImVec2(waveLeft, areaOrigin.y), ImVec2(waveLeft + waveW, bodyTop), true);
        {
            Syn::UI::ScopedFont mono(theme.fonts.mono);
            const ImU32 tickMajorCol = Syn::UI::WithAlphaU32(p.textMuted, 0.65f);
            const ImU32 tickMinorCol = Syn::UI::WithAlphaU32(p.textMuted, 0.28f);

            for (float t = firstMajor; t <= _viewEndTime + majorStep * 0.5f; t += majorStep) {
                if (t > maxTime + 1e-4f) break;
                const float x = std::floor(TimeToX(t, waveLeft, waveW)) + 0.5f;
                if (x >= waveLeft - 2.0f && x <= waveLeft + waveW + 2.0f) {
                    dl->AddLine(ImVec2(x, bodyTop - 9.0f), ImVec2(x, bodyTop), tickMajorCol, 1.0f);
                    const std::string lbl = FormatRulerLabel(t, majorStep);
                    dl->AddText(ImVec2(x + 4.0f, areaOrigin.y + 4.0f), Syn::UI::ToU32(p.textMuted), lbl.c_str());
                }

                for (int m = 1; m < kMinorDiv; ++m) {
                    const float mt = t + static_cast<float>(m) * minorStep;
                    if (mt > maxTime) break;
                    const float mx = std::floor(TimeToX(mt, waveLeft, waveW)) + 0.5f;
                    if (mx >= waveLeft && mx <= waveLeft + waveW) {
                        dl->AddLine(ImVec2(mx, bodyTop - 4.0f), ImVec2(mx, bodyTop), tickMinorCol, 1.0f);
                    }
                }
            }
        }
        dl->PopClipRect();

        // 3. Interactive Waveform Rendering (Mirrored or Stereo Split)
        const CpuAudioData& audio = *state.currentAudioData;
        const bool stereoSplit = (_displayMode == WaveformDisplayMode::StereoSplit && audio.channels >= 2);
        const int laneCount = stereoSplit ? 2 : 1;
        const float laneH = bodyH / static_cast<float>(laneCount);
        const float playheadX = TimeToX(state.currentTime, waveLeft, waveW);

        dl->PushClipRect(ImVec2(waveLeft, bodyTop), ImVec2(waveLeft + waveW, bodyBot), true);

        const float drawLeft = waveLeft + kWavePadX;
        const float drawRight = waveLeft + waveW - kWavePadX;
        const float drawW = std::max(1.0f, drawRight - drawLeft);

        const ImU32 playedFillCol   = Syn::UI::ToU32(Syn::UI::WithAlpha(p.accent, 0.34f));
        const ImU32 playedEdgeCol   = Syn::UI::ToU32(p.accentHover);
        const ImU32 unplayedFillCol = Syn::UI::ToU32(Syn::UI::WithAlpha(p.textMuted, 0.16f));
        const ImU32 unplayedEdgeCol = Syn::UI::ToU32(Syn::UI::WithAlpha(p.textSecondary, 0.55f));
        const ImU32 zeroLineCol     = Syn::UI::WithAlphaU32(p.borderSubtle, 0.70f);
        const ImU32 dbGuideCol      = Syn::UI::WithAlphaU32(p.borderSubtle, 0.28f);

        constexpr float kBarStride = 2.0f;
        const int numCols = std::max(1, static_cast<int>(drawW / kBarStride));

        for (int lane = 0; lane < laneCount; ++lane) {
            const float laneTop = bodyTop + static_cast<float>(lane) * laneH;
            const float laneMidY = laneTop + laneH * 0.5f;
            const float maxAmpPx = std::max(4.0f, laneH * 0.44f);
            const int chFilter = stereoSplit ? lane : -1;

            if (lane > 0) {
                dl->AddLine(ImVec2(waveLeft, laneTop), ImVec2(waveLeft + waveW, laneTop), Syn::UI::ToU32(p.borderSubtle), 1.0f);
            }

            // Optional subtle -6 dB reference lines (amplitude = 0.5)
            if (_showDbGuides) {
                const float db6Offset = maxAmpPx * 0.5f;
                dl->AddLine(ImVec2(drawLeft, laneMidY - db6Offset), ImVec2(drawRight, laneMidY - db6Offset), dbGuideCol, 1.0f);
                dl->AddLine(ImVec2(drawLeft, laneMidY + db6Offset), ImVec2(drawRight, laneMidY + db6Offset), dbGuideCol, 1.0f);
            }

            // Subtle center zero-crossing line
            dl->AddLine(ImVec2(drawLeft, laneMidY), ImVec2(drawRight, laneMidY), zeroLineCol, 1.0f);

            for (int c = 0; c < numCols; ++c) {
                const float x0 = drawLeft + static_cast<float>(c) * kBarStride;
                const float x1 = std::min(drawRight, x0 + kBarStride);
                const float t0 = XToTime(x0, waveLeft, waveW);
                const float t1 = XToTime(x1, waveLeft, waveW);

                float minAmp = 0.0f;
                float maxAmp = 0.0f;
                SampleAudioRange(audio, t0, t1, state.duration, chFilter, minAmp, maxAmp);

                const float yTop = laneMidY - std::clamp(maxAmp, -1.0f, 1.0f) * maxAmpPx;
                const float yBot = laneMidY - std::clamp(minAmp, -1.0f, 1.0f) * maxAmpPx;
                const float clampedTop = std::min(yTop, laneMidY - 0.5f);
                const float clampedBot = std::max(yBot, laneMidY + 0.5f);

                const bool isPlayed = (x0 <= playheadX);
                const ImU32 fillCol = isPlayed ? playedFillCol : unplayedFillCol;
                const ImU32 edgeCol = isPlayed ? playedEdgeCol : unplayedEdgeCol;

                // Soft body bar + crisp peak highlight caps
                dl->AddRectFilled(ImVec2(x0, clampedTop), ImVec2(std::max(x0 + 1.2f, x1 - 0.5f), clampedBot), fillCol);
                dl->AddLine(ImVec2(x0, clampedTop), ImVec2(x1, clampedTop), edgeCol, 1.2f);
                dl->AddLine(ImVec2(x0, clampedBot), ImVec2(x1, clampedBot), edgeCol, 1.2f);
            }

            // Channel tag in Stereo Split mode
            if (stereoSplit) {
                Syn::UI::ScopedFont mono(theme.fonts.mono);
                const char* tag = (lane == 0) ? "L" : "R";
                const ImVec2 tMin(waveLeft + 6.0f, laneTop + 5.0f);
                const ImVec2 tMax(tMin.x + 18.0f, tMin.y + 16.0f);
                Syn::UI::DrawInsetWell(dl, tMin, tMax, Syn::UI::ToU32(p.bgWindow), Syn::UI::ToU32(p.borderSubtle), 3.0f);
                const ImVec2 ts = ImGui::CalcTextSize(tag);
                dl->AddText(ImVec2(tMin.x + (18.0f - ts.x) * 0.5f, tMin.y + (16.0f - ts.y) * 0.5f),
                    Syn::UI::ToU32(p.textSecondary), tag);
            }
        }

        // Hover crosshair hairline + floating timestamp pill
        if (windowHovered && inWaveBody && !_isScrubbing && !_isPanning && _rangeDragMode == 0) {
            const float hoverT = std::clamp(XToTime(mousePos.x, waveLeft, waveW), 0.0f, state.duration);
            const float hx = std::floor(mousePos.x) + 0.5f;
            dl->AddLine(ImVec2(hx, bodyTop), ImVec2(hx, bodyBot), Syn::UI::WithAlphaU32(p.textMuted, 0.35f), 1.0f);

            const std::string hLbl = FormatTimecode(hoverT);
            Syn::UI::ScopedFont mono(theme.fonts.mono);
            const ImVec2 ts = ImGui::CalcTextSize(hLbl.c_str());
            const float pillW = ts.x + 10.0f;
            const float pillH = ts.y + 6.0f;
            const float px = std::clamp(hx + 6.0f, waveLeft + 4.0f, waveLeft + waveW - pillW - 4.0f);
            const float py = bodyTop + 6.0f;
            dl->AddRectFilled(ImVec2(px, py), ImVec2(px + pillW, py + pillH), Syn::UI::ToU32(Syn::UI::WithAlpha(p.bgPopup, 0.92f)), 4.0f);
            dl->AddRect(ImVec2(px, py), ImVec2(px + pillW, py + pillH), Syn::UI::ToU32(p.borderControl), 4.0f, 0, 1.0f);
            dl->AddText(ImVec2(px + 5.0f, py + 3.0f), Syn::UI::ToU32(p.textPrimary), hLbl.c_str());
        }

        dl->PopClipRect();

        // Interactive Scrubbing across both Ruler AND Waveform body
        ImGui::SetCursorScreenPos(ImVec2(waveLeft, areaOrigin.y));
        ImGui::InvisibleButton("##AudioWaveScrubHit", ImVec2(waveW, kRulerH + bodyH));
        if (ImGui::IsItemActivated()) {
            _isScrubbing = true;
        }
        if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
            vm.Dispatch(AudioViewportTogglePlayIntent{});
            _isScrubbing = false;
        }
        if (_isScrubbing) {
            if (ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
                const float t = std::clamp(XToTime(mousePos.x, waveLeft, waveW), 0.0f, state.duration);
                vm.Dispatch(AudioViewportSeekIntent{ t });
            } else {
                _isScrubbing = false;
            }
        }

        // 4. Playhead Needle + Top Cap (matching AnimationSequencerView)
        dl->PushClipRect(ImVec2(waveLeft, areaOrigin.y), ImVec2(waveLeft + waveW, bodyBot), true);
        {
            const float px = std::floor(playheadX) + 0.5f;
            if (px >= waveLeft - 8.0f && px <= waveLeft + waveW + 8.0f) {
                dl->AddLine(ImVec2(px, areaOrigin.y + 10.0f), ImVec2(px, bodyBot), Syn::UI::ToU32(p.accentHover), 1.5f);

                const ImVec2 capPts[5] = {
                    ImVec2(px - 5.5f, areaOrigin.y + 2.0f),
                    ImVec2(px + 5.5f, areaOrigin.y + 2.0f),
                    ImVec2(px + 5.5f, areaOrigin.y + 10.5f),
                    ImVec2(px,        areaOrigin.y + 16.0f),
                    ImVec2(px - 5.5f, areaOrigin.y + 10.5f)
                };
                dl->AddConvexPolyFilled(capPts, 5, Syn::UI::ToU32(p.accent));
                dl->AddPolyline(capPts, 5, Syn::UI::ToU32(p.accentHover), ImDrawFlags_Closed, 1.0f);
            }
        }
        dl->PopClipRect();

        // 5. Right-Side Live Stereo Level Meter
        if (meterReservedW > 0.0f) {
            RenderLevelMeter(state, waveLeft + waveW, meterReservedW, areaOrigin.y, totalH);
        }

        // 6. Bottom Sleek Range / Zoom Scrollbar
        RenderRangeScrollbar(state, waveLeft, waveW, bodyBot, kRangeBarH);
    }

    void AudioViewportView::RenderLevelMeter(const AudioViewportState& state, float leftX, float width, float topY, float height) {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;
        ImDrawList* dl = ImGui::GetWindowDrawList();

        dl->AddLine(ImVec2(leftX, topY), ImVec2(leftX, topY + height), Syn::UI::ToU32(p.borderSubtle), 1.0f);

        // Header "dB" label in ruler zone
        {
            Syn::UI::ScopedFont mono(theme.fonts.mono);
            const ImVec2 ts = ImGui::CalcTextSize("dB");
            dl->AddText(ImVec2(leftX + (width - ts.x) * 0.5f, topY + (kRulerH - ts.y) * 0.5f),
                Syn::UI::ToU32(p.textMuted), "dB");
        }

        const float meterTop = topY + kRulerH + 8.0f;
        const float meterBot = topY + height - 22.0f;
        const float meterH = std::max(20.0f, meterBot - meterTop);

        const float padX = 7.0f;
        const float gap = 4.0f;
        const float barW = std::max(4.0f, (width - padX * 2.0f - gap) * 0.5f);

        const float levels[2] = {
            LinearToMeterNorm(state.liveLevelLeft),
            LinearToMeterNorm(state.liveLevelRight)
        };
        const float peaks[2] = {
            LinearToMeterNorm(state.peakHoldLeft),
            LinearToMeterNorm(state.peakHoldRight)
        };
        const char* labels[2] = { "L", "R" };

        for (int ch = 0; ch < 2; ++ch) {
            const float bx = leftX + padX + static_cast<float>(ch) * (barW + gap);
            const ImVec2 wellMin(bx, meterTop);
            const ImVec2 wellMax(bx + barW, meterBot);
            Syn::UI::DrawInsetWell(dl, wellMin, wellMax, Syn::UI::ToU32(p.bgDeepest), Syn::UI::ToU32(p.borderDark), 2.5f);

            const float fillNorm = levels[ch];
            if (fillNorm > 0.005f) {
                const float fillH = fillNorm * (meterH - 2.0f);
                const float fillTopY = meterBot - 1.0f - fillH;

                // Segmented green -> amber -> red studio zones (0..0.72 green, 0.72..0.90 warning, 0.90..1.0 error)
                const auto drawZone = [&](float z0, float z1, const ImVec4& col) {
                    const float clampedTop = std::min(fillNorm, z1);
                    if (clampedTop <= z0) return;
                    const float y0 = meterBot - 1.0f - clampedTop * (meterH - 2.0f);
                    const float y1 = meterBot - 1.0f - z0 * (meterH - 2.0f);
                    dl->AddRectFilled(ImVec2(bx + 1.0f, y0), ImVec2(bx + barW - 1.0f, y1), Syn::UI::ToU32(col), 1.5f);
                };

                drawZone(0.00f, 0.72f, p.success);
                drawZone(0.72f, 0.90f, p.warning);
                drawZone(0.90f, 1.00f, p.error);
                (void)fillTopY;
            }

            // Crisp peak-hold tick
            if (peaks[ch] > 0.02f) {
                const float py = meterBot - 1.0f - peaks[ch] * (meterH - 2.0f);
                const ImVec4 peakCol = (peaks[ch] > 0.90f) ? p.error : (peaks[ch] > 0.72f ? p.warning : p.textPrimary);
                dl->AddLine(ImVec2(bx + 1.0f, py), ImVec2(bx + barW - 1.0f, py), Syn::UI::ToU32(peakCol), 1.5f);
            }

            // Channel label below bar
            Syn::UI::ScopedFont mono(theme.fonts.mono);
            const ImVec2 ls = ImGui::CalcTextSize(labels[ch]);
            dl->AddText(ImVec2(bx + (barW - ls.x) * 0.5f, meterBot + 4.0f), Syn::UI::ToU32(p.textMuted), labels[ch]);
        }
    }

    void AudioViewportView::RenderRangeScrollbar(const AudioViewportState& state, float leftX, float width, float y, float height) {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;
        ImDrawList* dl = ImGui::GetWindowDrawList();

        const float maxT = std::max(0.01f, state.duration);
        const ImVec2 barMin(leftX, y);
        const ImVec2 barMax(leftX + width, y + height);
        dl->AddRectFilled(barMin, barMax, Syn::UI::ToU32(p.bgInset));
        dl->AddLine(ImVec2(leftX, y), ImVec2(leftX + width, y), Syn::UI::ToU32(p.borderSubtle), 1.0f);

        const float trackPad = 4.0f;
        const float trackLeft = leftX + trackPad;
        const float trackW = std::max(20.0f, width - trackPad * 2.0f);
        const float t0 = std::clamp(_viewStartTime / maxT, 0.0f, 1.0f);
        const float t1 = std::clamp(_viewEndTime / maxT, t0, 1.0f);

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
            _rangeDragStartViewStart = _viewStartTime;
            _rangeDragStartViewEnd = _viewEndTime;
            if (overLeftGrip)       _rangeDragMode = 2;
            else if (overRightGrip) _rangeDragMode = 3;
            else if (overBody)      _rangeDragMode = 1;
        }

        if (_rangeDragMode != 0) {
            if (ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
                const float deltaT = ((mp.x - _rangeDragStartMouseX) / trackW) * maxT;
                const float minSpan = std::min(0.05f, maxT);
                if (_rangeDragMode == 1) {
                    const float span = _rangeDragStartViewEnd - _rangeDragStartViewStart;
                    const float ns = std::clamp(_rangeDragStartViewStart + deltaT, 0.0f, std::max(0.0f, maxT - span));
                    _viewStartTime = ns;
                    _viewEndTime = ns + span;
                } else if (_rangeDragMode == 2) {
                    _viewStartTime = std::clamp(_rangeDragStartViewStart + deltaT, 0.0f, _viewEndTime - minSpan);
                } else if (_rangeDragMode == 3) {
                    _viewEndTime = std::clamp(_rangeDragStartViewEnd + deltaT, _viewStartTime + minSpan, maxT);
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

        dl->AddRectFilled(ImVec2(hMin.x + 2.0f, hMin.y + 2.5f), ImVec2(hMin.x + 4.5f, hMax.y - 2.5f),
            Syn::UI::ToU32(p.textMuted), 1.0f);
        dl->AddRectFilled(ImVec2(hMax.x - 4.5f, hMin.y + 2.5f), ImVec2(hMax.x - 2.0f, hMax.y - 2.5f),
            Syn::UI::ToU32(p.textMuted), 1.0f);

        const std::string rangeStr = std::format("{} - {}",
            FormatTimecode(_viewStartTime),
            FormatTimecode(_viewEndTime));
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