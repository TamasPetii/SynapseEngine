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

#include "VideoPropertiesViewModel.h"
#include <vulkan/vulkan.h>
#include <format>

namespace Syn {
    namespace {
        std::string FormatVkPixelFormat(uint32_t fmt) {
            switch (static_cast<VkFormat>(fmt)) {
                case VK_FORMAT_R8G8B8A8_UNORM:               return "RGBA8_UNORM";
                case VK_FORMAT_R8G8B8A8_SRGB:                return "RGBA8_SRGB";
                case VK_FORMAT_B8G8R8A8_UNORM:               return "BGRA8_UNORM";
                case VK_FORMAT_B8G8R8A8_SRGB:                return "BGRA8_SRGB";
                case VK_FORMAT_G8_B8R8_2PLANE_420_UNORM:     return "NV12 (YUV 4:2:0)";
                case VK_FORMAT_G10X6_B10X6R10X6_2PLANE_420_UNORM_3PACK16: return "P010 (10-bit YUV)";
                case VK_FORMAT_UNDEFINED:                    return "Pending Decode";
                default:                                     return std::format("VkFormat({})", fmt);
            }
        }
    }

    VideoPropertiesViewModel::VideoPropertiesViewModel(IVideoApi* videoApi)
        : _videoApi(videoApi)
    {}

    void VideoPropertiesViewModel::SyncWithEngine() {
        if (!_videoApi) return;

        const uint32_t selectedId = _videoApi->GetSelected();
        const uint64_t version = _videoApi->GetVersion();

        if (_forceRefresh || selectedId != _lastSelectedId || version != _lastEngineVersion) {
            _lastSelectedId = selectedId;
            _lastEngineVersion = version;
            _forceRefresh = false;
            RefreshMetadata();
        }

        if (_state.hasSelection) {
            _state.previewHandle = _videoApi->GetVideoTextureHandle(_state.selectedVideoId);
            _state.metadata.isPlaying = _videoApi->IsPlaying(_state.selectedVideoId);
            _state.metadata.isLooping = _videoApi->IsLooping(_state.selectedVideoId);
            _state.metadata.playbackSpeed = _videoApi->GetPlaybackSpeed(_state.selectedVideoId);
            _state.metadata.currentTimeSeconds = _videoApi->GetPlaybackTime(_state.selectedVideoId);
            _state.metadata.decodedFrameIndex = _videoApi->GetDecodedFrameIndex(_state.selectedVideoId);

            // Refresh VRAM / format once first frame arrives
            if (_state.metadata.gpuMemoryBytes == 0 && _state.previewHandle != InvalidTextureHandle) {
                RefreshMetadata();
            }
        }
    }

    void VideoPropertiesViewModel::Dispatch(const VideoPropertiesIntent& intent) {
        std::visit([this](auto&& arg) {
            using T = std::decay_t<decltype(arg)>;
            if constexpr (std::is_same_v<T, VideoPropertiesRefreshIntent>) {
                _forceRefresh = true;
            }
        }, intent);
    }

    void VideoPropertiesViewModel::RefreshMetadata() {
        _state = {};
        if (!_videoApi || _lastSelectedId == INVALID_VIDEO_ID) return;

        VideoMetadata meta;
        if (!_videoApi->GetVideoMetadata(_lastSelectedId, meta)) return;

        _state.hasSelection = true;
        _state.selectedVideoId = _lastSelectedId;
        _state.pixelFormatName = FormatVkPixelFormat(meta.pixelFormat);
        _state.metadata = std::move(meta);
        _state.previewHandle = _videoApi->GetVideoTextureHandle(_lastSelectedId);
    }
}
