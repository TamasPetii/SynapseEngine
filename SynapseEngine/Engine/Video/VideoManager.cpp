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

#include "VideoManager.h"
#include "Engine/ServiceLocator.h"
#include "Engine/Vk/Context.h"
#include "Engine/Vk/Core/Device.h"
#include "Engine/Logger/SynLog.h"
#include "Engine/Vk/Rendering/GpuUploader.h"
#include "Engine/Image/ImageManager.h"
#include "Engine/Image/SamplerNames.h"
#include <algorithm>

namespace Syn
{
    VideoManager::VideoManager(uint32_t framesInFlight, std::shared_ptr<VideoBuilder> builder, VideoManagerCallbacks callbacks)
        : AddressResourceManager<VideoStreamState, uint32_t>(framesInFlight, 64, 16, 32),
        _callbacks(std::move(callbacks)),
        _builder(builder),
        _isRunning(true)
    {
        _streamingThread = std::thread(&VideoManager::StreamingThreadLoop, this);
    }

    VideoManager::~VideoManager() {
        _isRunning = false;
        if (_streamingThread.joinable()) {
            _streamingThread.join();
        }
    }

    uint32_t VideoManager::LoadVideoAsync(const std::string& filePath) {
        return this->InternalLoadAsync(filePath, [this, filePath]() {
            auto state = std::make_shared<VideoStreamState>();
            state->source = _builder->CreateSourceFromFile(filePath);
            state->video = std::make_shared<Video>();

            if (state->source) {
                VideoInfo info = state->source->GetInfo();
                info.isNetworkStream = true;
                state->video->info = info;
                state->converter = _builder->CreateConverter(info);
                state->uploader = _builder->CreateUploader(info);
            }

            return state;
            });
    }

    uint32_t VideoManager::LoadVideoFromNetworkAsync(const std::string& url) {
        return this->InternalLoadAsync(url, [this, url]() {
            auto state = std::make_shared<VideoStreamState>();
            state->source = _builder->CreateSourceFromNetwork(url);
            state->video = std::make_shared<Video>();

            if (state->source) {
                VideoInfo info = state->source->GetInfo();
                info.isNetworkStream = true;
                state->video->info = info;
                state->converter = _builder->CreateConverter(info);
                state->uploader = _builder->CreateUploader(info);
            }

            return state;
            });
    }

    void VideoManager::StartGpuUpload(EntryType& entry) {
        uint32_t entryId = this->_pathToId.at(entry.path);
        this->SetResourceState(entryId, ResourceState::Ready);
        this->MarkDirty(entryId);
    }

    void VideoManager::FinalizeResource(EntryType& entry) {}

    void VideoManager::FlushDirtyResources() {
        std::vector<std::pair<uint32_t, uint32_t>> addressUpdates;

        auto imageManager = ServiceLocator::Get<ImageManager>();
        uint32_t samplerIndex = imageManager ? imageManager->GetSamplerIndex(SamplerNames::LinearClampEdge) : 0;
        uint32_t textureData = (samplerIndex & 0x7FFFFFFF);

        this->ProcessDirtyReadyEntries(
            [this, &addressUpdates, textureData](uint32_t index, const EntryType& entry) {
                if (!entry.resource) return;
                auto targetImage = entry.resource->GetActiveDisplayImage();
                if (!targetImage) return;

                if (_callbacks.updateVideoTexture) {
                    _callbacks.updateVideoTexture(index, targetImage->GetView());
                }

                addressUpdates.push_back({ index, textureData });
            }
        );

        if (!addressUpdates.empty()) {
            this->WriteAddresses(addressUpdates);
        }
    }

    void VideoManager::Play(uint32_t videoId) {
        if (auto stream = GetResource(videoId)) {
            stream->isPlaying.store(true, std::memory_order_relaxed);
        }
    }

    void VideoManager::Pause(uint32_t videoId) {
        if (auto stream = GetResource(videoId)) {
            stream->isPlaying.store(false, std::memory_order_relaxed);
        }
    }

    void VideoManager::Stop(uint32_t videoId) {
        if (auto stream = GetResource(videoId)) {
            stream->isPlaying.store(false, std::memory_order_relaxed);
            stream->stopRequested.store(true, std::memory_order_release);
        }
    }

