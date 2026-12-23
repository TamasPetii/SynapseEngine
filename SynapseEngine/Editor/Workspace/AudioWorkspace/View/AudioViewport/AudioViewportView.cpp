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
#include "Editor/Widgets/New/UiWidgets.h"
#include <algorithm>
#include <array>
#include <format>
#include <string>
#include <utility>
#include <vector>

namespace Syn
{
    static std::pair<float, float> SampleAudioRange(
        const CpuAudioData& data,
        float t0,
        float t1,
        float duration,
        int channelFilter
    ) {
        float outMin = 0.0f;
        float outMax = 0.0f;
        if (duration <= 0.0f || data.sampleRate == 0 || data.totalFrames == 0) return { outMin, outMax };

        const uint64_t f0 = std::min(static_cast<uint64_t>(std::max(0.0f, t0) * static_cast<float>(data.sampleRate)), data.totalFrames - 1);
        const uint64_t f1 = std::min(static_cast<uint64_t>(std::max(0.0f, t1) * static_cast<float>(data.sampleRate)) + 1, data.totalFrames);
        const uint64_t frameSpan = (f1 > f0) ? (f1 - f0) : 1;

        const bool canUseWaveform = (channelFilter < 0)
            && !data.waveform.empty()
            && (frameSpan >= std::max<uint64_t>(1, data.totalFrames / std::max<size_t>(1, data.waveform.size())));

        if (canUseWaveform) {
            const size_t wfN = data.waveform.size();
            const size_t i0 = std::min(wfN - 1, static_cast<size_t>((std::max(0.0f, t0) / duration) * static_cast<float>(wfN)));
            const size_t i1 = std::min(wfN, std::max(i0 + 1, static_cast<size_t>((std::max(0.0f, t1) / duration) * static_cast<float>(wfN))));
            for (size_t i = i0; i < i1; ++i) {
                outMin = std::min(outMin, data.waveform[i].minAmp);
                outMax = std::max(outMax, data.waveform[i].maxAmp);
            }
            return { outMin, outMax };
        }

        if (data.samples.empty() || data.channels == 0) return { outMin, outMax };
        const uint32_t ch = data.channels;
        const uint64_t step = std::max<uint64_t>(1, frameSpan / 48);

        for (uint64_t f = f0; f < f1; f += step) {
            const size_t base = static_cast<size_t>(f) * ch;
            if (base >= data.samples.size()) break;

            float s = 0.0f;
            if (channelFilter >= 0 && static_cast<uint32_t>(channelFilter) < ch && (base + channelFilter) < data.samples.size()) {
                s = data.samples[base + channelFilter];
            } else {
                for (uint32_t c = 0; c < ch && (base + c) < data.samples.size(); ++c) s += data.samples[base + c];
                s /= static_cast<float>(ch);
            }

            outMin = std::min(outMin, s);
            outMax = std::max(outMax, s);
        }

        return { outMin, outMax };
    }

    void AudioViewportView::ResetViewRange(const AudioViewportState& state) {
        _viewStartTime = 0.0f;
        _viewEndTime = std::max(0.01f, state.duration);
    }

