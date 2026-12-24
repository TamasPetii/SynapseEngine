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

#include "AudioViewportViewModel.h"
#include <algorithm>
#include <cmath>

namespace Syn {
    namespace {
        void SampleInstantLevels(const CpuAudioData& data, float currentTime, float gain,
                                 float& outLeft, float& outRight)
        {
            outLeft = 0.0f;
            outRight = 0.0f;
            if (data.samples.empty() || data.channels == 0 || data.sampleRate == 0 || data.totalFrames == 0) {
                return;
            }

            const uint64_t centerFrame = std::min(
                static_cast<uint64_t>(std::max(0.0f, currentTime) * static_cast<float>(data.sampleRate)),
                data.totalFrames - 1);

            constexpr uint64_t kWindowFrames = 512;
            const uint64_t startFrame = (centerFrame > kWindowFrames / 2) ? (centerFrame - kWindowFrames / 2) : 0;
            const uint64_t endFrame = std::min(data.totalFrames, startFrame + kWindowFrames);

            float peakL = 0.0f;
            float peakR = 0.0f;
            const uint32_t ch = data.channels;

            for (uint64_t f = startFrame; f < endFrame; ++f) {
                const size_t base = static_cast<size_t>(f) * ch;
                if (base >= data.samples.size()) break;

                const float sL = std::abs(data.samples[base]);
                if (sL > peakL) peakL = sL;

                if (ch >= 2 && (base + 1) < data.samples.size()) {
                    const float sR = std::abs(data.samples[base + 1]);
                    if (sR > peakR) peakR = sR;
                } else {
                    peakR = peakL;
                }
            }

            outLeft = std::clamp(peakL * gain, 0.0f, 1.0f);
            outRight = std::clamp(peakR * gain, 0.0f, 1.0f);
        }
    }

    AudioViewportViewModel::AudioViewportViewModel(IAudioApi* audioApi)
        : _audioApi(audioApi) {}

    void AudioViewportViewModel::SyncWithEngine() {
        if (!_audioApi) return;

        const uint32_t selectedId = _audioApi->GetSelected();

        if (_state.activeAudioId != selectedId) {
            _state.activeAudioId = selectedId;
            _audioApi->Stop();
            _state.liveLevelLeft = 0.0f;
            _state.liveLevelRight = 0.0f;
            _state.peakHoldLeft = 0.0f;
            _state.peakHoldRight = 0.0f;

            if (_state.activeAudioId != INVALID_AUDIO_ID) {
                _state.currentAudioData = _audioApi->GetAudioCpuData(_state.activeAudioId);
                _state.duration = _audioApi->GetDuration();
                AudioMetadata meta;
                if (_audioApi->GetAudioMetadata(_state.activeAudioId, meta)) {
                    _state.audioName = meta.name;
                    _state.extension = meta.extension;
                } else {
                    _state.audioName.clear();
                    _state.extension.clear();
                }
            } else {
                _state.currentAudioData = nullptr;
                _state.duration = 0.0f;
                _state.audioName.clear();
                _state.extension.clear();
            }
        }

        _state.isPlaying = _audioApi->IsPlaying();
        _state.currentTime = _audioApi->GetPlaybackTime();
        _state.volume = _audioApi->GetVolume();
        _state.isMuted = _audioApi->IsMuted();
        _state.playbackSpeed = _audioApi->GetPlaybackSpeed();
        _state.isLooping = _audioApi->IsLooping();

        // Update live VU / peak-hold meters smoothly
        float targetL = 0.0f;
        float targetR = 0.0f;
        if (_state.isPlaying && _state.currentAudioData) {
            const float effectiveGain = _state.isMuted ? 0.0f : _state.volume;
            SampleInstantLevels(*_state.currentAudioData, _state.currentTime, effectiveGain, targetL, targetR);
        }

        constexpr float kAttack = 0.55f;
        constexpr float kRelease = 0.14f;
        constexpr float kPeakDecay = 0.012f;

        _state.liveLevelLeft  += (targetL - _state.liveLevelLeft)  * (targetL > _state.liveLevelLeft  ? kAttack : kRelease);
        _state.liveLevelRight += (targetR - _state.liveLevelRight) * (targetR > _state.liveLevelRight ? kAttack : kRelease);

        _state.peakHoldLeft  = std::max(_state.liveLevelLeft,  std::max(0.0f, _state.peakHoldLeft  - kPeakDecay));
        _state.peakHoldRight = std::max(_state.liveLevelRight, std::max(0.0f, _state.peakHoldRight - kPeakDecay));
    }

    void AudioViewportViewModel::Dispatch(const AudioViewportIntent& intent) {
        if (!_audioApi) return;

        std::visit([this](auto&& arg) {
            using T = std::decay_t<decltype(arg)>;

            if constexpr (std::is_same_v<T, AudioViewportSetVolumeIntent>) {
                _audioApi->SetVolume(arg.volume);
                if (arg.volume > 0.001f && _audioApi->IsMuted()) {
                    _audioApi->SetMuted(false);
                }
            }
            else if constexpr (std::is_same_v<T, AudioViewportToggleMuteIntent>) {
                _audioApi->SetMuted(!_audioApi->IsMuted());
            }
            else if constexpr (std::is_same_v<T, AudioViewportSetSpeedIntent>) {
                _audioApi->SetPlaybackSpeed(arg.speed);
            }
            else if constexpr (std::is_same_v<T, AudioViewportToggleLoopIntent>) {
                _audioApi->SetLooping(!_audioApi->IsLooping());
            }
            else if (_state.activeAudioId != INVALID_AUDIO_ID) {
                if constexpr (std::is_same_v<T, AudioViewportPlayIntent>) {
                    _audioApi->Play();
                }
                else if constexpr (std::is_same_v<T, AudioViewportPauseIntent>) {
                    _audioApi->Pause();
                }
                else if constexpr (std::is_same_v<T, AudioViewportTogglePlayIntent>) {
                    if (_audioApi->IsPlaying()) {
                        _audioApi->Pause();
                    } else {
                        _audioApi->Play();
                    }
                }
                else if constexpr (std::is_same_v<T, AudioViewportStopIntent>) {
                    _audioApi->Stop();
                }
                else if constexpr (std::is_same_v<T, AudioViewportSeekIntent>) {
                    const float clamped = std::clamp(arg.timeInSeconds, 0.0f, std::max(0.0f, _state.duration));
                    _audioApi->SetPlaybackTime(clamped);
                }
                else if constexpr (std::is_same_v<T, AudioViewportSkipIntent>) {
                    const float target = std::clamp(_audioApi->GetPlaybackTime() + arg.deltaSeconds, 0.0f, std::max(0.0f, _state.duration));
                    _audioApi->SetPlaybackTime(target);
                }
            }
        }, intent);
    }
}