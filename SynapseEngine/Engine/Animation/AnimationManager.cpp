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

#include "AnimationManager.h"
#include "Engine/ServiceLocator.h"
#include "Engine/Vk/Context.h"
#include "Engine/Vk/Core/Device.h"
#include "Engine/Vk/Rendering/GpuUploader.h"
#include "Engine/Vk/Buffer/BufferFactory.h"
#include "Engine/Vk/Buffer/BufferUtils.h"
#include "Engine/Mesh/ModelManager.h"
#include "Engine/Logger/SynLog.h"

#include <taskflow/taskflow.hpp>
#include <taskflow/algorithm/for_each.hpp>

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/transform.hpp>
#include <glm/gtx/quaternion.hpp>
#include <algorithm>

namespace Syn {
    AnimationManager::AnimationManager(
        uint32_t framesInFlight,
        std::shared_ptr<AnimationBuilder> builder,
        std::unique_ptr<IGpuAnimationUploader> uploader,
        std::unique_ptr<ICpuAnimationExtractor> cpuExtractor,
        AnimationManagerCallbacks callbacks)
        : AddressResourceManager<Animation, GpuAnimationAddresses>(framesInFlight, 1024, 256, 512),
        _builder(builder),
        _uploader(std::move(uploader)),
        _cpuExtractor(std::move(cpuExtractor)),
        _callbacks(std::move(callbacks))
    {}

    uint32_t AnimationManager::LoadAnimationAsync(const std::string& filePath, uint32_t baseModelId) {
        std::string uniqueName = filePath + "_" + std::to_string(baseModelId);

        return InternalLoadAsync(uniqueName, [this, filePath, baseModelId]() {
            auto modelManager = ServiceLocator::Get<ModelManager>();

            modelManager->WaitForResource(baseModelId);

            if (modelManager->GetEntryState(baseModelId) == ResourceState::Failed) {
                Error("Animation cannot be created: Base model failed to load.");
                return std::shared_ptr<Animation>(nullptr);
            }

            auto baseModel = modelManager->GetResource(baseModelId);

            if (!baseModel)
                return std::shared_ptr<Animation>(nullptr);

            auto anim = _builder->BuildFromFile(filePath, baseModel->cpuData);

            if (anim) {
                anim->cpuData.baseModelId = baseModelId;
            }

            return anim;
            });
    }

    uint32_t AnimationManager::LoadAnimationSync(const std::string& filePath, uint32_t baseModelId) {
        std::string uniqueName = filePath + "_" + std::to_string(baseModelId);

        return InternalLoadSync(uniqueName, [this, filePath, baseModelId]() {
            auto modelManager = ServiceLocator::Get<ModelManager>();
            auto baseModel = modelManager->GetResource(baseModelId);

            if (!baseModel)
                return std::shared_ptr<Animation>(nullptr);

            auto anim = _builder->BuildFromFile(filePath, baseModel->cpuData);

            if (anim) {
                anim->cpuData.baseModelId = baseModelId;
            }

            return anim;
            });
    }

    void AnimationManager::StartGpuUpload(EntryType& entry)
    {
        uint32_t entryId = _pathToId.at(entry.path);
        std::shared_ptr<Animation> res = entry.resource;

        Vk::GpuUploadRequest request{
            .uploadCallback = [this, entryId, res](VkCommandBuffer cmd, Vk::GpuUploader* gpuUploader) {
                auto uploadResult = _uploader->Upload(*(res->transientGpuData), cmd, gpuUploader);

                std::lock_guard lock(_mutex);
                auto& safeEntry = _entries[entryId];
                safeEntry.resource->hardwareBuffers = std::move(uploadResult.hardwareBuffers);
                safeEntry.stagingBuffer = std::move(uploadResult.stagingBuffer);
            },
            .onFinished = [this, entryId]() {
                std::lock_guard lock(_mutex);
                auto& safeEntry = _entries[entryId];

                FinalizeResource(safeEntry);
                safeEntry.stagingBuffer.reset();

                SetResourceState(entryId, ResourceState::Ready);
                MarkDirty(entryId);

                Info("Animation loaded, extracted, and RAM freed: {}", safeEntry.path);
            },
            .queueType = Vk::GpuQueueType::Transfer
        };

        SubmitGpuRequest(entry, std::move(request));
    }

    void AnimationManager::FinalizeResource(EntryType& entry)
    {
        auto& gpuData = *(entry.resource->transientGpuData);
        auto& cpuData = entry.resource->cpuData;

        _cpuExtractor->Extract(gpuData, cpuData);

        uint32_t index = _pathToId.at(entry.path);
        if (_callbacks.previewAllocate) _callbacks.previewAllocate(index);

        entry.resource->transientGpuData.reset();
        entry.resource->transientCpuData.reset();
    }

