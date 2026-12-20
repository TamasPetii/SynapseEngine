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
#include <array>
#include <cstdint>
#include <string>
#include <glm/glm.hpp>

namespace Syn {
    struct ModelMeshLodStats {
        uint32_t triangleCount = 0;
        uint32_t meshletCount = 0;
    };

    struct ModelPropertiesState {
        bool hasSelection = false;
        uint32_t selectedModelId = 0xFFFFFFFF;
        int32_t selectedDescriptorIndex = -1;
        std::string modelName;
        std::string modelPath;

        uint32_t globalVertexCount = 0;
        uint32_t globalIndexCount = 0;
        uint32_t globalLod0IndexCount = 0;
        uint32_t globalMeshCount = 0;
        uint32_t totalNodeCount = 0;
        uint64_t gpuMemoryBytes = 0;
        glm::vec3 globalAabbMin{ 0.0f };
        glm::vec3 globalAabbMax{ 0.0f };
        glm::vec3 globalCenter{ 0.0f };
        float globalRadius = 0.0f;
        bool hasModifiedTransforms = false;

        bool isNodeSelected = false;
        bool isMeshNode = false;
        std::string nodeName;
        std::string parentNodeName;
        uint32_t nodeIndex = 0xFFFFFFFF;
        uint32_t parentNodeIndex = 0xFFFFFFFF;
        uint32_t meshIndex = 0xFFFFFFFF;
        uint32_t gpuMeshIndex = 0xFFFFFFFF;

        // Editable local node transform (propagates live to GPU + all model instances)
        glm::vec3 localPosition{ 0.0f, 0.0f, 0.0f };
        glm::vec3 localRotation{ 0.0f, 0.0f, 0.0f };
        glm::vec3 localScale{ 1.0f, 1.0f, 1.0f };

        uint32_t nodeVertexCount = 0;
        uint32_t nodeIndexCount = 0;
        uint32_t nodeMeshletCount = 0;
        uint32_t nodeMaterialId = 0xFFFFFFFF;
        std::string nodeMaterialName;
        std::array<ModelMeshLodStats, 4> lodStats{};

        glm::vec3 nodeAabbMin{ 0.0f };
        glm::vec3 nodeAabbMax{ 0.0f };
        float nodeRadius = 0.0f;
    };
}