    void VideoManager::Seek(uint32_t videoId, double timeInSeconds) {
        if (auto stream = GetResource(videoId)) {
            stream->seekTargetSeconds.store(std::max(0.0, timeInSeconds), std::memory_order_release);
        }
    }

    void VideoManager::StepFrame(uint32_t videoId) {
        if (auto stream = GetResource(videoId)) {
            stream->isPlaying.store(false, std::memory_order_relaxed);
            stream->stepOnceRequested.store(true, std::memory_order_release);
        }
    }

    void VideoManager::SetLooping(uint32_t videoId, bool looping) {
        if (auto stream = GetResource(videoId)) {
            stream->isLooping.store(looping, std::memory_order_relaxed);
        }
    }

    void VideoManager::SetPlaybackSpeed(uint32_t videoId, float speed) {
        if (auto stream = GetResource(videoId)) {
            stream->playbackSpeed.store(std::clamp(speed, 0.25f, 4.0f), std::memory_order_relaxed);
        }
    }

    void VideoManager::UpdateVideoBindlessBatch(std::span<const std::pair<uint32_t, VkImageView>> updates) {
        if (updates.empty()) return;

        auto imageManager = ServiceLocator::Get<ImageManager>();
        uint32_t samplerIndex = imageManager ? imageManager->GetSamplerIndex(SamplerNames::LinearClampEdge) : 0;
        uint32_t textureData = (samplerIndex & 0x7FFFFFFF);

        std::vector<std::pair<uint32_t, uint32_t>> addressUpdates;
        addressUpdates.reserve(updates.size());

        for (const auto& u : updates) {
            if (_callbacks.updateVideoTexture) {
                _callbacks.updateVideoTexture(u.first, u.second);
            }
            addressUpdates.push_back({ u.first, textureData });
        }

        this->WriteAddresses(addressUpdates);
    }

