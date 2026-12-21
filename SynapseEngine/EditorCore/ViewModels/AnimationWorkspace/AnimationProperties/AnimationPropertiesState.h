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
#include <glm/glm.hpp>
#include <cstdint>
#include <string>

namespace Syn {
    struct AnimationPropertiesState {
        bool hasSelection = false;
        uint32_t selectedAnimationId = INVALID_ANIMATION_ID;
        int32_t selectedNodeIndex = INVALID_ANIMATION_NODE;
        bool hasModifiedAnimation = false;

        // Animation overview
        std::string animationName;
        std::string animationPath;
        uint32_t baseModelId = 0xFFFFFFFF;
        std::string baseModelName;
        uint32_t frameCount = 0;
        uint32_t currentFrame = 0;
        uint32_t nodeCount = 0;
        uint32_t trackCount = 0;
        float durationInSeconds = 0.0f;
        float sampleRate = 60.0f;
        float ticksPerSecond = 1.0f;
        uint64_t gpuMemoryBytes = 0;
        glm::vec3 globalAabbMin{ 0.0f };
        glm::vec3 globalAabbMax{ 0.0f };
        float globalRadius = 0.0f;

        // Selected skeleton node / bone
        bool isNodeSelected = false;
        bool isAnimatedBone = false;
        std::string nodeName;
        std::string parentNodeName;
        uint32_t trackIndex = 0xFFFFFFFF;
        uint32_t positionKeyCount = 0;
        uint32_t rotationKeyCount = 0;
        uint32_t scaleKeyCount = 0;

        // Default local transform of selected node
        glm::vec3 nodePosition{ 0.0f };
        glm::vec3 nodeRotation{ 0.0f };
        glm::vec3 nodeScale{ 1.0f };

        // Selected keyframe (from Sequencer)
        bool isKeyframeSelected = false;
        AnimationKeyframeSelection keyframeSelection{};
        std::string keyframeTrackName;
        int32_t keyframeFrame = 0;
        float keyframeTimeSeconds = 0.0f;
        uint32_t keyframeChannelCount = 0;
        glm::vec3 keyframeValue{ 0.0f };
    };
}
