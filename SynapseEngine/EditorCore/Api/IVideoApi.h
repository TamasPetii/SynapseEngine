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
#include <vector>
#include <string>
#include "IApi.h"
#include "EditorCore/Types/TextureHandle.h"

namespace Syn
{
    constexpr uint32_t INVALID_VIDEO_ID = 0xFFFFFFFF;

    struct VideoItemData {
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

    struct VideoMetadata {
        uint32_t id = INVALID_VIDEO_ID;
        std::string name;
        std::string path;
        std::string extension;
        std::string codecName;
        uint32_t width = 0;
        uint32_t height = 0;
        double frameRate = 0.0;
        float durationSeconds = 0.0f;
        int64_t bitRate = 0;
        uint32_t pixelFormat = 0;
        uint64_t gpuMemoryBytes = 0;
        uint64_t extradataBytes = 0;
        bool usesGpuDecode = false;
        bool isNetworkStream = false;
        bool isPlaying = false;
        bool isLooping = true;
        float playbackSpeed = 1.0f;
        float currentTimeSeconds = 0.0f;
        uint64_t decodedFrameIndex = 0;
    };

    class IVideoApi : public IApi {
    public:
        virtual ~IVideoApi() = default;

        virtual std::vector<VideoItemData> GetAllVideos() = 0;
        virtual uint64_t GetVersion() const = 0;

        virtual void SetSelected(uint32_t videoId) = 0;
        virtual uint32_t GetSelected() const = 0;

        virtual bool GetVideoMetadata(uint32_t videoId, VideoMetadata& outMetadata) const = 0;
        virtual TextureHandle GetVideoTextureHandle(uint32_t videoId) = 0;

        virtual uint32_t LoadVideoFromFile(const std::string& filePath) = 0;
        virtual uint32_t LoadVideoFromUrl(const std::string& url) = 0;

        virtual void Play(uint32_t videoId) = 0;
        virtual void Pause(uint32_t videoId) = 0;
        virtual void Stop(uint32_t videoId) = 0;
        virtual void Seek(uint32_t videoId, float timeInSeconds) = 0;
        virtual void StepFrame(uint32_t videoId) = 0;
        virtual void SetLooping(uint32_t videoId, bool looping) = 0;
        virtual void SetPlaybackSpeed(uint32_t videoId, float speed) = 0;

        virtual bool IsPlaying(uint32_t videoId) const = 0;
        virtual bool IsLooping(uint32_t videoId) const = 0;
        virtual float GetPlaybackSpeed(uint32_t videoId) const = 0;
        virtual float GetPlaybackTime(uint32_t videoId) const = 0;
        virtual float GetDuration(uint32_t videoId) const = 0;
        virtual uint64_t GetDecodedFrameIndex(uint32_t videoId) const = 0;
    };
}
