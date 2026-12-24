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
#include "Engine/Animation/Data/Cpu/CpuAnimationData.h"
#include <cstdint>
#include <string>
#include <vector>

namespace Syn {
    struct SequencerTrackEntry {
        uint32_t trackIndex = 0;
        int32_t nodeIndex = INVALID_ANIMATION_NODE;
        std::string name;
        bool isExpanded = false;

        std::vector<int32_t> positionFrames;
        std::vector<int32_t> rotationFrames;
        std::vector<int32_t> scaleFrames;
        std::vector<int32_t> mergedFrames; // Sorted unique union for group summary row
    };

    struct AnimationSequencerState {
        uint32_t activeAnimationId = INVALID_ANIMATION_ID;
        bool hasAnimation = false;

        int32_t currentFrame = 0;
        int32_t startFrame = 0;
        int32_t endFrame = 0;
        float currentTime = 0.0f;
        float duration = 0.0f;
        float sampleRate = 60.0f;
        float ticksPerSecond = 1.0f;

        bool isPlaying = true;
        float playbackSpeed = 1.0f;

        int32_t selectedTrackIndex = -1;
        AnimationChannelType selectedChannel = AnimationChannelType::None;
        AnimationKeyframeSelection selectedKeyframe{};

        std::string searchQuery;

        std::vector<SequencerTrackEntry> tracks;
        std::vector<uint32_t> visibleTrackIndices;
    };
}
