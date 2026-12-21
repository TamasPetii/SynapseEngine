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
#include "EditorCore/Api/IAnimationApi.h"
#include "Engine/Animation/AnimationManager.h"
#include "Engine/Scene/SceneManager.h"
#include <unordered_map>

namespace Syn {
    class AnimationApiImpl : public IAnimationApi {
    public:
        AnimationApiImpl(AnimationManager* animManager, SceneManager* sceneManager)
            : _animManager(animManager), _sceneManager(sceneManager) {}

        std::vector<AnimationItemData> GetAllAnimations() const override;
        uint64_t GetVersion() const override;
        uint64_t GetEditVersion() const override;

        void SetSelected(uint32_t animationId) override;
        uint32_t GetSelected() const override;

        void SetSelectedNode(int32_t nodeIndex) override;
        int32_t GetSelectedNode() const override;

        void SetSelectedKeyframe(const AnimationKeyframeSelection& selection) override;
        AnimationKeyframeSelection GetSelectedKeyframe() const override;

        const CpuAnimationData* GetAnimationCpuData(uint32_t animationId) const override;
        float GetTicksPerSecond(uint32_t animationId) const override;

        void ApplyAnimationToPreviewObject(uint32_t animationId) override;

        AnimationPlaybackState GetPreviewPlaybackState() const override;
        void SetPreviewPlaying(bool playing) override;
        void SetPreviewSpeed(float speed) override;
        void SetPreviewFrame(uint32_t frame) override;
        void StopPreviewPlayback() override;

        bool GetNodeDefaultTransform(uint32_t animationId, int32_t nodeIndex, AnimationNodeTransformData& outData) const override;
        void SetNodeDefaultTransform(uint32_t animationId, int32_t nodeIndex, const glm::vec3& position, const glm::vec3& rotationDeg, const glm::vec3& scale) override;

        bool GetKeyframeData(uint32_t animationId, const AnimationKeyframeSelection& selection, AnimationKeyframeData& outData) const override;
        int32_t SetKeyframeData(uint32_t animationId, const AnimationKeyframeSelection& selection, int32_t newFrame, const glm::vec3& value) override;
        int32_t MoveKeyframe(uint32_t animationId, int32_t trackIndex, AnimationChannelType channel, int32_t keyIndex, int32_t newFrame) override;
        int32_t InsertKeyframeAtFrame(uint32_t animationId, int32_t trackIndex, AnimationChannelType channel, int32_t frame) override;
        bool DeleteKeyframe(uint32_t animationId, const AnimationKeyframeSelection& selection) override;

        bool HasModifiedAnimation(uint32_t animationId) const override;
        void ResetAnimation(uint32_t animationId) override;

    private:
        struct AnimationBaseline {
            std::vector<BoneTrack> tracks;
            std::vector<AnimationNode> nodes;
        };

        static uint64_t ComputeGpuBufferBytes(const Animation& anim);
        static float InferTicksPerSecond(const CpuAnimationData& cpuData);
        void EnsureBaselineCaptured(uint32_t animationId, const CpuAnimationData& cpuData);
        EntityID FindPreviewEntity() const;

    private:
        AnimationManager* _animManager = nullptr;
        SceneManager* _sceneManager = nullptr;
        uint32_t _selectedAnimationId = INVALID_ANIMATION_ID;
        int32_t _selectedNodeIndex = INVALID_ANIMATION_NODE;
        AnimationKeyframeSelection _selectedKeyframe{};
        uint64_t _editVersion = 0;

        bool _isPlaying = true;
        float _playbackSpeed = 1.0f;

        mutable std::unordered_map<uint32_t, float> _ticksPerSecondCache;
        std::unordered_map<uint32_t, AnimationBaseline> _baselines;
    };
}