    void AudioViewportView::Draw(AudioViewportViewModel& vm) {
        const AudioViewportState& state = vm.GetState();

        if (_lastAudioId != state.activeAudioId) {
            _lastAudioId = state.activeAudioId;
            ResetViewRange(state);
        }

        const bool hasAudio = (state.currentAudioData != nullptr && state.duration > 0.0f);

        UI::Window({
            .title   = keys.audio.player.window,
            .id      = keys.audio.player.window.id,
            .icon    = UI::Icon::Waveform,
            .padding = ImVec2(8.0f, 8.0f),
            .flags   = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse,
        }, [&] {
            if (hasAudio) {
                UI::OnWindowShortcut(ImGuiKey_Space, [&] { vm.Dispatch(AudioViewportTogglePlayIntent{}); });
            }

            std::vector<std::string> pills;
            if (state.currentAudioData) {
                if (!state.extension.empty()) pills.push_back(state.extension);
                if (state.currentAudioData->sampleRate > 0) pills.push_back(UI::FormatSampleRate(state.currentAudioData->sampleRate));
                if (state.currentAudioData->channels > 0) pills.push_back(UI::FormatChannels(state.currentAudioData->channels));
            }

            const std::string timecode = std::format("{} / {}", UI::FormatTimecode(state.currentTime), UI::FormatTimecode(state.duration));
            const std::string backTip = std::vformat(LanguageManager::Instance().Get(keys.audio.player.skip_back_fmt), std::make_format_args(_skipStepSeconds));
            const std::string fwdTip = std::vformat(LanguageManager::Instance().Get(keys.audio.player.skip_forward_fmt), std::make_format_args(_skipStepSeconds));

            UI::MediaPlayerHeader({
                .id                  = keys.audio.player.window.id,
                .hasMedia            = hasAudio,
                .mediaIcon           = UI::Icon::Music,
                .title               = state.audioName.empty() ? UI::UiText(keys.audio.player.default_title) : UI::Raw(state.audioName),
                .emptyTitle          = keys.audio.player.no_selection,
                .metaPills           = pills,
                .timecode            = timecode,
                .isPlaying           = state.isPlaying,
                .isLooping           = state.isLooping,
                .playbackSpeed       = state.playbackSpeed,
                .showVolume          = true,
                .isMuted             = state.isMuted,
                .volume              = state.volume,
                .disableFitWhenEmpty = true,
                .jumpStartTip        = keys.audio.player.jump_start_tip,
                .skipBackTip         = UI::Raw(backTip),
                .playTip             = keys.audio.player.play_tip,
                .pauseTip            = keys.audio.player.pause_tip,
                .stopTip             = keys.audio.player.stop_tip,
                .skipForwardTip      = UI::Raw(fwdTip),
                .endActionTip        = keys.audio.player.jump_end_tip,
                .loopOnTip           = keys.audio.player.loop_on_tip,
                .loopOffTip          = keys.audio.player.loop_off_tip,
                .speedTip            = keys.audio.player.speed_tip,
                .fitTip              = keys.audio.player.fit_tip,
                .settingsTip         = keys.audio.player.settings_tip,
                .onJumpStart         = [&] { vm.Dispatch(AudioViewportSeekIntent{ 0.0f }); },
                .onSkipBack          = [&] { vm.Dispatch(AudioViewportSkipIntent{ -_skipStepSeconds }); },
                .onTogglePlay        = [&] { vm.Dispatch(AudioViewportTogglePlayIntent{}); },
                .onStop              = [&] { vm.Dispatch(AudioViewportStopIntent{}); },
                .onSkipForward       = [&] { vm.Dispatch(AudioViewportSkipIntent{ _skipStepSeconds }); },
                .onEndAction         = [&] { vm.Dispatch(AudioViewportSeekIntent{ state.duration }); },
                .onToggleLoop        = [&] { vm.Dispatch(AudioViewportToggleLoopIntent{}); },
                .onSpeedChange       = [&](float spd) { vm.Dispatch(AudioViewportSetSpeedIntent{ spd }); },
                .onToggleMute        = [&] { vm.Dispatch(AudioViewportToggleMuteIntent{}); },
                .onVolumeChange      = [&](float vol) { vm.Dispatch(AudioViewportSetVolumeIntent{ vol }); },
                .onFitClick          = [&] { ResetViewRange(state); },
                .onSettingsClick     = [&] { UI::OpenPopup(keys.audio.player.settings_title.id); },
            });

            DrawSettingsPopup(state);
            UI::Space();

            UI::Card({
                .title = keys.audio.player.waveform_card,
                .id    = keys.audio.player.waveform_card.id,
                .icon  = UI::Icon::Waveform,
            }, [&] {
                const float areaH = UI::RemainingHeight(12.0f, 120.0f);

                UI::InsetPanel({
                    .id      = keys.audio.player.waveform_card.id,
                    .size    = ImVec2(0.0f, areaH),
                    .padding = ImVec2(0.0f, 0.0f),
                    .flags   = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse,
                }, [&] {
                    if (!hasAudio) {
                        UI::EmptyState({
                            .icon  = UI::Icon::Waveform,
                            .title = keys.audio.player.empty,
                        });
                        return;
                    }

                    const CpuAudioData& audio = *state.currentAudioData;
                    const bool stereoSplit = (_displayMode == WaveformDisplayMode::StereoSplit && audio.channels >= 2);

                    UI::WaveformCanvas({
                        .id                = keys.audio.player.waveform_card.id,
                        .height            = areaH,
                        .duration          = state.duration,
                        .currentTime       = state.currentTime,
                        .viewStart         = _viewStartTime,
                        .viewEnd           = _viewEndTime,
                        .stereoSplit       = stereoSplit,
                        .showLevelMeter    = _showLevelMeter,
                        .showDbGuides      = _showDbGuides,
                        .liveLevelLeft     = state.liveLevelLeft,
                        .liveLevelRight    = state.liveLevelRight,
                        .peakHoldLeft      = state.peakHoldLeft,
                        .peakHoldRight     = state.peakHoldRight,
                        .sampleRange       = [&](float t0, float t1, int chFilter) {
                            return SampleAudioRange(audio, t0, t1, state.duration, chFilter);
                        },
                        .onViewRangeChange = [&](float s, float e) {
                            _viewStartTime = s;
                            _viewEndTime = e;
                        },
                        .onSeek            = [&](float t) { vm.Dispatch(AudioViewportSeekIntent{ t }); },
                        .onDoubleClick     = [&] { vm.Dispatch(AudioViewportTogglePlayIntent{}); },
                    });
                });
            });
        });
    }

