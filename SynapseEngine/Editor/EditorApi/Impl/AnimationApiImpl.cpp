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

#include "AnimationApiImpl.h"
#include "Engine/Scene/Insiders/SceneInsider.h"
#include "Engine/Component/Core/TagComponent.h"
#include "Engine/Component/Rendering/AnimationComponent.h"
#include "Editor/EditorApi/EditorApiUtils.h"
#include "Engine/Component/Rendering/ModelComponent.h"
#include "Engine/Component/Core/TransformComponent.h"
#include "Engine/Component/Core/CameraComponent.h"
#include "Engine/Mesh/ModelManager.h"
#include "Engine/Logger/SynLog.h"

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtx/matrix_decompose.hpp>
#include <glm/gtx/quaternion.hpp>

#include <algorithm>
#include <cmath>
#include <filesystem>

namespace Syn {

    namespace {
        glm::mat4 ComposeTRS(const glm::vec3& position, const glm::vec3& rotationDeg, const glm::vec3& scale) {
            const glm::mat4 t = glm::translate(glm::mat4(1.0f), position);
            const glm::mat4 r = glm::toMat4(glm::quat(glm::radians(rotationDeg)));
            const glm::mat4 s = glm::scale(glm::mat4(1.0f), scale);
            return t * r * s;
        }

        void DecomposeTRS(const glm::mat4& matrix, glm::vec3& outPos, glm::vec3& outRotDeg, glm::vec3& outScale) {
            glm::vec3 skew{};
            glm::vec4 perspective{};
            glm::quat orientation{ 1.0f, 0.0f, 0.0f, 0.0f };
            if (glm::decompose(matrix, outScale, orientation, outPos, skew, perspective)) {
                outRotDeg = glm::degrees(glm::eulerAngles(glm::normalize(orientation)));
            } else {
                outPos = glm::vec3(matrix[3]);
                outRotDeg = glm::vec3(0.0f);
                outScale = glm::vec3(1.0f);
            }
        }

        glm::vec3 SamplePos(const BoneTrack& track, float timeTicks) {
            if (track.positions.empty()) return glm::vec3(0.0f);
            if (track.positions.size() == 1 || timeTicks <= track.positions.front().time) return track.positions.front().value;
            if (timeTicks >= track.positions.back().time) return track.positions.back().value;
            for (size_t i = 0; i + 1 < track.positions.size(); ++i) {
                if (timeTicks < track.positions[i + 1].time) {
                    const float span = track.positions[i + 1].time - track.positions[i].time;
                    const float f = (span > 1e-6f) ? ((timeTicks - track.positions[i].time) / span) : 0.0f;
                    return glm::mix(track.positions[i].value, track.positions[i + 1].value, f);
                }
            }
            return track.positions.back().value;
        }

        glm::quat SampleRot(const BoneTrack& track, float timeTicks) {
            if (track.rotations.empty()) return glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
            if (track.rotations.size() == 1 || timeTicks <= track.rotations.front().time) return track.rotations.front().value;
            if (timeTicks >= track.rotations.back().time) return track.rotations.back().value;
            for (size_t i = 0; i + 1 < track.rotations.size(); ++i) {
                if (timeTicks < track.rotations[i + 1].time) {
                    const float span = track.rotations[i + 1].time - track.rotations[i].time;
                    const float f = (span > 1e-6f) ? ((timeTicks - track.rotations[i].time) / span) : 0.0f;
                    return glm::slerp(track.rotations[i].value, track.rotations[i + 1].value, f);
                }
            }
            return track.rotations.back().value;
        }

