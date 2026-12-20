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
#include "EditorCore/Api/IModelApi.h"
#include "Engine/Mesh/ModelManager.h"
#include "Engine/Scene/SceneManager.h"
#include <unordered_map>

namespace Syn {
    class ModelApiImpl : public IModelApi {
    public:
        ModelApiImpl(ModelManager* modelManager, SceneManager* sceneManager)
            : _modelManager(modelManager), _sceneManager(sceneManager) {}

        std::vector<ModelItemData> GetAllModels() const override;
        uint64_t GetVersion() const override;
        uint64_t GetTransformRevision() const override;

        void SetSelected(uint32_t modelId, int32_t nodeIndex) override;
        std::pair<uint32_t, int32_t> GetSelected() const override;

        const CpuModelData* GetModelCpuData(uint32_t modelId) const override;
        std::string GetNodeName(uint32_t modelId, uint32_t nodeIndex) const override;
        uint64_t GetModelGpuMemoryBytes(uint32_t modelId) const override;

        int32_t ResolveDescriptorIndexFromGpuMesh(uint32_t modelId, uint32_t gpuMeshIndex) const override;

        bool GetNodeTransform(uint32_t modelId, int32_t descriptorIndex, ModelNodeTransformData& outTransform) const override;
        void SetNodeLocalTransform(uint32_t modelId, int32_t descriptorIndex,
            const glm::vec3& position, const glm::vec3& rotationDeg, const glm::vec3& scale) override;
        void SetNodeGlobalTransform(uint32_t modelId, int32_t descriptorIndex, const glm::mat4& newGlobalMatrix) override;
        void ResetNodeTransform(uint32_t modelId, int32_t descriptorIndex) override;
        void ResetAllNodeTransforms(uint32_t modelId) override;
        bool HasModifiedNodeTransforms(uint32_t modelId) const override;

        void ApplyModelToPreviewObject(uint32_t modelId) override;
        glm::mat4 GetPreviewEntityWorldMatrix() const override;

    private:
        struct CachedEulerTRS {
            glm::vec3 position{ 0.0f };
            glm::vec3 rotation{ 0.0f };
            glm::vec3 scale{ 1.0f };
        };

        static uint64_t MakeNodeKey(uint32_t modelId, uint32_t nodeIndex);
        static uint64_t ComputeGpuBufferBytes(const StaticMesh& mesh);
        static uint32_t FindGpuMeshIndexForDescriptor(const CpuModelData& cpuData, int32_t descriptorIndex);
        static glm::vec3 ComputeNodeLocalPivot(const CpuModelData& cpuData, int32_t descriptorIndex);
        EntityID FindPreviewEntity() const;
        void SyncSceneMeshOutline();
        void EnsureBaselineSnapshot(uint32_t modelId, const CpuModelData& cpuData);
        void PropagateSubtreeTransform(uint32_t modelId, const CpuModelData& cpuData,
            uint32_t targetNodeIndex, const glm::mat4& newGlobalMatrix);

    private:
        ModelManager* _modelManager = nullptr;
        SceneManager* _sceneManager = nullptr;
        uint32_t _selectedModelId = INVALID_MODEL_ID;
        int32_t _selectedNodeIndex = INVALID_NODE_INDEX;
        uint64_t _transformRevision = 0;

        // Baseline imported transforms captured before first edit, enabling clean per-node & full resets.
        std::unordered_map<uint32_t, std::vector<glm::mat4>> _originalNodeTransforms;
        std::unordered_map<uint64_t, CachedEulerTRS> _cachedEulerTRS;
    };
}