    void AnimationManager::FlushDirtyResources()
    {
        ProcessDirtyReadyEntries([this](uint32_t index, const EntryType& entry) {
            GpuAnimationAddresses addresses{};
            const auto& hw = entry.resource->hardwareBuffers;

            addresses.vertexSkinData = hw.vertexSkinData->GetDeviceAddress();
            addresses.nodeTransforms = hw.nodeTransforms->GetDeviceAddress();
            addresses.frameGlobalColliders = hw.frameGlobalColliders->GetDeviceAddress();
            addresses.frameMeshColliders = hw.frameMeshColliders->GetDeviceAddress();
            addresses.frameMeshletColliders = hw.frameMeshletColliders->GetDeviceAddress();

            addresses.descriptor = entry.resource->cpuData.descriptor;
            addresses.globalCollider = entry.resource->cpuData.globalCollider;
            addresses.isReady = 1;

            WriteAddress(index, addresses);

            if (_callbacks.previewMarkDirty) _callbacks.previewMarkDirty(index);
            });
    }

    namespace {
        glm::vec3 SampleTrackPosition(const BoneTrack& track, float timeTicks) {
            if (track.positions.empty()) return glm::vec3(0.0f);
            if (track.positions.size() == 1 || timeTicks <= track.positions.front().time) return track.positions.front().value;
            if (timeTicks >= track.positions.back().time) return track.positions.back().value;
            for (size_t i = 0; i + 1 < track.positions.size(); ++i) {
                if (timeTicks < track.positions[i + 1].time) {
                    const float t1 = track.positions[i].time;
                    const float t2 = track.positions[i + 1].time;
                    const float span = t2 - t1;
                    const float factor = (span > 1e-6f) ? ((timeTicks - t1) / span) : 0.0f;
                    return glm::mix(track.positions[i].value, track.positions[i + 1].value, factor);
                }
            }
            return track.positions.back().value;
        }

        glm::quat SampleTrackRotation(const BoneTrack& track, float timeTicks) {
            if (track.rotations.empty()) return glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
            if (track.rotations.size() == 1 || timeTicks <= track.rotations.front().time) return track.rotations.front().value;
            if (timeTicks >= track.rotations.back().time) return track.rotations.back().value;
            for (size_t i = 0; i + 1 < track.rotations.size(); ++i) {
                if (timeTicks < track.rotations[i + 1].time) {
                    const float t1 = track.rotations[i].time;
                    const float t2 = track.rotations[i + 1].time;
                    const float span = t2 - t1;
                    const float factor = (span > 1e-6f) ? ((timeTicks - t1) / span) : 0.0f;
                    return glm::slerp(track.rotations[i].value, track.rotations[i + 1].value, factor);
                }
            }
            return track.rotations.back().value;
        }

        glm::vec3 SampleTrackScale(const BoneTrack& track, float timeTicks) {
            if (track.scales.empty()) return glm::vec3(1.0f);
            if (track.scales.size() == 1 || timeTicks <= track.scales.front().time) return track.scales.front().value;
            if (timeTicks >= track.scales.back().time) return track.scales.back().value;
            for (size_t i = 0; i + 1 < track.scales.size(); ++i) {
                if (timeTicks < track.scales[i + 1].time) {
                    const float t1 = track.scales[i].time;
                    const float t2 = track.scales[i + 1].time;
                    const float span = t2 - t1;
                    const float factor = (span > 1e-6f) ? ((timeTicks - t1) / span) : 0.0f;
                    return glm::mix(track.scales[i].value, track.scales[i + 1].value, factor);
                }
            }
            return track.scales.back().value;
        }
    }

