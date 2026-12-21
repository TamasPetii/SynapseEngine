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
#include "Engine/SynApi.h"
#include "Engine/Manager/AddressResourceManager.h"
#include "Engine/Video/Builder/VideoBuilder.h"
#include "Engine/Video/Uploader/IGpuVideoUploader.h"
#include "Engine/Video/Converter/IGpuVideoConverter.h"
#include "Engine/Video/Source/IVideoSource.h"
#include "Engine/Video/Data/Video.h"
#include <thread>
#include <atomic>
#include <mutex>
#include <vector>
#include <chrono>
#include <functional>

namespace Syn {

    struct VideoStreamState {
        std::unique_ptr<IVideoSource> source;
        std::shared_ptr<Video> video;
        std::unique_ptr<IGpuVideoConverter> converter;
        std::unique_ptr<IGpuVideoUploader> uploader;

        std::atomic<bool> isUploading = false;
        std::mutex stagingMutex;
        std::unique_ptr<Vk::Buffer> activeStagingBuffer;
        mutable std::mutex imageMutex;

        std::atomic<bool> isPlaying{ true };
        std::atomic<bool> isLooping{ true };
        std::atomic<float> playbackSpeed{ 1.0f };
        std::atomic<double> currentTimeSeconds{ 0.0 };
        std::atomic<uint64_t> decodedFrameIndex{ 0 };

        std::atomic<bool> stopRequested{ false };
        std::atomic<bool> stepOnceRequested{ false };
        std::atomic<double> seekTargetSeconds{ -1.0 };

        bool hasStarted = false;
        std::chrono::steady_clock::time_point lastDecodeTime;

        std::shared_ptr<Vk::Image> GetActiveDisplayImage() const {
            std::lock_guard<std::mutex> lock(imageMutex);
            if (!video) return nullptr;
            return video->convertedImage ? video->convertedImage : video->image;
        }
    };

    struct VideoManagerCallbacks {
        std::function<void(uint32_t, VkImageView)> updateVideoTexture;
    };

    class SYN_API VideoManager : public AddressResourceManager<VideoStreamState, uint32_t> {
    public:
        VideoManager(uint32_t framesInFlight, std::shared_ptr<VideoBuilder> builder, VideoManagerCallbacks callbacks);
        ~VideoManager() override;

        uint32_t LoadVideoAsync(const std::string& filePath);
        uint32_t LoadVideoFromNetworkAsync(const std::string& url);

        void Play(uint32_t videoId);
        void Pause(uint32_t videoId);
        void Stop(uint32_t videoId);
        void Seek(uint32_t videoId, double timeInSeconds);
        void StepFrame(uint32_t videoId);
        void SetLooping(uint32_t videoId, bool looping);
        void SetPlaybackSpeed(uint32_t videoId, float speed);

        void UpdateVideoBindlessBatch(std::span<const std::pair<uint32_t, VkImageView>> updates);

    protected:
        void FlushDirtyResources() override;
        void StartGpuUpload(EntryType& entry) override;
        void FinalizeResource(EntryType& entry) override;

    private:
        void StreamingThreadLoop();

    private:
        VideoManagerCallbacks _callbacks;
        std::shared_ptr<VideoBuilder> _builder;

        std::thread _streamingThread;
        std::atomic<bool> _isRunning;
    };
}