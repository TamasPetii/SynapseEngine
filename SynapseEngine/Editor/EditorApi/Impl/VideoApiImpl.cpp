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

#include "VideoApiImpl.h"
#include "Engine/Image/SamplerNames.h"
#include <algorithm>
#include <cctype>
#include <filesystem>

namespace Syn {
    namespace {
        std::string ExtractUpperExtension(const std::string& pathStr, bool isNetwork) {
            std::string clean = pathStr;
            if (const size_t q = clean.find('?'); q != std::string::npos) {
                clean = clean.substr(0, q);
            }
            std::string ext = std::filesystem::path(clean).extension().string();
            if (!ext.empty() && ext[0] == '.') {
                ext.erase(ext.begin());
            }
            std::transform(ext.begin(), ext.end(), ext.begin(),
                [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
            if (!ext.empty()) return ext;
            return isNetwork ? "STREAM" : "VIDEO";
        }

        std::string ExtractDisplayName(const std::string& pathStr, uint32_t id) {
            std::string clean = pathStr;
            if (const size_t q = clean.find('?'); q != std::string::npos) {
                clean = clean.substr(0, q);
            }
            std::string name = std::filesystem::path(clean).filename().string();
            if (name.empty()) {
                name = pathStr.empty() ? ("Video #" + std::to_string(id)) : pathStr;
            }
            return name;
        }

        float DurationMicrosToSeconds(int64_t durationUs) {
            if (durationUs <= 0) return 0.0f;
            return static_cast<float>(static_cast<double>(durationUs) / 1'000'000.0);
        }
    }

    std::vector<VideoItemData> VideoApiImpl::GetAllVideos() {
        if (!_videoManager) return {};

        std::vector<VideoItemData> result;
        const auto paths = _videoManager->GetResourcePaths();

        for (uint32_t i = 0; i < paths.size(); ++i) {
            if (_videoManager->GetEntryState(i) == ResourceState::Ready) {
                VideoItemData item;
                item.id = i;
                item.path = paths[i];
                item.name = ExtractDisplayName(paths[i], i);

                if (auto stream = _videoManager->GetResource(i)) {
                    item.isPlaying = stream->isPlaying.load(std::memory_order_relaxed);
                    if (stream->video) {
                        const VideoInfo& info = stream->video->info;
                        item.width = info.width;
                        item.height = info.height;
                        item.frameRate = info.frameRate;
                        item.durationSeconds = DurationMicrosToSeconds(info.duration);
                        item.isNetworkStream = info.isNetworkStream;
                        item.extension = ExtractUpperExtension(paths[i], info.isNetworkStream);
                    }
                    if (auto img = stream->GetActiveDisplayImage()) {
                        item.gpuMemoryBytes = static_cast<uint64_t>(img->GetAllocatedSize());
                        if (item.width == 0) item.width = img->GetExtent().width;
                        if (item.height == 0) item.height = img->GetExtent().height;
                    }
                } else {
                    item.extension = ExtractUpperExtension(paths[i], false);
                }

                item.handle = GetVideoTextureHandle(i);
                result.push_back(std::move(item));
            }
        }

        return result;
    }

    uint64_t VideoApiImpl::GetVersion() const {
        return _videoManager ? _videoManager->GetVersion() : 0;
    }

    void VideoApiImpl::SetSelected(uint32_t videoId) {
        _selectedVideoId = videoId;
    }

    uint32_t VideoApiImpl::GetSelected() const {
        return _selectedVideoId;
    }

    bool VideoApiImpl::GetVideoMetadata(uint32_t videoId, VideoMetadata& outMetadata) const {
        if (!_videoManager || videoId == INVALID_VIDEO_ID) return false;

        auto stream = _videoManager->GetResource(videoId);
        if (!stream || !stream->video) return false;

        const auto paths = _videoManager->GetResourcePaths();
        const std::string pathStr = (videoId < paths.size()) ? paths[videoId] : "";
        const VideoInfo& info = stream->video->info;

        outMetadata = {};
        outMetadata.id = videoId;
        outMetadata.path = pathStr;
        outMetadata.name = ExtractDisplayName(pathStr, videoId);
        outMetadata.extension = ExtractUpperExtension(pathStr, info.isNetworkStream);
        outMetadata.codecName = info.codecName.empty() ? "Unknown" : info.codecName;
        outMetadata.width = info.width;
        outMetadata.height = info.height;
        outMetadata.frameRate = info.frameRate;
        outMetadata.durationSeconds = DurationMicrosToSeconds(info.duration);
        outMetadata.bitRate = info.bitRate;
        outMetadata.pixelFormat = static_cast<uint32_t>(info.format);
        outMetadata.extradataBytes = static_cast<uint64_t>(info.extradata.size());
        outMetadata.isNetworkStream = info.isNetworkStream;
        outMetadata.isPlaying = stream->isPlaying.load(std::memory_order_relaxed);
        outMetadata.isLooping = stream->isLooping.load(std::memory_order_relaxed);
        outMetadata.playbackSpeed = stream->playbackSpeed.load(std::memory_order_relaxed);
        outMetadata.currentTimeSeconds = static_cast<float>(stream->currentTimeSeconds.load(std::memory_order_relaxed));
        outMetadata.decodedFrameIndex = stream->decodedFrameIndex.load(std::memory_order_relaxed);

        {
            std::lock_guard<std::mutex> lock(stream->imageMutex);
            outMetadata.usesGpuDecode = (stream->video->convertedImage != nullptr);
            uint64_t totalVram = 0;
            if (stream->video->image) totalVram += static_cast<uint64_t>(stream->video->image->GetAllocatedSize());
            if (stream->video->convertedImage) totalVram += static_cast<uint64_t>(stream->video->convertedImage->GetAllocatedSize());
            outMetadata.gpuMemoryBytes = totalVram;

            auto activeImg = stream->video->convertedImage ? stream->video->convertedImage : stream->video->image;
            if (activeImg) {
                if (outMetadata.width == 0) outMetadata.width = activeImg->GetExtent().width;
                if (outMetadata.height == 0) outMetadata.height = activeImg->GetExtent().height;
                if (outMetadata.pixelFormat == 0) outMetadata.pixelFormat = static_cast<uint32_t>(activeImg->GetFormat());
            }
        }

        return true;
    }

    TextureHandle VideoApiImpl::GetVideoTextureHandle(uint32_t videoId) {
        if (!_videoManager || !_imageManager || !_guiTextureManager || videoId == INVALID_VIDEO_ID) {
            return InvalidTextureHandle;
        }

        auto stream = _videoManager->GetResource(videoId);
        if (!stream) return InvalidTextureHandle;

        auto activeImg = stream->GetActiveDisplayImage();
        if (!activeImg) return InvalidTextureHandle;

        VkImageView view = activeImg->GetView();
        if (view == VK_NULL_HANDLE) return InvalidTextureHandle;

        auto it = _viewHandleCache.find(view);
        if (it == _viewHandleCache.end()) {
            auto sampler = _imageManager->GetSampler(SamplerNames::LinearClampEdge);
            if (!sampler) return InvalidTextureHandle;

            TextureHandle handle = _guiTextureManager->RegisterTexture(view, sampler->Handle());
            it = _viewHandleCache.emplace(view, handle).first;
        }

        return _guiTextureManager->GetImGuiTextureID(it->second);
    }

    uint32_t VideoApiImpl::LoadVideoFromFile(const std::string& filePath) {
        if (!_videoManager || filePath.empty()) return INVALID_VIDEO_ID;
        const uint32_t id = _videoManager->LoadVideoAsync(filePath);
        _selectedVideoId = id;
        return id;
    }

    uint32_t VideoApiImpl::LoadVideoFromUrl(const std::string& url) {
        if (!_videoManager || url.empty()) return INVALID_VIDEO_ID;
        const uint32_t id = _videoManager->LoadVideoFromNetworkAsync(url);
        _selectedVideoId = id;
        return id;
    }

    void VideoApiImpl::Play(uint32_t videoId) {
        if (_videoManager && videoId != INVALID_VIDEO_ID) _videoManager->Play(videoId);
    }

    void VideoApiImpl::Pause(uint32_t videoId) {
        if (_videoManager && videoId != INVALID_VIDEO_ID) _videoManager->Pause(videoId);
    }

    void VideoApiImpl::Stop(uint32_t videoId) {
        if (_videoManager && videoId != INVALID_VIDEO_ID) _videoManager->Stop(videoId);
    }

    void VideoApiImpl::Seek(uint32_t videoId, float timeInSeconds) {
        if (_videoManager && videoId != INVALID_VIDEO_ID) _videoManager->Seek(videoId, static_cast<double>(timeInSeconds));
    }

    void VideoApiImpl::StepFrame(uint32_t videoId) {
        if (_videoManager && videoId != INVALID_VIDEO_ID) _videoManager->StepFrame(videoId);
    }

    void VideoApiImpl::SetLooping(uint32_t videoId, bool looping) {
        if (_videoManager && videoId != INVALID_VIDEO_ID) _videoManager->SetLooping(videoId, looping);
    }

    void VideoApiImpl::SetPlaybackSpeed(uint32_t videoId, float speed) {
        if (_videoManager && videoId != INVALID_VIDEO_ID) _videoManager->SetPlaybackSpeed(videoId, speed);
    }

    bool VideoApiImpl::IsPlaying(uint32_t videoId) const {
        if (!_videoManager || videoId == INVALID_VIDEO_ID) return false;
        auto stream = _videoManager->GetResource(videoId);
        return stream ? stream->isPlaying.load(std::memory_order_relaxed) : false;
    }

    bool VideoApiImpl::IsLooping(uint32_t videoId) const {
        if (!_videoManager || videoId == INVALID_VIDEO_ID) return false;
        auto stream = _videoManager->GetResource(videoId);
        return stream ? stream->isLooping.load(std::memory_order_relaxed) : false;
    }

    float VideoApiImpl::GetPlaybackSpeed(uint32_t videoId) const {
        if (!_videoManager || videoId == INVALID_VIDEO_ID) return 1.0f;
        auto stream = _videoManager->GetResource(videoId);
        return stream ? stream->playbackSpeed.load(std::memory_order_relaxed) : 1.0f;
    }

    float VideoApiImpl::GetPlaybackTime(uint32_t videoId) const {
        if (!_videoManager || videoId == INVALID_VIDEO_ID) return 0.0f;
        auto stream = _videoManager->GetResource(videoId);
        return stream ? static_cast<float>(stream->currentTimeSeconds.load(std::memory_order_relaxed)) : 0.0f;
    }

    float VideoApiImpl::GetDuration(uint32_t videoId) const {
        if (!_videoManager || videoId == INVALID_VIDEO_ID) return 0.0f;
        auto stream = _videoManager->GetResource(videoId);
        if (!stream || !stream->video) return 0.0f;
        return DurationMicrosToSeconds(stream->video->info.duration);
    }

    uint64_t VideoApiImpl::GetDecodedFrameIndex(uint32_t videoId) const {
        if (!_videoManager || videoId == INVALID_VIDEO_ID) return 0;
        auto stream = _videoManager->GetResource(videoId);
        return stream ? stream->decodedFrameIndex.load(std::memory_order_relaxed) : 0;
    }
}
