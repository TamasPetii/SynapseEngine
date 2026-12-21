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

#pragma once
#include <string>
#include <vector>
#include <cstdint>
#include "EditorCore/Api/IVideoApi.h"
#include "EditorCore/Types/TextureHandle.h"

namespace Syn {
    enum class VideoViewMode : uint8_t {
        Grid,
        List
    };

    enum class VideoSortMode : uint8_t {
        NameAsc,
        NameDesc,
        ResolutionDesc,
        DurationDesc,
        FrameRateDesc,
        MemoryDesc,
        IdAsc,
        IdDesc
    };

    struct VideoHierarchyNode {
        uint32_t id = INVALID_VIDEO_ID;
        std::string name;
        std::string path;
        std::string extension;

        uint32_t width = 0;
        uint32_t height = 0;
        double frameRate = 0.0;
        float durationSeconds = 0.0f;
        uint64_t gpuMemoryBytes = 0;
        bool isPlaying = false;
        bool isNetworkStream = false;

        TextureHandle handle = InvalidTextureHandle;
    };

    struct VideoHierarchyState {
        std::vector<VideoHierarchyNode> filteredNodes;
        uint32_t selectedVideoId = INVALID_VIDEO_ID;
        std::string searchQuery;

        VideoViewMode viewMode = VideoViewMode::Grid;
        VideoSortMode sortMode = VideoSortMode::NameAsc;
        float thumbnailSize = 104.0f;
    };
}