    void VideoManager::StreamingThreadLoop()
    {
        while (_isRunning) {
            std::vector<std::pair<uint32_t, std::shared_ptr<VideoStreamState>>> activeStreams;

            {
                std::lock_guard lock(this->_mutex);
                for (auto& entry : this->_entries) {
                    if (entry.state == ResourceState::Ready && entry.resource) {
                        const bool hasWork =
                            entry.resource->isPlaying.load(std::memory_order_relaxed) ||
                            entry.resource->stopRequested.load(std::memory_order_acquire) ||
                            entry.resource->stepOnceRequested.load(std::memory_order_acquire) ||
                            entry.resource->seekTargetSeconds.load(std::memory_order_acquire) >= 0.0;
                        if (hasWork) {
                            activeStreams.push_back({ this->_pathToId.at(entry.path), entry.resource });
                        }
                    }
                }
            }

            for (auto& [streamId, stream] : activeStreams) {
                if (!stream->source || !stream->video || !stream->converter || !stream->uploader || stream->isUploading) {
                    continue;
                }

                bool forceDecodeNow = false;

                if (stream->stopRequested.exchange(false, std::memory_order_acq_rel)) {
                    stream->isPlaying.store(false, std::memory_order_relaxed);
                    stream->source->Reset();
                    stream->converter->Flush();
                    stream->currentTimeSeconds.store(0.0, std::memory_order_relaxed);
                    stream->decodedFrameIndex.store(0, std::memory_order_relaxed);
                    stream->hasStarted = false;
                    forceDecodeNow = true;
                }

                const double pendingSeek = stream->seekTargetSeconds.exchange(-1.0, std::memory_order_acq_rel);
                if (pendingSeek >= 0.0) {
                    stream->source->Seek(pendingSeek);
                    stream->converter->Flush();
                    stream->currentTimeSeconds.store(pendingSeek, std::memory_order_relaxed);
                    if (stream->video->info.frameRate > 0.0) {
                        stream->decodedFrameIndex.store(
                            static_cast<uint64_t>(pendingSeek * stream->video->info.frameRate),
                            std::memory_order_relaxed);
                    }
                    stream->hasStarted = false;
                    forceDecodeNow = true;
                }

                if (stream->stepOnceRequested.exchange(false, std::memory_order_acq_rel)) {
                    stream->hasStarted = false;
                    forceDecodeNow = true;
                }

                const bool isPlaying = stream->isPlaying.load(std::memory_order_relaxed);
                if (!isPlaying && !forceDecodeNow) {
                    continue;
                }

                if (!forceDecodeNow && stream->video->info.frameRate > 0.0) {
                    auto now = std::chrono::steady_clock::now();

                    if (!stream->hasStarted) {
                        stream->lastDecodeTime = now;
                        stream->hasStarted = true;
                    }

                    const float speed = std::clamp(stream->playbackSpeed.load(std::memory_order_relaxed), 0.25f, 4.0f);
                    const double elapsed = std::chrono::duration<double>(now - stream->lastDecodeTime).count();
                    const double frameDuration = (1.0 / stream->video->info.frameRate) / static_cast<double>(speed);

                    if (elapsed < frameDuration) {
                        continue;
                    }

                    if (elapsed > frameDuration * 2.0) {
                        stream->lastDecodeTime = now;
                    } else {
                        stream->lastDecodeTime += std::chrono::duration_cast<std::chrono::steady_clock::duration>(std::chrono::duration<double>(frameDuration));
                    }
                }

                bool success = false;
                const int maxAttempts = forceDecodeNow ? 16 : 1;
                for (int attempt = 0; attempt < maxAttempts; ++attempt) {
                    if (!_builder->ProcessNextPacket(*(stream->source), *(stream->video), *(stream->converter))) {
                        break;
                    }
                    success = true;
                    if (stream->video->transientGpuData && !stream->video->transientGpuData->bitstreamData.empty()) {
                        break;
                    }
                }

                if (success) {
                    const uint64_t nextFrameIdx = stream->decodedFrameIndex.fetch_add(1, std::memory_order_relaxed) + 1;
                    const auto& info = stream->video->info;
                    if (stream->video->transientGpuData && stream->video->transientGpuData->pts >= 0 && info.timeBase > 0.0) {
                        const double ptsSec = static_cast<double>(stream->video->transientGpuData->pts) * info.timeBase;
                        stream->currentTimeSeconds.store(std::max(0.0, ptsSec), std::memory_order_relaxed);
                        if (info.frameRate > 0.0) {
                            stream->decodedFrameIndex.store(static_cast<uint64_t>(std::max(0.0, ptsSec) * info.frameRate), std::memory_order_relaxed);
                        }
                    } else if (info.frameRate > 0.0) {
                        stream->currentTimeSeconds.store(static_cast<double>(nextFrameIdx) / info.frameRate, std::memory_order_relaxed);
                    }

                    if (!stream->video->transientGpuData || stream->video->transientGpuData->bitstreamData.empty()) {
                        continue;
                    }

                    stream->isUploading = true;

                    auto uploader = stream->uploader.get();
                    auto videoData = stream->video;
                    auto streamState = stream;

                    Vk::GpuUploadRequest request{
                        .uploadCallback = [uploader, videoData, streamState](VkCommandBuffer cmd, Vk::GpuUploader* gpuUploader) {
                            auto result = uploader->Upload(*(videoData->transientGpuData), cmd, gpuUploader);

                            if (result.texture != nullptr) {
                                std::lock_guard<std::mutex> imgLock(streamState->imageMutex);
                                videoData->image = result.texture;
                            }

                            std::lock_guard<std::mutex> lock(streamState->stagingMutex);
                            streamState->activeStagingBuffer = std::move(result.bitstreamBuffer);
                        },
                        .onFinished = [this, streamId, streamState]() {
                            {
                                std::lock_guard<std::mutex> lock(streamState->stagingMutex);
                                streamState->activeStagingBuffer.reset();
                            }

                            streamState->isUploading = false;

                            this->SetResourceState(streamId, ResourceState::Ready);
                            this->MarkDirty(streamId);
                        },
                        .queueType = Vk::GpuQueueType::Video
                    };

                    ServiceLocator::Get<Vk::GpuUploader>()->Submit(std::move(request));
                }
                else if (stream->isLooping.load(std::memory_order_relaxed)) {
                    stream->source->Reset();
                    stream->converter->Flush();
                    stream->currentTimeSeconds.store(0.0, std::memory_order_relaxed);
                    stream->decodedFrameIndex.store(0, std::memory_order_relaxed);
                    stream->hasStarted = false;
                }
                else {
                    stream->isPlaying.store(false, std::memory_order_relaxed);
                    stream->hasStarted = false;
                }
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    }
}