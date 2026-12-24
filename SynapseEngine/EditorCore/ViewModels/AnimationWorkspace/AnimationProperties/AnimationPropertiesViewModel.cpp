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

#include "AnimationPropertiesViewModel.h"

namespace Syn {

    AnimationPropertiesViewModel::AnimationPropertiesViewModel(IAnimationApi* animationApi, IModelApi* modelApi)
        : _animationApi(animationApi), _modelApi(modelApi)
    {}

    void AnimationPropertiesViewModel::SyncWithEngine() {
        if (!_animationApi) {
            _state = {};
            return;
        }

        const uint32_t animId = _animationApi->GetSelected();
        const int32_t nodeIdx = _animationApi->GetSelectedNode();
        const AnimationKeyframeSelection keySel = _animationApi->GetSelectedKeyframe();

        if (animId == INVALID_ANIMATION_ID) {
            _state = {};
            return;
        }

        const CpuAnimationData* cpu = _animationApi->GetAnimationCpuData(animId);
        if (!cpu) {
            _state = {};
            return;
        }

        _state.hasSelection = true;
        _state.selectedAnimationId = animId;
        _state.selectedNodeIndex = nodeIdx;
        _state.hasModifiedAnimation = _animationApi->HasModifiedAnimation(animId);

        // Overview metadata
        _state.animationName = "Animation #" + std::to_string(animId);
        _state.animationPath.clear();
        _state.gpuMemoryBytes = 0;

        for (const auto& item : _animationApi->GetAllAnimations()) {
            if (item.id == animId) {
                _state.animationName = item.name;
                _state.animationPath = item.path;
                _state.gpuMemoryBytes = item.gpuMemoryBytes;
                break;
            }
        }

        _state.baseModelId = cpu->baseModelId;
        _state.baseModelName.clear();
        if (_modelApi && cpu->baseModelId != 0xFFFFFFFF) {
            for (const auto& mod : _modelApi->GetAllModels()) {
                if (mod.id == cpu->baseModelId) {
                    _state.baseModelName = mod.name;
                    break;
                }
            }
        }

        _state.frameCount = cpu->descriptor.frameCount;
        _state.nodeCount = !cpu->nodes.empty()
            ? static_cast<uint32_t>(cpu->nodes.size())
            : cpu->descriptor.nodeCount;
        _state.trackCount = static_cast<uint32_t>(cpu->tracks.size());
        _state.durationInSeconds = cpu->descriptor.durationInSeconds;
        _state.sampleRate = cpu->descriptor.sampleRate;
        _state.ticksPerSecond = _animationApi->GetTicksPerSecond(animId);
        _state.globalAabbMin = cpu->globalCollider.aabbMin;
        _state.globalAabbMax = cpu->globalCollider.aabbMax;
        _state.globalRadius = cpu->globalCollider.radius;

        const AnimationPlaybackState playback = _animationApi->GetPreviewPlaybackState();
        _state.currentFrame = playback.currentFrame;

        // Selected node / bone details
        _state.isNodeSelected = false;
        _state.isAnimatedBone = false;
        _state.nodeName.clear();
        _state.parentNodeName = "Root";
        _state.trackIndex = 0xFFFFFFFF;
        _state.positionKeyCount = 0;
        _state.rotationKeyCount = 0;
        _state.scaleKeyCount = 0;

        if (nodeIdx >= 0 && static_cast<size_t>(nodeIdx) < cpu->nodes.size()) {
            const AnimationNode& animNode = cpu->nodes[nodeIdx];
            _state.isNodeSelected = true;
            _state.nodeName = animNode.name.empty() ? ("Node_" + std::to_string(nodeIdx)) : animNode.name;
            if (animNode.parentIndex != UINT32_MAX && animNode.parentIndex < cpu->nodes.size()) {
                const auto& parentNode = cpu->nodes[animNode.parentIndex];
                _state.parentNodeName = parentNode.name.empty()
                    ? ("Node_" + std::to_string(animNode.parentIndex))
                    : parentNode.name;
            } else {
                _state.parentNodeName = "Root";
            }

            AnimationNodeTransformData nodeXf{};
            if (_animationApi->GetNodeDefaultTransform(animId, nodeIdx, nodeXf)) {
                _state.nodePosition = nodeXf.position;
                _state.nodeRotation = nodeXf.rotation;
                _state.nodeScale = nodeXf.scale;
            }

            if (animNode.trackIndex != UINT32_MAX && animNode.trackIndex < cpu->tracks.size()) {
                const BoneTrack& track = cpu->tracks[animNode.trackIndex];
                _state.isAnimatedBone = true;
                _state.trackIndex = animNode.trackIndex;
                _state.positionKeyCount = static_cast<uint32_t>(track.positions.size());
                _state.rotationKeyCount = static_cast<uint32_t>(track.rotations.size());
                _state.scaleKeyCount = static_cast<uint32_t>(track.scales.size());
            }
        }

        // Selected keyframe details
        _state.isKeyframeSelected = false;
        _state.keyframeSelection = keySel;
        _state.keyframeTrackName.clear();

        if (keySel.IsValid()) {
            AnimationKeyframeData kfData{};
            if (_animationApi->GetKeyframeData(animId, keySel, kfData)) {
                _state.isKeyframeSelected = true;
                _state.keyframeFrame = kfData.frame;
                _state.keyframeTimeSeconds = kfData.timeSeconds;
                _state.keyframeChannelCount = kfData.channelKeyCount;
                _state.keyframeValue = kfData.value;
                if (static_cast<size_t>(keySel.trackIndex) < cpu->tracks.size()) {
                    _state.keyframeTrackName = cpu->tracks[keySel.trackIndex].nodeName;
                }
            }
        }
    }

