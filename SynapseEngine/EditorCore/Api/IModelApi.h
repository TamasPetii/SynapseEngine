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
#include <utility>
#include <glm/glm.hpp>
#include "IApi.h"
#include "Engine/Mesh/Data/Cpu/CpuModelData.h"

namespace Syn
{
    constexpr uint32_t INVALID_MODEL_ID = 0xFFFFFFFF;
    constexpr int32_t INVALID_NODE_INDEX = -1;

    struct ModelItemData {
        uint32_t id = INVALID_MODEL_ID;
        std::string name;
        std::string path;
        uint32_t meshCount = 0;
        uint32_t vertexCount = 0;
        uint32_t triangleCount = 0;
        uint32_t nodeCount = 0;
        uint64_t gpuMemoryBytes = 0;
    };

    struct ModelNodeTransformData {
        glm::vec3 position{ 0.0f, 0.0f, 0.0f };
        glm::vec3 rotation{ 0.0f, 0.0f, 0.0f }; // Euler angles in degrees
        glm::vec3 scale{ 1.0f, 1.0f, 1.0f };
        glm::vec3 localPivot{ 0.0f, 0.0f, 0.0f };
        glm::mat4 localMatrix{ 1.0f };
        glm::mat4 globalMatrix{ 1.0f };
        glm::mat4 pivotedGlobalMatrix{ 1.0f };
        glm::mat4 parentGlobalMatrix{ 1.0f };
    };

    class IModelApi : public IApi {
    public:
        virtual ~IModelApi() = default;

        virtual std::vector<ModelItemData> GetAllModels() const = 0;
        virtual uint64_t GetVersion() const = 0;
        virtual uint64_t GetTransformRevision() const = 0;

        virtual void SetSelected(uint32_t modelId, int32_t nodeIndex) = 0;
        virtual std::pair<uint32_t, int32_t> GetSelected() const = 0;

        virtual const CpuModelData* GetModelCpuData(uint32_t modelId) const = 0;
        virtual std::string GetNodeName(uint32_t modelId, uint32_t nodeIndex) const = 0;
        virtual uint64_t GetModelGpuMemoryBytes(uint32_t modelId) const = 0;

        // Maps a GPU G32 mesh index (0..globalMeshCount-1) to its CpuModelData::meshNodeDescriptors index.
        virtual int32_t ResolveDescriptorIndexFromGpuMesh(uint32_t modelId, uint32_t gpuMeshIndex) const = 0;

        // Node hierarchy transform inspection & live GPU editing (propagates to subtree + all model instances).
        virtual bool GetNodeTransform(uint32_t modelId, int32_t descriptorIndex, ModelNodeTransformData& outTransform) const = 0;
        virtual void SetNodeLocalTransform(uint32_t modelId, int32_t descriptorIndex,
            const glm::vec3& position, const glm::vec3& rotationDeg, const glm::vec3& scale) = 0;
        virtual void SetNodeGlobalTransform(uint32_t modelId, int32_t descriptorIndex, const glm::mat4& newGlobalMatrix) = 0;
        virtual void ResetNodeTransform(uint32_t modelId, int32_t descriptorIndex) = 0;
        virtual void ResetAllNodeTransforms(uint32_t modelId) = 0;
        virtual bool HasModifiedNodeTransforms(uint32_t modelId) const = 0;

        virtual void ApplyModelToPreviewObject(uint32_t modelId) = 0;
        virtual glm::mat4 GetPreviewEntityWorldMatrix() const = 0;
    };
}
