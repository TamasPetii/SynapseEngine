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
#include <string>
#include <vector>
#include <cstdint>
#include <glm/glm.hpp>
#include "EditorCore/Types/TextureHandle.h"

namespace Syn
{
    enum class AnimationViewMode : uint8_t {
        Grid = 0,
        List
    };

    enum class AnimationSortMode : uint8_t {
        NameAsc = 0,
        NameDesc,
        DurationDesc,
        FramesDesc,
        BonesDesc,
        MemoryDesc,
        IdAsc,
        IdDesc
    };

    struct AnimationItem {
        uint32_t id = 0xFFFFFFFF;
        std::string name;
        std::string path;
        uint32_t baseModelId = 0xFFFFFFFF;
        uint32_t frameCount = 0;
        uint32_t nodeCount = 0;
        uint32_t trackCount = 0;
        float durationInSeconds = 0.0f;
        float sampleRate = 0.0f;
        uint64_t gpuMemoryBytes = 0;

        glm::vec2 uv0{ 0.0f, 0.0f };
        glm::vec2 uv1{ 1.0f, 1.0f };
        bool hasPreview = false;
    };

    struct AnimationHierarchyNode {
        uint32_t animationId = 0xFFFFFFFF;
        int32_t descriptorIndex = -1;
        uint32_t nodeIndex = 0xFFFFFFFF;
        uint32_t trackIndex = 0xFFFFFFFF;

        std::string name;
        std::string icon;

        bool isRootAnimation = false;
        bool isAnimatedNode = false;

        uint32_t positionKeyCount = 0;
        uint32_t rotationKeyCount = 0;
        uint32_t scaleKeyCount = 0;

        int depth = 0;
        bool isExpanded = true;
        bool hasChildren = false;
    };

    struct AnimationHierarchyState {
        std::vector<AnimationItem> filteredAnimations;
        std::vector<AnimationHierarchyNode> flatNodes;
        uint32_t totalAnimations = 0;
        uint32_t totalSkeletonNodes = 0;
        uint32_t totalAnimatedBones = 0;
        uint32_t selectedFrameCount = 0;
        float selectedDurationSeconds = 0.0f;
        float selectedSampleRate = 0.0f;

        uint32_t selectedAnimationId = 0xFFFFFFFF;
        int32_t selectedDescriptorIndex = -1;

        std::string searchQuery;
        std::string nodeSearchQuery;

        AnimationViewMode viewMode = AnimationViewMode::Grid;
        AnimationSortMode sortMode = AnimationSortMode::NameAsc;
        float thumbnailSize = 96.0f;

        TextureHandle atlasHandle = InvalidTextureHandle;
    };
}