    bool AnimationManager::UpdateAnimationData(
        uint32_t animationId,
        const std::vector<BoneTrack>& tracks,
        const std::vector<AnimationNode>& nodes,
        float ticksPerSecond)
    {
        std::shared_ptr<Animation> resource;
        VkBuffer dstHandle = VK_NULL_HANDLE;
        uint32_t frameCount = 0;
        uint32_t nodeCount = 0;
        float sampleRate = 60.0f;
        float durationInSeconds = 0.0f;
        VkDeviceSize existingBufferSize = 0;

        {
            std::lock_guard lock(_mutex);
            if (animationId >= _entries.size()) return false;
            auto& entry = _entries[animationId];
            if (entry.state != ResourceState::Ready || !entry.resource) return false;
            if (!entry.resource->hardwareBuffers.nodeTransforms) return false;

            resource = entry.resource;
            frameCount = resource->cpuData.descriptor.frameCount;
            nodeCount = resource->cpuData.descriptor.nodeCount;
            sampleRate = resource->cpuData.descriptor.sampleRate;
            durationInSeconds = resource->cpuData.descriptor.durationInSeconds;

            if (frameCount == 0 || nodeCount == 0 || nodes.size() != nodeCount || sampleRate <= 0.0f) {
                return false;
            }

            resource->cpuData.tracks = tracks;
            resource->cpuData.nodes = nodes;

            dstHandle = resource->hardwareBuffers.nodeTransforms->Handle();
            existingBufferSize = resource->hardwareBuffers.nodeTransforms->GetSize();
        }

        const size_t totalTransforms = static_cast<size_t>(frameCount) * static_cast<size_t>(nodeCount);
        const VkDeviceSize byteSize = static_cast<VkDeviceSize>(totalTransforms * sizeof(GpuNodeTransform));
        if (dstHandle == VK_NULL_HANDLE || byteSize == 0 || byteSize > existingBufferSize) {
            return false;
        }

        std::vector<GpuNodeTransform> bakedTransforms(totalTransforms);
        const float safeTps = (ticksPerSecond > 1e-4f) ? ticksPerSecond : 1.0f;
        const float maxTicks = durationInSeconds * safeTps;

        auto bakeFrame = [&](uint32_t f) {
            float timeInTicks = (static_cast<float>(f) / sampleRate) * safeTps;
            if (maxTicks > 0.0f && timeInTicks > maxTicks) {
                timeInTicks = maxTicks;
            }

            std::vector<glm::mat4> globalMats(nodeCount, glm::mat4(1.0f));
            const size_t frameBase = static_cast<size_t>(f) * nodeCount;

            for (uint32_t i = 0; i < nodeCount; ++i) {
                const AnimationNode& node = nodes[i];
                glm::mat4 localMat = node.defaultLocalTransform;

                if (node.trackIndex != UINT32_MAX && node.trackIndex < tracks.size()) {
                    const BoneTrack& track = tracks[node.trackIndex];
                    const glm::vec3 pos = SampleTrackPosition(track, timeInTicks);
                    const glm::quat rot = SampleTrackRotation(track, timeInTicks);
                    const glm::vec3 scl = SampleTrackScale(track, timeInTicks);

                    localMat = glm::translate(glm::mat4(1.0f), pos);
                    localMat *= glm::toMat4(glm::normalize(rot));
                    localMat = glm::scale(localMat, scl);
                }

                if (node.parentIndex == UINT32_MAX || node.parentIndex >= nodeCount) {
                    globalMats[i] = localMat;
                } else {
                    globalMats[i] = globalMats[node.parentIndex] * localMat;
                }

                const glm::mat4 boneMat = globalMats[i] * node.offsetMatrix;
                GpuNodeTransform gpuNode{};
                gpuNode.transform = boneMat;
                gpuNode.transformIT = glm::transpose(glm::inverse(boneMat));
                bakedTransforms[frameBase + i] = gpuNode;
            }
        };

        if (auto* executor = ServiceLocator::Get<tf::Executor>()) {
            tf::Taskflow tfFlow;
            tfFlow.for_each_index(0u, frameCount, 1u, bakeFrame);
            executor->run(tfFlow).wait();
        } else {
            for (uint32_t f = 0; f < frameCount; ++f) {
                bakeFrame(f);
            }
        }

        auto* gpuUploader = ServiceLocator::Get<Vk::GpuUploader>();
        if (!gpuUploader) return false;

        std::shared_ptr<Vk::Buffer> staging = Vk::BufferFactory::CreateStaging(byteSize);
        staging->Write(bakedTransforms.data(), byteSize, 0);

        Vk::GpuUploadRequest request{
            .uploadCallback = [staging, dstHandle, byteSize](VkCommandBuffer cmd, Vk::GpuUploader*) {
                Vk::BufferBarrierInfo preBarrier{};
                preBarrier.buffer = dstHandle;
                preBarrier.size = byteSize;
                preBarrier.srcStage = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
                preBarrier.srcAccess = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT;
                preBarrier.dstStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
                preBarrier.dstAccess = VK_ACCESS_2_TRANSFER_WRITE_BIT;
                Vk::BufferUtils::InsertBarrier(cmd, preBarrier);

                Vk::BufferCopyInfo copyInfo{};
                copyInfo.srcBuffer = staging->Handle();
                copyInfo.dstBuffer = dstHandle;
                copyInfo.size = byteSize;
                copyInfo.srcOffset = 0;
                copyInfo.dstOffset = 0;
                Vk::BufferUtils::CopyBuffer(cmd, copyInfo);

                Vk::BufferBarrierInfo postBarrier{};
                postBarrier.buffer = dstHandle;
                postBarrier.size = byteSize;
                postBarrier.srcStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
                postBarrier.srcAccess = VK_ACCESS_2_TRANSFER_WRITE_BIT;
                postBarrier.dstStage = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
                postBarrier.dstAccess = VK_ACCESS_2_SHADER_READ_BIT | VK_ACCESS_2_MEMORY_READ_BIT;
                Vk::BufferUtils::InsertBarrier(cmd, postBarrier);
            },
            .onFinished = [this, animationId, staging, resource]() mutable {
                staging.reset();
                MarkDirty(animationId);
            },
            .queueType = Vk::GpuQueueType::Graphics
        };

        gpuUploader->Enqueue(std::move(request));
        return true;
    }
}