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
#include "EditorCore/Api/IVideoApi.h"
#include "Engine/Video/VideoManager.h"
#include "Engine/Image/ImageManager.h"
#include "Editor/Manager/GuiTextureManager.h"
#include <unordered_map>

namespace Syn {
    class VideoApiImpl : public IVideoApi {
    public:
        VideoApiImpl(VideoManager* videoManager, ImageManager* imageManager, GuiTextureManager* guiTextureManager)
            : _videoManager(videoManager), _imageManager(imageManager), _guiTextureManager(guiTextureManager) {}

        std::vector<VideoItemData> GetAllVideos() override;
        uint64_t GetVersion() const override;

        void SetSelected(uint32_t videoId) override;
        uint32_t GetSelected() const override;

        bool GetVideoMetadata(uint32_t videoId, VideoMetadata& outMetadata) const override;
        TextureHandle GetVideoTextureHandle(uint32_t videoId) override;

        uint32_t LoadVideoFromFile(const std::string& filePath) override;
        uint32_t LoadVideoFromUrl(const std::string& url) override;

        void Play(uint32_t videoId) override;
        void Pause(uint32_t videoId) override;
        void Stop(uint32_t videoId) override;
        void Seek(uint32_t videoId, float timeInSeconds) override;
        void StepFrame(uint32_t videoId) override;
        void SetLooping(uint32_t videoId, bool looping) override;
        void SetPlaybackSpeed(uint32_t videoId, float speed) override;

        bool IsPlaying(uint32_t videoId) const override;
        bool IsLooping(uint32_t videoId) const override;
        float GetPlaybackSpeed(uint32_t videoId) const override;
        float GetPlaybackTime(uint32_t videoId) const override;
        float GetDuration(uint32_t videoId) const override;
        uint64_t GetDecodedFrameIndex(uint32_t videoId) const override;

    private:
        VideoManager* _videoManager = nullptr;
        ImageManager* _imageManager = nullptr;
        GuiTextureManager* _guiTextureManager = nullptr;
        uint32_t _selectedVideoId = INVALID_VIDEO_ID;
        std::unordered_map<VkImageView, TextureHandle> _viewHandleCache;
    };
}
