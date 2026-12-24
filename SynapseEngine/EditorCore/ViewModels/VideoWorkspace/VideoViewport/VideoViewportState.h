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
#include <cstdint>
#include <string>
#include "EditorCore/Api/IVideoApi.h"
#include "EditorCore/Types/TextureHandle.h"

namespace Syn {
    struct VideoViewportState {
        uint32_t activeVideoId = INVALID_VIDEO_ID;
        std::string videoName;
        std::string extension;
        TextureHandle frameHandle = InvalidTextureHandle;

        uint32_t width = 0;
        uint32_t height = 0;
        double frameRate = 0.0;

        bool isPlaying = false;
        bool isLooping = true;
        float playbackSpeed = 1.0f;
        float currentTime = 0.0f;
        float duration = 0.0f;
        uint64_t decodedFrameIndex = 0;
        bool isNetworkStream = false;
    };
}
