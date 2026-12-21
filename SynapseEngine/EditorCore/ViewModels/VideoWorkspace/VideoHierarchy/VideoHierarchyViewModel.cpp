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

#include "VideoHierarchyViewModel.h"
#include <algorithm>
#include <cctype>

namespace Syn {
    namespace {
        std::string ToLowerStr(const std::string& s) {
            std::string out = s;
            std::transform(out.begin(), out.end(), out.begin(),
                [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return out;
        }
    }

    VideoHierarchyViewModel::VideoHierarchyViewModel(IVideoApi* videoApi, IFileDialogApi* fileDialogApi, std::string defaultAssetPath)
        : _videoApi(videoApi)
        , _fileDialogApi(fileDialogApi)
        , _defaultAssetPath(std::move(defaultAssetPath))
    {}

    void VideoHierarchyViewModel::SyncWithEngine() {
        if (!_videoApi) return;

        const uint64_t currentVersion = _videoApi->GetVersion();
        const uint32_t currentSelection = _videoApi->GetSelected();

        if (currentVersion != _lastEngineVersion || _isDirty) {
            RebuildList();
            _lastEngineVersion = currentVersion;
            _isDirty = false;
        }

        // Keep live video frame handles & playing flags fresh
        for (auto& node : _state.filteredNodes) {
            node.handle = _videoApi->GetVideoTextureHandle(node.id);
            node.isPlaying = _videoApi->IsPlaying(node.id);
        }

        if (_state.selectedVideoId != currentSelection) {
            _state.selectedVideoId = currentSelection;
        }
    }

    void VideoHierarchyViewModel::Dispatch(const VideoHierarchyIntent& intent) {
        std::visit([this](auto&& arg) {
            using T = std::decay_t<decltype(arg)>;

            if constexpr (std::is_same_v<T, VideoHierarchySelectIntent>) {
                if (_videoApi) {
                    _videoApi->SetSelected(arg.videoId);
                }
            }
            else if constexpr (std::is_same_v<T, VideoHierarchyPlayIntent>) {
                if (_videoApi && arg.videoId != INVALID_VIDEO_ID) {
                    _videoApi->SetSelected(arg.videoId);
                    _videoApi->Play(arg.videoId);
                }
            }
            else if constexpr (std::is_same_v<T, VideoHierarchyPauseIntent>) {
                if (_videoApi && arg.videoId != INVALID_VIDEO_ID) {
                    _videoApi->Pause(arg.videoId);
                }
            }
            else if constexpr (std::is_same_v<T, VideoHierarchySetSearchIntent>) {
                if (_state.searchQuery != arg.query) {
                    _state.searchQuery = arg.query;
                    _isDirty = true;
                }
            }
            else if constexpr (std::is_same_v<T, VideoHierarchyRefreshIntent>) {
                _isDirty = true;
            }
            else if constexpr (std::is_same_v<T, VideoHierarchySetViewModeIntent>) {
                _state.viewMode = arg.mode;
            }
            else if constexpr (std::is_same_v<T, VideoHierarchySetSortModeIntent>) {
                if (_state.sortMode != arg.mode) {
                    _state.sortMode = arg.mode;
                    _isDirty = true;
                }
            }
            else if constexpr (std::is_same_v<T, VideoHierarchySetThumbnailSizeIntent>) {
                _state.thumbnailSize = std::clamp(arg.size, 56.0f, 160.0f);
            }
            else if constexpr (std::is_same_v<T, VideoHierarchyOpenFileDialogIntent>) {
                if (_fileDialogApi && _videoApi) {
                    FileDialogArgs args;
                    args.Title = "Load Video Clip";
                    args.Filters = "Video files{.mp4,.mkv,.avi,.mov,.webm},.*";
                    args.DefaultPath = _defaultAssetPath;
                    _fileDialogApi->OpenFile(args, [this](const std::string& path) {
                        if (_videoApi && !path.empty()) {
                            _videoApi->LoadVideoFromFile(path);
                            _isDirty = true;
                        }
                    });
                }
            }
            else if constexpr (std::is_same_v<T, VideoHierarchyLoadUrlIntent>) {
                if (_videoApi && !arg.url.empty()) {
                    _videoApi->LoadVideoFromUrl(arg.url);
                    _isDirty = true;
                }
            }
        }, intent);
    }

    void VideoHierarchyViewModel::RebuildList() {
        if (!_videoApi) return;

        _state.filteredNodes.clear();
        auto allVideos = _videoApi->GetAllVideos();

        const std::string searchLower = ToLowerStr(_state.searchQuery);

        for (const auto& video : allVideos) {
            const std::string nameLower = ToLowerStr(video.name);
            const std::string pathLower = ToLowerStr(video.path);
            const std::string extLower  = ToLowerStr(video.extension);

            if (searchLower.empty() ||
                nameLower.find(searchLower) != std::string::npos ||
                pathLower.find(searchLower) != std::string::npos ||
                extLower.find(searchLower) != std::string::npos)
            {
                VideoHierarchyNode node;
                node.id = video.id;
                node.name = video.name;
                node.path = video.path;
                node.extension = video.extension;
                node.width = video.width;
                node.height = video.height;
                node.frameRate = video.frameRate;
                node.durationSeconds = video.durationSeconds;
                node.gpuMemoryBytes = video.gpuMemoryBytes;
                node.isPlaying = video.isPlaying;
                node.isNetworkStream = video.isNetworkStream;
                node.handle = video.handle;
                _state.filteredNodes.push_back(std::move(node));
            }
        }

        std::sort(_state.filteredNodes.begin(), _state.filteredNodes.end(),
            [mode = _state.sortMode](const VideoHierarchyNode& a, const VideoHierarchyNode& b) {
                switch (mode) {
                    case VideoSortMode::NameAsc:        return ToLowerStr(a.name) < ToLowerStr(b.name);
                    case VideoSortMode::NameDesc:       return ToLowerStr(a.name) > ToLowerStr(b.name);
                    case VideoSortMode::ResolutionDesc: {
                        const uint64_t pa = static_cast<uint64_t>(a.width) * a.height;
                        const uint64_t pb = static_cast<uint64_t>(b.width) * b.height;
                        if (pa != pb) return pa > pb;
                        return ToLowerStr(a.name) < ToLowerStr(b.name);
                    }
                    case VideoSortMode::DurationDesc:
                        if (a.durationSeconds != b.durationSeconds) return a.durationSeconds > b.durationSeconds;
                        return ToLowerStr(a.name) < ToLowerStr(b.name);
                    case VideoSortMode::FrameRateDesc:
                        if (a.frameRate != b.frameRate) return a.frameRate > b.frameRate;
                        return ToLowerStr(a.name) < ToLowerStr(b.name);
                    case VideoSortMode::MemoryDesc:
                        if (a.gpuMemoryBytes != b.gpuMemoryBytes) return a.gpuMemoryBytes > b.gpuMemoryBytes;
                        return ToLowerStr(a.name) < ToLowerStr(b.name);
                    case VideoSortMode::IdAsc:          return a.id < b.id;
                    case VideoSortMode::IdDesc:         return a.id > b.id;
                    default:                            return a.id < b.id;
                }
            });
    }
}