        glm::vec3 SampleScale(const BoneTrack& track, float timeTicks) {
            if (track.scales.empty()) return glm::vec3(1.0f);
            if (track.scales.size() == 1 || timeTicks <= track.scales.front().time) return track.scales.front().value;
            if (timeTicks >= track.scales.back().time) return track.scales.back().value;
            for (size_t i = 0; i + 1 < track.scales.size(); ++i) {
                if (timeTicks < track.scales[i + 1].time) {
                    const float span = track.scales[i + 1].time - track.scales[i].time;
                    const float f = (span > 1e-6f) ? ((timeTicks - track.scales[i].time) / span) : 0.0f;
                    return glm::mix(track.scales[i].value, track.scales[i + 1].value, f);
                }
            }
            return track.scales.back().value;
        }

        int32_t FrameFromTicks(float ticks, float ticksPerSecond, float sampleRate) {
            const float safeTps = (ticksPerSecond > 1e-4f) ? ticksPerSecond : 1.0f;
            const float seconds = ticks / safeTps;
            return static_cast<int32_t>(std::lround(seconds * sampleRate));
        }

        float TicksFromFrame(int32_t frame, float ticksPerSecond, float sampleRate) {
            const float safeRate = (sampleRate > 1e-4f) ? sampleRate : 60.0f;
            const float safeTps = (ticksPerSecond > 1e-4f) ? ticksPerSecond : 1.0f;
            return (static_cast<float>(std::max(0, frame)) / safeRate) * safeTps;
        }
    }

    uint64_t AnimationApiImpl::ComputeGpuBufferBytes(const Animation& anim) {
        uint64_t total = 0;
        const auto addBuf = [&](const std::unique_ptr<Vk::Buffer>& buf) {
            if (buf) total += static_cast<uint64_t>(buf->GetSize());
        };
        const auto& hw = anim.hardwareBuffers;
        addBuf(hw.vertexSkinData);
        addBuf(hw.nodeTransforms);
        addBuf(hw.frameGlobalColliders);
        addBuf(hw.frameMeshColliders);
        addBuf(hw.frameMeshletColliders);
        return total;
    }

    float AnimationApiImpl::InferTicksPerSecond(const CpuAnimationData& cpuData) {
        const float duration = cpuData.descriptor.durationInSeconds;
        if (duration <= 1e-5f) return 1.0f;

        float maxKeyTime = 0.0f;
        for (const auto& track : cpuData.tracks) {
            if (!track.positions.empty()) maxKeyTime = std::max(maxKeyTime, track.positions.back().time);
            if (!track.rotations.empty()) maxKeyTime = std::max(maxKeyTime, track.rotations.back().time);
            if (!track.scales.empty())    maxKeyTime = std::max(maxKeyTime, track.scales.back().time);
        }

        if (maxKeyTime <= 1e-5f) return 1.0f;

        const float ratio = maxKeyTime / duration;
        // glTF animations use ticksPerSecond == 1.0 (timestamps directly in seconds)
        if (std::abs(ratio - 1.0f) < 0.15f || ratio < 1.5f) {
            return 1.0f;
        }
        // Snap common FBX/Assimp tick rates (24, 25, 30, 60, 1000, 4800) when close
        constexpr float kCommonRates[] = { 24.0f, 25.0f, 30.0f, 48.0f, 50.0f, 60.0f, 100.0f, 1000.0f, 4800.0f };
        for (float common : kCommonRates) {
            if (std::abs(ratio - common) / common < 0.08f) {
                return common;
            }
        }
        return std::max(1.0f, std::round(ratio));
    }

    void AnimationApiImpl::EnsureBaselineCaptured(uint32_t animationId, const CpuAnimationData& cpuData) {
        if (!_baselines.contains(animationId)) {
            _baselines.emplace(animationId, AnimationBaseline{ cpuData.tracks, cpuData.nodes });
        }
    }

    EntityID AnimationApiImpl::FindPreviewEntity() const {
        if (!_sceneManager) return NULL_ENTITY;
        auto scene = _sceneManager->GetActiveScene();
        if (!scene) return NULL_ENTITY;

        auto& registry = SceneInsider::GetRegistry(*scene, SceneInsider::GetKey());
        auto tagPool = registry.GetPool<TagComponent>();
        if (!tagPool) return NULL_ENTITY;

        for (EntityID entity : tagPool->GetDenseEntities()) {
            if (tagPool->Get(entity).tag == "Preview") {
                return entity;
            }
        }
        return NULL_ENTITY;
    }