    void AudioViewportView::DrawSettingsPopup(const AudioViewportState& state) {
        UI::Popup({
            .id      = keys.audio.player.settings_title.id,
            .width   = 260.0f,
            .padding = ImVec2(10.0f, 9.0f),
        }, [&] {
            UI::Text({
                .text     = keys.audio.player.settings_title,
                .tone     = UI::TextTone::Primary,
                .semiBold = true,
            });
            UI::Divider();

            UI::Text({
                .text = keys.audio.player.waveform_display,
                .tone = UI::TextTone::Secondary,
            });

            const bool canStereo = (state.currentAudioData == nullptr || state.currentAudioData->channels >= 2);
            const std::array<UI::SegmentedTabOption<WaveformDisplayMode>, 2> modeOptions{{
                { WaveformDisplayMode::Mirrored,    keys.audio.player.mirrored,  UI::Icon::None, false      },
                { WaveformDisplayMode::StereoSplit, keys.audio.player.stereo_lr, UI::Icon::None, !canStereo },
            }};

            UI::SegmentedTabs<WaveformDisplayMode>({
                .id       = keys.audio.player.waveform_display.id,
                .value    = _displayMode,
                .height   = 26.0f,
                .options  = modeOptions,
                .onChange = [&](WaveformDisplayMode mode) { _displayMode = mode; },
            });

            UI::Space();

            UI::Text({
                .text = keys.audio.player.skip_step,
                .tone = UI::TextTone::Secondary,
            });

            static const std::array<UI::SegmentedTabOption<float>, 3> skipOptions{{
                { 1.0f,  UI::Raw("1s")  },
                { 5.0f,  UI::Raw("5s")  },
                { 10.0f, UI::Raw("10s") },
            }};

            UI::SegmentedTabs<float>({
                .id       = keys.audio.player.skip_step.id,
                .value    = _skipStepSeconds,
                .height   = 24.0f,
                .options  = skipOptions,
                .onChange = [&](float step) { _skipStepSeconds = step; },
            });

            UI::Divider();

            UI::ToggleSwitch({
                .label = keys.audio.player.live_level_meter,
                .bind  = &_showLevelMeter,
            });

            UI::Space();

            UI::ToggleSwitch({
                .label = keys.audio.player.db_guides,
                .bind  = &_showDbGuides,
            });
        });
    }
}