    void AnimationPropertiesViewModel::Dispatch(const AnimationPropertiesIntent& intent) {
        if (!_animationApi || !_state.hasSelection) return;

        std::visit([this](auto&& arg) {
            using T = std::decay_t<decltype(arg)>;

            if constexpr (std::is_same_v<T, AnimPropsSetNodeTransformIntent>) {
                if (_state.isNodeSelected) {
                    _animationApi->SetNodeDefaultTransform(
                        _state.selectedAnimationId,
                        _state.selectedNodeIndex,
                        arg.position,
                        arg.rotation,
                        arg.scale
                    );
                }
            }
            else if constexpr (std::is_same_v<T, AnimPropsSetKeyframeDataIntent>) {
                if (_state.isKeyframeSelected) {
                    _animationApi->SetKeyframeData(
                        _state.selectedAnimationId,
                        _state.keyframeSelection,
                        arg.frame,
                        arg.value
                    );
                }
            }
            else if constexpr (std::is_same_v<T, AnimPropsInsertKeyAtPlayheadIntent>) {
                if (_state.isAnimatedBone && _state.trackIndex != 0xFFFFFFFF) {
                    _animationApi->InsertKeyframeAtFrame(
                        _state.selectedAnimationId,
                        static_cast<int32_t>(_state.trackIndex),
                        arg.channel,
                        static_cast<int32_t>(_state.currentFrame)
                    );
                }
            }
            else if constexpr (std::is_same_v<T, AnimPropsDeleteSelectedKeyIntent>) {
                if (_state.isKeyframeSelected) {
                    _animationApi->DeleteKeyframe(_state.selectedAnimationId, _state.keyframeSelection);
                }
            }
            else if constexpr (std::is_same_v<T, AnimPropsJumpToSelectedKeyIntent>) {
                if (_state.isKeyframeSelected) {
                    _animationApi->SetPreviewPlaying(false);
                    _animationApi->SetPreviewFrame(static_cast<uint32_t>(std::max(0, _state.keyframeFrame)));
                }
            }
            else if constexpr (std::is_same_v<T, AnimPropsResetAnimationIntent>) {
                _animationApi->ResetAnimation(_state.selectedAnimationId);
            }
        }, intent);
    }
}