    std::vector<AnimationItemData> AnimationApiImpl::GetAllAnimations() const {
        if (!_animManager) return {};

        std::vector<AnimationItemData> result;
        auto paths = _animManager->GetResourcePaths();

        for (uint32_t i = 0; i < paths.size(); ++i) {
            if (_animManager->GetEntryState(i) == ResourceState::Ready) {
                std::filesystem::path p(paths[i]);
                AnimationItemData item{};
                item.id = i;
                item.name = p.filename().string();
                item.path = paths[i];

                if (auto resource = _animManager->GetResource(i)) {
                    const auto& cpu = resource->cpuData;
                    item.baseModelId = cpu.baseModelId;
                    item.frameCount = cpu.descriptor.frameCount;
                    item.nodeCount = !cpu.nodes.empty()
                        ? static_cast<uint32_t>(cpu.nodes.size())
                        : cpu.descriptor.nodeCount;
                    item.trackCount = static_cast<uint32_t>(cpu.tracks.size());
                    item.durationInSeconds = cpu.descriptor.durationInSeconds;
                    item.sampleRate = cpu.descriptor.sampleRate;
                    item.gpuMemoryBytes = ComputeGpuBufferBytes(*resource);
                }

                result.push_back(std::move(item));
            }
        }
        return result;
    }

    uint64_t AnimationApiImpl::GetVersion() const {
        return _animManager ? _animManager->GetVersion() : 0;
    }

    uint64_t AnimationApiImpl::GetEditVersion() const {
        return _editVersion;
    }

    void AnimationApiImpl::SetSelected(uint32_t animationId) {
        if (_selectedAnimationId != animationId) {
            _selectedAnimationId = animationId;
            _selectedNodeIndex = INVALID_ANIMATION_NODE;
            _selectedKeyframe = {};
        }
    }

    uint32_t AnimationApiImpl::GetSelected() const {
        return _selectedAnimationId;
    }

    void AnimationApiImpl::SetSelectedNode(int32_t nodeIndex) {
        if (_selectedNodeIndex != nodeIndex) {
            _selectedNodeIndex = nodeIndex;
            // Clear keyframe if it belongs to a different node's track
            if (_selectedKeyframe.IsValid()) {
                const CpuAnimationData* cpu = GetAnimationCpuData(_selectedAnimationId);
                if (!cpu || nodeIndex < 0 || static_cast<size_t>(nodeIndex) >= cpu->nodes.size() ||
                    static_cast<int32_t>(cpu->nodes[nodeIndex].trackIndex) != _selectedKeyframe.trackIndex)
                {
                    _selectedKeyframe = {};
                }
            }
        }
    }

    int32_t AnimationApiImpl::GetSelectedNode() const {
        return _selectedNodeIndex;
    }

    void AnimationApiImpl::SetSelectedKeyframe(const AnimationKeyframeSelection& selection) {
        _selectedKeyframe = selection;
        if (selection.IsValid()) {
            if (const CpuAnimationData* cpu = GetAnimationCpuData(_selectedAnimationId)) {
                for (size_t i = 0; i < cpu->nodes.size(); ++i) {
                    if (static_cast<int32_t>(cpu->nodes[i].trackIndex) == selection.trackIndex) {
                        _selectedNodeIndex = static_cast<int32_t>(i);
                        break;
                    }
                }
            }
        }
    }

    AnimationKeyframeSelection AnimationApiImpl::GetSelectedKeyframe() const {
        return _selectedKeyframe;
    }

    const CpuAnimationData* AnimationApiImpl::GetAnimationCpuData(uint32_t animationId) const {
        if (!_animManager || animationId == INVALID_ANIMATION_ID) return nullptr;

        auto resource = _animManager->GetResource(animationId);
        if (resource) {
            return &resource->cpuData;
        }
        return nullptr;
    }

