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
    enum class ModelViewMode : uint8_t {
        Grid = 0,
        List
    };

    enum class ModelSortMode : uint8_t {
        NameAsc = 0,
        NameDesc,
        TrianglesDesc,
        MeshesDesc,
        MemoryDesc,
        IdAsc,
        IdDesc
    };

    struct ModelNode {
        uint32_t id = 0xFFFFFFFF;
        std::string name;
        std::string path;
        uint32_t meshCount = 0;
        uint32_t vertexCount = 0;
        uint32_t triangleCount = 0;
        uint32_t nodeCount = 0;
        uint64_t gpuMemoryBytes = 0;
        glm::vec2 uv0{ 0.0f, 0.0f };
        glm::vec2 uv1{ 1.0f, 1.0f };
        bool hasPreview = false;
    };

    struct ModelHierarchyNode {
        uint32_t modelId = 0xFFFFFFFF;
        int32_t descriptorIndex = -1;
        uint32_t nodeIndex = 0xFFFFFFFF;
        uint32_t meshIndex = 0xFFFFFFFF;

        std::string name;
        std::string icon;

        uint32_t vertexCount = 0;
        uint32_t triangleCount = 0;
        bool isMeshNode = false;
        bool isRootModel = false;

        int depth = 0;
        bool isExpanded = true;
        bool hasChildren = false;
    };

    struct ModelHierarchyState {
        std::vector<ModelNode> filteredModels;
        std::vector<ModelHierarchyNode> flatNodes;
        uint32_t totalModels = 0;
        uint32_t totalModelNodes = 0;
        uint32_t totalMeshNodes = 0;

        uint32_t selectedModelId = 0xFFFFFFFF;
        int32_t selectedDescriptorIndex = -1;
        bool hasModifiedTransforms = false;

        std::string searchQuery;
        std::string nodeSearchQuery;

        ModelViewMode viewMode = ModelViewMode::Grid;
        ModelSortMode sortMode = ModelSortMode::NameAsc;
        float thumbnailSize = 96.0f;

        TextureHandle atlasHandle = InvalidTextureHandle;
    };
}
