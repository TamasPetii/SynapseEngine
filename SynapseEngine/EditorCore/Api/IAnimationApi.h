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
#include <glm/glm.hpp>
#include "IApi.h"
#include "Engine/Animation/Data/Cpu/CpuAnimationData.h"

namespace Syn
{
    constexpr uint32_t INVALID_ANIMATION_ID = 0xFFFFFFFF;
    constexpr int32_t INVALID_ANIMATION_NODE = -1;

    enum class AnimationChannelType : uint8_t {
        None = 0,
        Position,
        Rotation,
        Scale
    };

    struct AnimationKeyframeSelection {
        int32_t trackIndex = -1;
        AnimationChannelType channel = AnimationChannelType::None;
        int32_t keyIndex = -1;

        bool IsValid() const {
            return trackIndex >= 0 && channel != AnimationChannelType::None && keyIndex >= 0;
        }

        bool operator==(const AnimationKeyframeSelection& other) const = default;
    };

    struct AnimationPlaybackState {
        bool isPlaying = true;
        float time = 0.0f;
        float duration = 0.0f;
        float sampleRate = 60.0f;
        float speed = 1.0f;
        uint32_t currentFrame = 0;
        uint32_t frameCount = 0;
    };

    struct AnimationNodeTransformData {
        glm::vec3 position{ 0.0f };
        glm::vec3 rotation{ 0.0f };
        glm::vec3 scale{ 1.0f };
    };

    struct AnimationKeyframeData {
        int32_t frame = 0;
        float timeSeconds = 0.0f;
        float timeTicks = 0.0f;
        glm::vec3 value{ 0.0f }; // Position XYZ, Rotation Euler XYZ (deg), or Scale XYZ
        uint32_t channelKeyCount = 0;
    };

    struct AnimationItemData {
        uint32_t id = INVALID_ANIMATION_ID;
        std::string name;
        std::string path;
        uint32_t baseModelId = 0xFFFFFFFF;
        uint32_t frameCount = 0;
        uint32_t nodeCount = 0;
        uint32_t trackCount = 0;
        float durationInSeconds = 0.0f;
        float sampleRate = 0.0f;
        uint64_t gpuMemoryBytes = 0;
    };

    class IAnimationApi : public IApi {
    public:
        virtual ~IAnimationApi() = default;

        virtual std::vector<AnimationItemData> GetAllAnimations() const = 0;
        virtual uint64_t GetVersion() const = 0;
        virtual uint64_t GetEditVersion() const = 0;

        virtual void SetSelected(uint32_t animationId) = 0;
        virtual uint32_t GetSelected() const = 0;

        virtual void SetSelectedNode(int32_t nodeIndex) = 0;
        virtual int32_t GetSelectedNode() const = 0;

        virtual void SetSelectedKeyframe(const AnimationKeyframeSelection& selection) = 0;
        virtual AnimationKeyframeSelection GetSelectedKeyframe() const = 0;

        virtual const CpuAnimationData* GetAnimationCpuData(uint32_t animationId) const = 0;
        virtual float GetTicksPerSecond(uint32_t animationId) const = 0;

        virtual void ApplyAnimationToPreviewObject(uint32_t animationId) = 0;

        // Preview playback control
        virtual AnimationPlaybackState GetPreviewPlaybackState() const = 0;
        virtual void SetPreviewPlaying(bool playing) = 0;
        virtual void SetPreviewSpeed(float speed) = 0;
        virtual void SetPreviewFrame(uint32_t frame) = 0;
        virtual void StopPreviewPlayback() = 0;

        // Live bone default transform & keyframe editing
        virtual bool GetNodeDefaultTransform(uint32_t animationId, int32_t nodeIndex, AnimationNodeTransformData& outData) const = 0;
        virtual void SetNodeDefaultTransform(uint32_t animationId, int32_t nodeIndex, const glm::vec3& position, const glm::vec3& rotationDeg, const glm::vec3& scale) = 0;

        virtual bool GetKeyframeData(uint32_t animationId, const AnimationKeyframeSelection& selection, AnimationKeyframeData& outData) const = 0;
        virtual int32_t SetKeyframeData(uint32_t animationId, const AnimationKeyframeSelection& selection, int32_t newFrame, const glm::vec3& value) = 0;
        virtual int32_t MoveKeyframe(uint32_t animationId, int32_t trackIndex, AnimationChannelType channel, int32_t keyIndex, int32_t newFrame) = 0;
        virtual int32_t InsertKeyframeAtFrame(uint32_t animationId, int32_t trackIndex, AnimationChannelType channel, int32_t frame) = 0;
        virtual bool DeleteKeyframe(uint32_t animationId, const AnimationKeyframeSelection& selection) = 0;

        virtual bool HasModifiedAnimation(uint32_t animationId) const = 0;
        virtual void ResetAnimation(uint32_t animationId) = 0;
    };
}