    float AnimationApiImpl::GetTicksPerSecond(uint32_t animationId) const {
        if (auto it = _ticksPerSecondCache.find(animationId); it != _ticksPerSecondCache.end()) {
            return it->second;
        }
        if (const CpuAnimationData* cpu = GetAnimationCpuData(animationId)) {
            const float tps = InferTicksPerSecond(*cpu);
            _ticksPerSecondCache.emplace(animationId, tps);
            return tps;
        }
        return 1.0f;
    }

    void AnimationApiImpl::ApplyAnimationToPreviewObject(uint32_t animationId) {
        if (!_sceneManager) return;
        auto scene = _sceneManager->GetActiveScene();
        if (!scene) return;

        auto& registry = SceneInsider::GetRegistry(*scene, SceneInsider::GetKey());
        auto tagPool = registry.GetPool<TagComponent>();
        if (!tagPool) return;

        uint32_t baseModelId = 0xFFFFFFFF;

        if (animationId != INVALID_ANIMATION_ID && _animManager) {
            auto animResource = _animManager->GetResource(animationId);
            if (animResource) {
                baseModelId = animResource->cpuData.baseModelId;
            }
        }

        const float targetSpeed = _isPlaying ? _playbackSpeed : 0.0f;

        for (EntityID entity : tagPool->GetDenseEntities()) {
            const auto& tag = tagPool->Get(entity);
            if (tag.tag == "Preview") {
                if (registry.HasComponent<AnimationComponent>(entity)) {
                    EditorApiUtils::ModifyComponent<AnimationComponent>(
                        _sceneManager,
                        entity,
                        [animationId, targetSpeed](auto& animatorComp, auto) {
                            animatorComp.animationIndex = animationId;
                            animatorComp.time = 0.0f;
                            animatorComp.frameIndex = 0;
                            animatorComp.speed = targetSpeed;
                        }
                    );
                }

                if (registry.HasComponent<ModelComponent>(entity)) {
                    EditorApiUtils::ModifyComponent<ModelComponent>(
                        _sceneManager,
                        entity,
                        [baseModelId](auto& modelComp, auto) {
                            modelComp.modelIndex = baseModelId;
                        }
                    );
                }
            }
        }

        if (baseModelId != 0xFFFFFFFF) {
            auto modelManager = ServiceLocator::Get<ModelManager>();
            if (modelManager) {
                auto modelRes = modelManager->GetResource(baseModelId);
                if (modelRes) {
                    float radius = modelRes->cpuData.globalCollider.radius * 1.05f;
                    float targetSize = std::min(radius, 100.0f);
                    float scaleFactor = (radius > 1e-5f) ? (targetSize / (radius * 2.0f)) : 1.0f;

                    for (EntityID entity : tagPool->GetDenseEntities()) {
                        const auto& tag = tagPool->Get(entity);

                        if (tag.tag == "Preview" && registry.HasComponent<TransformComponent>(entity)) {
                            EditorApiUtils::ModifyComponent<TransformComponent>(
                                _sceneManager,
                                entity,
                                [scaleFactor](auto& transformComp, auto) {
                                    transformComp.scale = glm::vec3(scaleFactor);
                                }
                            );
                        }

                        if (tag.tag == "Camera" && registry.HasComponent<CameraComponent>(entity)) {
                            EditorApiUtils::ModifyComponent<CameraComponent>(
                                _sceneManager,
                                entity,
                                [targetSize](auto& camComp, auto) {
                                    camComp.target = glm::vec3(0.0f);
                                    camComp.distance = targetSize * 1.25f;
                                }
                            );
                        }
                    }
                }
            }
        }

        Syn::Info("AnimationApiImpl: Applied animation {} and base model {} to preview object.", animationId, baseModelId);
    }

