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

#include "VideoViewportViewModel.h"
#include <algorithm>

namespace Syn {
    VideoViewportViewModel::VideoViewportViewModel(IVideoApi* videoApi)
        : _videoApi(videoApi)
    {}

    void VideoViewportViewModel::SyncWithEngine() {
        if (!_videoApi) return;

        const uint32_t selectedId = _videoApi->GetSelected();

        if (_state.activeVideoId != selectedId) {
            _state = {};
            _state.activeVideoId = selectedId;

            if (_state.activeVideoId != INVALID_VIDEO_ID) {
                VideoMetadata meta;
                if (_videoApi->GetVideoMetadata(_state.activeVideoId, meta)) {
                    _state.videoName = meta.name;
                    _state.extension = meta.extension;
                    _state.width = meta.width;
                    _state.height = meta.height;
                    _state.frameRate = meta.frameRate;
                    _state.duration = meta.durationSeconds;
                    _state.isNetworkStream = meta.isNetworkStream;
                }
            }
        }

        if (_state.activeVideoId != INVALID_VIDEO_ID) {
            _state.frameHandle = _videoApi->GetVideoTextureHandle(_state.activeVideoId);
            _state.isPlaying = _videoApi->IsPlaying(_state.activeVideoId);
            _state.isLooping = _videoApi->IsLooping(_state.activeVideoId);
            _state.playbackSpeed = _videoApi->GetPlaybackSpeed(_state.activeVideoId);
            _state.currentTime = _videoApi->GetPlaybackTime(_state.activeVideoId);
            _state.duration = _videoApi->GetDuration(_state.activeVideoId);
            _state.decodedFrameIndex = _videoApi->GetDecodedFrameIndex(_state.activeVideoId);

            // Populate metadata once async load completes
            if (_state.width == 0) {
                VideoMetadata meta;
                if (_videoApi->GetVideoMetadata(_state.activeVideoId, meta)) {
                    _state.videoName = meta.name;
                    _state.extension = meta.extension;
                    _state.width = meta.width;
                    _state.height = meta.height;
                    _state.frameRate = meta.frameRate;
                    _state.duration = meta.durationSeconds;
                    _state.isNetworkStream = meta.isNetworkStream;
                }
            }
        }
    }

    void VideoViewportViewModel::Dispatch(const VideoViewportIntent& intent) {
        if (!_videoApi || _state.activeVideoId == INVALID_VIDEO_ID) return;

        const uint32_t id = _state.activeVideoId;

        std::visit([this, id](auto&& arg) {
            using T = std::decay_t<decltype(arg)>;

            if constexpr (std::is_same_v<T, VideoViewportPlayIntent>) {
                _videoApi->Play(id);
            }
            else if constexpr (std::is_same_v<T, VideoViewportPauseIntent>) {
                _videoApi->Pause(id);
            }
            else if constexpr (std::is_same_v<T, VideoViewportTogglePlayIntent>) {
                if (_videoApi->IsPlaying(id)) {
                    _videoApi->Pause(id);
                } else {
                    _videoApi->Play(id);
                }
            }
            else if constexpr (std::is_same_v<T, VideoViewportStopIntent>) {
                _videoApi->Stop(id);
            }
            else if constexpr (std::is_same_v<T, VideoViewportSeekIntent>) {
                const float maxT = std::max(0.0f, _state.duration);
                const float clamped = (maxT > 0.0f) ? std::clamp(arg.timeInSeconds, 0.0f, maxT) : std::max(0.0f, arg.timeInSeconds);
                _videoApi->Seek(id, clamped);
            }
            else if constexpr (std::is_same_v<T, VideoViewportSkipIntent>) {
                const float cur = _videoApi->GetPlaybackTime(id);
                const float maxT = std::max(0.0f, _state.duration);
                const float target = (maxT > 0.0f) ? std::clamp(cur + arg.deltaSeconds, 0.0f, maxT) : std::max(0.0f, cur + arg.deltaSeconds);
                _videoApi->Seek(id, target);
            }
            else if constexpr (std::is_same_v<T, VideoViewportStepFrameIntent>) {
                _videoApi->StepFrame(id);
            }
            else if constexpr (std::is_same_v<T, VideoViewportSetSpeedIntent>) {
                _videoApi->SetPlaybackSpeed(id, arg.speed);
            }
            else if constexpr (std::is_same_v<T, VideoViewportToggleLoopIntent>) {
                _videoApi->SetLooping(id, !_videoApi->IsLooping(id));
            }
        }, intent);
    }
}