    AnimationPlaybackState AnimationApiImpl::GetPreviewPlaybackState() const {
        AnimationPlaybackState state{};
        state.isPlaying = _isPlaying;
        state.speed = _playbackSpeed;

        if (const CpuAnimationData* cpu = GetAnimationCpuData(_selectedAnimationId)) {
            state.duration = cpu->descriptor.durationInSeconds;
            state.sampleRate = cpu->descriptor.sampleRate;
            state.frameCount = cpu->descriptor.frameCount;
        }

        const EntityID previewEntity = FindPreviewEntity();
        if (previewEntity != NULL_ENTITY) {
            EditorApiUtils::ReadComponent<AnimationComponent>(
                _sceneManager,
                previewEntity,
                [&](const AnimationComponent& comp) {
                    state.time = comp.time;
                    state.currentFrame = comp.frameIndex;
                    state.isPlaying = (std::abs(comp.speed) > 1e-5f);
                    if (state.isPlaying) {
                        state.speed = comp.speed;
                    }
                    return 0;
                },
                0
            );
        }
        return state;
    }

    void AnimationApiImpl::SetPreviewPlaying(bool playing) {
        _isPlaying = playing;
        const EntityID previewEntity = FindPreviewEntity();
        if (previewEntity == NULL_ENTITY) return;

        const float targetSpeed = _isPlaying ? _playbackSpeed : 0.0f;
        EditorApiUtils::ModifyComponent<AnimationComponent>(
            _sceneManager,
            previewEntity,
            [targetSpeed](auto& comp, auto) {
                comp.speed = targetSpeed;
            }
        );
    }

    void AnimationApiImpl::SetPreviewSpeed(float speed) {
        _playbackSpeed = std::clamp(speed, -4.0f, 4.0f);
        if (std::abs(_playbackSpeed) < 0.05f) _playbackSpeed = 0.25f;

        if (_isPlaying) {
            const EntityID previewEntity = FindPreviewEntity();
            if (previewEntity != NULL_ENTITY) {
                const float s = _playbackSpeed;
                EditorApiUtils::ModifyComponent<AnimationComponent>(
                    _sceneManager,
                    previewEntity,
                    [s](auto& comp, auto) {
                        comp.speed = s;
                    }
                );
            }
        }
    }

    void AnimationApiImpl::SetPreviewFrame(uint32_t frame) {
        const CpuAnimationData* cpu = GetAnimationCpuData(_selectedAnimationId);
        if (!cpu || cpu->descriptor.frameCount == 0) return;

        const uint32_t maxFrame = cpu->descriptor.frameCount - 1;
        const uint32_t clampedFrame = std::min(frame, maxFrame);
        const float duration = cpu->descriptor.durationInSeconds;
        float targetTime = 0.0f;
        if (cpu->descriptor.frameCount > 1 && duration > 0.0f) {
            targetTime = (static_cast<float>(clampedFrame) / static_cast<float>(cpu->descriptor.frameCount)) * duration;
            targetTime = std::clamp(targetTime, 0.0f, std::max(0.0f, duration - 1e-4f));
        }

        const EntityID previewEntity = FindPreviewEntity();
        if (previewEntity == NULL_ENTITY) return;

        EditorApiUtils::ModifyComponent<AnimationComponent>(
            _sceneManager,
            previewEntity,
            [targetTime, clampedFrame](auto& comp, auto) {
                comp.time = targetTime;
                comp.frameIndex = clampedFrame;
            }
        );
    }

    void AnimationApiImpl::StopPreviewPlayback() {
        _isPlaying = false;
        const EntityID previewEntity = FindPreviewEntity();
        if (previewEntity == NULL_ENTITY) return;

        EditorApiUtils::ModifyComponent<AnimationComponent>(
            _sceneManager,
            previewEntity,
            [](auto& comp, auto) {
                comp.speed = 0.0f;
                comp.time = 0.0f;
                comp.frameIndex = 0;
            }
        );
    }

    bool AnimationApiImpl::GetNodeDefaultTransform(uint32_t animationId, int32_t nodeIndex, AnimationNodeTransformData& outData) const {
        const CpuAnimationData* cpu = GetAnimationCpuData(animationId);
        if (!cpu || nodeIndex < 0 || static_cast<size_t>(nodeIndex) >= cpu->nodes.size()) {
            return false;
        }
        DecomposeTRS(cpu->nodes[nodeIndex].defaultLocalTransform, outData.position, outData.rotation, outData.scale);
        return true;
    }

    void AnimationApiImpl::SetNodeDefaultTransform(uint32_t animationId, int32_t nodeIndex, const glm::vec3& position, const glm::vec3& rotationDeg, const glm::vec3& scale) {
        const CpuAnimationData* cpu = GetAnimationCpuData(animationId);
        if (!_animManager || !cpu || nodeIndex < 0 || static_cast<size_t>(nodeIndex) >= cpu->nodes.size()) {
            return;
        }

        EnsureBaselineCaptured(animationId, *cpu);
        const float tps = GetTicksPerSecond(animationId);

        std::vector<AnimationNode> updatedNodes = cpu->nodes;
        updatedNodes[nodeIndex].defaultLocalTransform = ComposeTRS(position, rotationDeg, scale);

        if (_animManager->UpdateAnimationData(animationId, cpu->tracks, updatedNodes, tps)) {
            ++_editVersion;
        }
    }

    bool AnimationApiImpl::GetKeyframeData(uint32_t animationId, const AnimationKeyframeSelection& selection, AnimationKeyframeData& outData) const {
        if (!selection.IsValid()) return false;
        const CpuAnimationData* cpu = GetAnimationCpuData(animationId);
        if (!cpu || static_cast<size_t>(selection.trackIndex) >= cpu->tracks.size()) return false;

        const BoneTrack& track = cpu->tracks[selection.trackIndex];
        const float tps = GetTicksPerSecond(animationId);
        const float sampleRate = cpu->descriptor.sampleRate > 0.0f ? cpu->descriptor.sampleRate : 60.0f;

        switch (selection.channel) {
            case AnimationChannelType::Position: {
                if (static_cast<size_t>(selection.keyIndex) >= track.positions.size()) return false;
                const auto& key = track.positions[selection.keyIndex];
                outData.timeTicks = key.time;
                outData.timeSeconds = key.time / tps;
                outData.frame = FrameFromTicks(key.time, tps, sampleRate);
                outData.value = key.value;
                outData.channelKeyCount = static_cast<uint32_t>(track.positions.size());
                return true;
            }
            case AnimationChannelType::Rotation: {
                if (static_cast<size_t>(selection.keyIndex) >= track.rotations.size()) return false;
                const auto& key = track.rotations[selection.keyIndex];
                outData.timeTicks = key.time;
                outData.timeSeconds = key.time / tps;
                outData.frame = FrameFromTicks(key.time, tps, sampleRate);
                outData.value = glm::degrees(glm::eulerAngles(glm::normalize(key.value)));
                outData.channelKeyCount = static_cast<uint32_t>(track.rotations.size());
                return true;
            }
            case AnimationChannelType::Scale: {
                if (static_cast<size_t>(selection.keyIndex) >= track.scales.size()) return false;
                const auto& key = track.scales[selection.keyIndex];
                outData.timeTicks = key.time;
                outData.timeSeconds = key.time / tps;
                outData.frame = FrameFromTicks(key.time, tps, sampleRate);
                outData.value = key.value;
                outData.channelKeyCount = static_cast<uint32_t>(track.scales.size());
                return true;
            }
            default:
                return false;
        }
    }

    int32_t AnimationApiImpl::SetKeyframeData(uint32_t animationId, const AnimationKeyframeSelection& selection, int32_t newFrame, const glm::vec3& value) {
        if (!selection.IsValid() || !_animManager) return -1;
        const CpuAnimationData* cpu = GetAnimationCpuData(animationId);
        if (!cpu || static_cast<size_t>(selection.trackIndex) >= cpu->tracks.size()) return -1;

        EnsureBaselineCaptured(animationId, *cpu);
        const float tps = GetTicksPerSecond(animationId);
        const float sampleRate = cpu->descriptor.sampleRate > 0.0f ? cpu->descriptor.sampleRate : 60.0f;
        const int32_t maxFrame = cpu->descriptor.frameCount > 0 ? static_cast<int32_t>(cpu->descriptor.frameCount - 1) : 0;
        const int32_t clampedFrame = std::clamp(newFrame, 0, maxFrame);
        const float newTicks = TicksFromFrame(clampedFrame, tps, sampleRate);

        std::vector<BoneTrack> updatedTracks = cpu->tracks;
        BoneTrack& track = updatedTracks[selection.trackIndex];
        int32_t resultingIdx = selection.keyIndex;

        auto repositionKey = [&](auto& keys, auto newKey) -> int32_t {
            if (selection.keyIndex < 0 || static_cast<size_t>(selection.keyIndex) >= keys.size()) return -1;
            keys[selection.keyIndex] = newKey;
            // Bubble left/right to keep keys sorted by time and track exact new index
            int32_t idx = selection.keyIndex;
            while (idx > 0 && keys[idx].time < keys[idx - 1].time) {
                std::swap(keys[idx], keys[idx - 1]);
                --idx;
            }
            while (idx + 1 < static_cast<int32_t>(keys.size()) && keys[idx].time > keys[idx + 1].time) {
                std::swap(keys[idx], keys[idx + 1]);
                ++idx;
            }
            return idx;
        };

        switch (selection.channel) {
            case AnimationChannelType::Position:
                resultingIdx = repositionKey(track.positions, AnimationKeyPosition{ newTicks, value });
                break;
            case AnimationChannelType::Rotation:
                resultingIdx = repositionKey(track.rotations, AnimationKeyRotation{ newTicks, glm::normalize(glm::quat(glm::radians(value))) });
                break;
            case AnimationChannelType::Scale:
                resultingIdx = repositionKey(track.scales, AnimationKeyScale{ newTicks, value });
                break;
            default:
                return -1;
        }

        if (resultingIdx < 0) return -1;

        if (_animManager->UpdateAnimationData(animationId, updatedTracks, cpu->nodes, tps)) {
            ++_editVersion;
            if (_selectedKeyframe == selection) {
                _selectedKeyframe.keyIndex = resultingIdx;
            }
        }
        return resultingIdx;
    }

    int32_t AnimationApiImpl::MoveKeyframe(uint32_t animationId, int32_t trackIndex, AnimationChannelType channel, int32_t keyIndex, int32_t newFrame) {
        AnimationKeyframeSelection sel{ trackIndex, channel, keyIndex };
        AnimationKeyframeData data{};
        if (!GetKeyframeData(animationId, sel, data)) return -1;
        return SetKeyframeData(animationId, sel, newFrame, data.value);
    }

    int32_t AnimationApiImpl::InsertKeyframeAtFrame(uint32_t animationId, int32_t trackIndex, AnimationChannelType channel, int32_t frame) {
        if (!_animManager || trackIndex < 0 || channel == AnimationChannelType::None) return -1;
        const CpuAnimationData* cpu = GetAnimationCpuData(animationId);
        if (!cpu || static_cast<size_t>(trackIndex) >= cpu->tracks.size()) return -1;

        EnsureBaselineCaptured(animationId, *cpu);
        const float tps = GetTicksPerSecond(animationId);
        const float sampleRate = cpu->descriptor.sampleRate > 0.0f ? cpu->descriptor.sampleRate : 60.0f;
        const int32_t maxFrame = cpu->descriptor.frameCount > 0 ? static_cast<int32_t>(cpu->descriptor.frameCount - 1) : 0;
        const int32_t clampedFrame = std::clamp(frame, 0, maxFrame);
        const float ticks = TicksFromFrame(clampedFrame, tps, sampleRate);

        std::vector<BoneTrack> updatedTracks = cpu->tracks;
        BoneTrack& track = updatedTracks[trackIndex];
        int32_t insertedIdx = -1;

        auto insertSorted = [&](auto& keys, auto newKey) -> int32_t {
            auto it = std::lower_bound(keys.begin(), keys.end(), ticks,
                [](const auto& k, float t) { return k.time < t; });
            if (it != keys.end() && std::abs(it->time - ticks) < 1e-4f) {
                *it = newKey;
                return static_cast<int32_t>(std::distance(keys.begin(), it));
            }
            auto pos = keys.insert(it, newKey);
            return static_cast<int32_t>(std::distance(keys.begin(), pos));
        };

        switch (channel) {
            case AnimationChannelType::Position:
                insertedIdx = insertSorted(track.positions, AnimationKeyPosition{ ticks, SamplePos(track, ticks) });
                break;
            case AnimationChannelType::Rotation:
                insertedIdx = insertSorted(track.rotations, AnimationKeyRotation{ ticks, SampleRot(track, ticks) });
                break;
            case AnimationChannelType::Scale:
                insertedIdx = insertSorted(track.scales, AnimationKeyScale{ ticks, SampleScale(track, ticks) });
                break;
            default:
                return -1;
        }

        if (insertedIdx >= 0 && _animManager->UpdateAnimationData(animationId, updatedTracks, cpu->nodes, tps)) {
            ++_editVersion;
            SetSelectedKeyframe({ trackIndex, channel, insertedIdx });
        }
        return insertedIdx;
    }

    bool AnimationApiImpl::DeleteKeyframe(uint32_t animationId, const AnimationKeyframeSelection& selection) {
        if (!selection.IsValid() || !_animManager) return false;
        const CpuAnimationData* cpu = GetAnimationCpuData(animationId);
        if (!cpu || static_cast<size_t>(selection.trackIndex) >= cpu->tracks.size()) return false;

        EnsureBaselineCaptured(animationId, *cpu);
        const float tps = GetTicksPerSecond(animationId);

        std::vector<BoneTrack> updatedTracks = cpu->tracks;
        BoneTrack& track = updatedTracks[selection.trackIndex];

        auto eraseKey = [&](auto& keys) -> bool {
            if (keys.size() <= 1 || static_cast<size_t>(selection.keyIndex) >= keys.size()) return false;
            keys.erase(keys.begin() + selection.keyIndex);
            return true;
        };

        bool deleted = false;
        switch (selection.channel) {
            case AnimationChannelType::Position: deleted = eraseKey(track.positions); break;
            case AnimationChannelType::Rotation: deleted = eraseKey(track.rotations); break;
            case AnimationChannelType::Scale:    deleted = eraseKey(track.scales);    break;
            default: break;
        }

        if (!deleted) return false;

        if (_animManager->UpdateAnimationData(animationId, updatedTracks, cpu->nodes, tps)) {
            ++_editVersion;
            if (_selectedKeyframe == selection) {
                _selectedKeyframe = {};
            }
            return true;
        }
        return false;
    }

    bool AnimationApiImpl::HasModifiedAnimation(uint32_t animationId) const {
        return _baselines.contains(animationId);
    }

    void AnimationApiImpl::ResetAnimation(uint32_t animationId) {
        auto it = _baselines.find(animationId);
        if (it == _baselines.end() || !_animManager) return;

        const float tps = GetTicksPerSecond(animationId);
        if (_animManager->UpdateAnimationData(animationId, it->second.tracks, it->second.nodes, tps)) {
            _baselines.erase(it);
            _selectedKeyframe = {};
            ++_editVersion;
        }
    }
}
