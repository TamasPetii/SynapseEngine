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

#include "ModelApiImpl.h"
#include "Engine/Scene/Insiders/SceneInsider.h"
#include "Engine/Component/Core/TagComponent.h"
#include "Engine/Component/Core/TransformComponent.h"
#include "Engine/Component/Core/CameraComponent.h"
#include "Engine/Component/Rendering/ModelComponent.h"
#include "Editor/EditorApi/EditorApiUtils.h"
#include "Engine/Logger/SynLog.h"

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtx/matrix_decompose.hpp>
#include <glm/gtx/quaternion.hpp>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <limits>
#include <queue>
#include <unordered_set>

namespace Syn {

    namespace {
        glm::mat4 ComposeTRS(const glm::vec3& position, const glm::vec3& rotationDeg, const glm::vec3& scale) {
            const glm::mat4 t = glm::translate(glm::mat4(1.0f), position);
            const glm::mat4 r = glm::toMat4(glm::quat(glm::radians(rotationDeg)));
            const glm::mat4 s = glm::scale(glm::mat4(1.0f), scale);
            return t * r * s;
        }

        void DecomposeTRS(const glm::mat4& matrix, glm::vec3& outPos, glm::vec3& outRotDeg, glm::vec3& outScale) {
            glm::vec3 skew{};
            glm::vec4 perspective{};
            glm::quat orientation{ 1.0f, 0.0f, 0.0f, 0.0f };
            if (glm::decompose(matrix, outScale, orientation, outPos, skew, perspective)) {
                outRotDeg = glm::degrees(glm::eulerAngles(glm::normalize(orientation)));
            } else {
                outPos = glm::vec3(matrix[3]);
                outRotDeg = glm::vec3(0.0f);
                outScale = glm::vec3(1.0f);
            }
        }
    }

    uint64_t ModelApiImpl::MakeNodeKey(uint32_t modelId, uint32_t nodeIndex) {
        return (static_cast<uint64_t>(modelId) << 32) | static_cast<uint64_t>(nodeIndex);
    }

    uint64_t ModelApiImpl::ComputeGpuBufferBytes(const StaticMesh& mesh) {
        uint64_t total = 0;
        const auto addBuf = [&](const std::unique_ptr<Vk::Buffer>& buf) {
            if (buf) total += static_cast<uint64_t>(buf->GetSize());
        };
        const auto& hw = mesh.hardwareBuffers;
        addBuf(hw.vertexPositions);
        addBuf(hw.vertexAttributes);
        addBuf(hw.indices);
        addBuf(hw.meshMaterialIndices);
        addBuf(hw.meshDescriptors);
        addBuf(hw.meshColliders);
        addBuf(hw.lodDescriptors);
        addBuf(hw.meshletVertexIndices);
        addBuf(hw.meshletTriangleIndices);
        addBuf(hw.meshletDescriptors);
        addBuf(hw.meshletDrawDescriptors);
        addBuf(hw.meshletColliders);
        addBuf(hw.nodeTransforms);
        return total;
    }

    uint32_t ModelApiImpl::FindGpuMeshIndexForDescriptor(const CpuModelData& cpuData, int32_t descriptorIndex) {
        if (descriptorIndex < 0 || static_cast<size_t>(descriptorIndex) >= cpuData.meshNodeDescriptors.size()) {
            return UINT32_MAX;
        }
        if (cpuData.meshNodeDescriptors[descriptorIndex].meshIndex == UINT32_MAX) {
            return UINT32_MAX;
        }

        uint32_t validMeshCounter = 0;
        for (int32_t i = 0; i < descriptorIndex; ++i) {
            if (cpuData.meshNodeDescriptors[i].meshIndex != UINT32_MAX) {
                ++validMeshCounter;
            }
        }
        return validMeshCounter;
    }

    glm::vec3 ModelApiImpl::ComputeNodeLocalPivot(const CpuModelData& cpuData, int32_t descriptorIndex) {
        if (descriptorIndex < 0 || static_cast<size_t>(descriptorIndex) >= cpuData.meshNodeDescriptors.size()) {
            return glm::vec3(0.0f);
        }

        const uint32_t gpuMeshIdx = FindGpuMeshIndexForDescriptor(cpuData, descriptorIndex);
        if (gpuMeshIdx != UINT32_MAX && gpuMeshIdx < cpuData.meshColliders.size()) {
            return cpuData.meshColliders[gpuMeshIdx].center;
        }

        // Transform-only group node: compute center of all descendant meshes expressed in this node's local space
        const auto& rootDesc = cpuData.meshNodeDescriptors[descriptorIndex];
        if (rootDesc.nodeIndex >= cpuData.nodeTransforms.size()) return glm::vec3(0.0f);

        std::unordered_map<uint32_t, std::vector<uint32_t>> childNodes;
        for (const auto& d : cpuData.meshNodeDescriptors) {
            if (d.parentNodeIndex != UINT32_MAX && d.nodeIndex != d.parentNodeIndex) {
                childNodes[d.parentNodeIndex].push_back(d.nodeIndex);
            }
        }

        std::unordered_set<uint32_t> subtreeNodes;
        std::queue<uint32_t> bfs;
        subtreeNodes.insert(rootDesc.nodeIndex);
        bfs.push(rootDesc.nodeIndex);
        while (!bfs.empty()) {
            const uint32_t curr = bfs.front();
            bfs.pop();
            if (auto it = childNodes.find(curr); it != childNodes.end()) {
                for (uint32_t c : it->second) {
                    if (subtreeNodes.insert(c).second) bfs.push(c);
                }
            }
        }

        const glm::mat4 rootGlobal = cpuData.nodeTransforms[rootDesc.nodeIndex];
        const float rootDet = glm::determinant(glm::mat3(rootGlobal));
        const glm::mat4 invRootGlobal = (std::abs(rootDet) > 1e-8f) ? glm::inverse(rootGlobal) : glm::mat4(1.0f);

        glm::vec3 bMin(std::numeric_limits<float>::max());
        glm::vec3 bMax(std::numeric_limits<float>::lowest());
        bool found = false;

        for (size_t m = 0; m < cpuData.meshColliders.size() && m < cpuData.meshNodeIndices.size(); ++m) {
            const uint32_t nIdx = cpuData.meshNodeIndices[m];
            if (!subtreeNodes.contains(nIdx) || nIdx >= cpuData.nodeTransforms.size()) continue;
            const glm::mat4 relMat = invRootGlobal * cpuData.nodeTransforms[nIdx];
            const glm::vec3 cLocal = glm::vec3(relMat * glm::vec4(cpuData.meshColliders[m].center, 1.0f));
            bMin = glm::min(bMin, cLocal);
            bMax = glm::max(bMax, cLocal);
            found = true;
        }

        return found ? ((bMin + bMax) * 0.5f) : glm::vec3(0.0f);
    }

    EntityID ModelApiImpl::FindPreviewEntity() const {
        if (!_sceneManager) return NULL_ENTITY;
        auto scene = _sceneManager->GetActiveScene();
        if (!scene) return NULL_ENTITY;

        auto& registry = SceneInsider::GetRegistry(*scene, SceneInsider::GetKey());
        auto tagPool = registry.GetPool<TagComponent>();
        if (!tagPool) return NULL_ENTITY;

        for (EntityID entity : tagPool->GetDenseEntities()) {
            const auto& tag = tagPool->Get(entity);
            if (tag.tag == "Preview" && registry.HasComponent<ModelComponent>(entity)) {
                return entity;
            }
        }
        return NULL_ENTITY;
    }

    void ModelApiImpl::SyncSceneMeshOutline() {
        if (!_sceneManager) return;
        auto scene = _sceneManager->GetActiveScene();
        if (!scene) return;

        const EntityID previewEntity = FindPreviewEntity();
        if (previewEntity == NULL_ENTITY) return;

        if (_selectedModelId == INVALID_MODEL_ID) {
            scene->SetSelectedMeshIndex(UINT32_MAX);
            scene->SetSelectedEntity(NULL_ENTITY);
            return;
        }

        if (_selectedNodeIndex >= 0) {
            if (const CpuModelData* cpuData = GetModelCpuData(_selectedModelId)) {
                const uint32_t gpuMeshIdx = FindGpuMeshIndexForDescriptor(*cpuData, _selectedNodeIndex);
                if (gpuMeshIdx != UINT32_MAX) {
                    scene->SetSelectedEntity(previewEntity);
                    scene->SetSelectedMeshIndex(gpuMeshIdx);
                    return;
                }
            }
        }

        // Model root or non-mesh group: clear mesh filter so entity selection/outline applies cleanly
        scene->SetSelectedMeshIndex(UINT32_MAX);
    }

    std::vector<ModelItemData> ModelApiImpl::GetAllModels() const {
        if (!_modelManager) return {};

        std::vector<ModelItemData> result;
        const auto paths = _modelManager->GetResourcePaths();

        for (uint32_t i = 0; i < paths.size(); ++i) {
            if (_modelManager->GetEntryState(i) == ResourceState::Ready) {
                ModelItemData item;
                item.id = i;
                item.path = paths[i];
                item.name = std::filesystem::path(paths[i]).filename().string();

                if (auto resource = _modelManager->GetResource(i)) {
                    const auto& cpu = resource->cpuData;
                    item.meshCount = cpu.globalMeshCount;
                    item.vertexCount = cpu.globalVertexCount;
                    item.triangleCount = (cpu.globalLod0IndexCount > 0 ? cpu.globalLod0IndexCount : cpu.globalIndexCount) / 3u;
                    item.nodeCount = static_cast<uint32_t>(cpu.meshNodeDescriptors.size());
                    item.gpuMemoryBytes = ComputeGpuBufferBytes(*resource);
                }

                result.push_back(std::move(item));
            }
        }
        return result;
    }

    uint64_t ModelApiImpl::GetVersion() const {
        return _modelManager ? _modelManager->GetVersion() : 0;
    }

    uint64_t ModelApiImpl::GetTransformRevision() const {
        return _transformRevision;
    }

    void ModelApiImpl::SetSelected(uint32_t modelId, int32_t nodeIndex) {
        _selectedModelId = modelId;
        _selectedNodeIndex = nodeIndex;
        SyncSceneMeshOutline();
    }

    std::pair<uint32_t, int32_t> ModelApiImpl::GetSelected() const {
        return { _selectedModelId, _selectedNodeIndex };
    }

    const CpuModelData* ModelApiImpl::GetModelCpuData(uint32_t modelId) const {
        if (!_modelManager || modelId == INVALID_MODEL_ID) return nullptr;

        auto resource = _modelManager->GetResource(modelId);
        if (resource) {
            return &resource->cpuData;
        }
        return nullptr;
    }

    std::string ModelApiImpl::GetNodeName(uint32_t modelId, uint32_t nodeIndex) const {
        if (!_modelManager || modelId == INVALID_MODEL_ID)
            return "Node_" + std::to_string(nodeIndex);

        auto resource = _modelManager->GetResource(modelId);
        if (!resource || nodeIndex >= resource->cpuData.meshNodeDescriptors.size()) {
            return "Node_" + std::to_string(nodeIndex);
        }
        const std::string& name = resource->cpuData.meshNodeDescriptors[nodeIndex].name;
        return name.empty() ? ("Node_" + std::to_string(nodeIndex)) : name;
    }

    uint64_t ModelApiImpl::GetModelGpuMemoryBytes(uint32_t modelId) const {
        if (!_modelManager || modelId == INVALID_MODEL_ID) return 0;
        auto resource = _modelManager->GetResource(modelId);
        return resource ? ComputeGpuBufferBytes(*resource) : 0;
    }

    int32_t ModelApiImpl::ResolveDescriptorIndexFromGpuMesh(uint32_t modelId, uint32_t gpuMeshIndex) const {
        if (gpuMeshIndex == UINT32_MAX) return INVALID_NODE_INDEX;
        const CpuModelData* cpuData = GetModelCpuData(modelId);
        if (!cpuData) return INVALID_NODE_INDEX;

        uint32_t validMeshCounter = 0;
        for (size_t i = 0; i < cpuData->meshNodeDescriptors.size(); ++i) {
            if (cpuData->meshNodeDescriptors[i].meshIndex != UINT32_MAX) {
                if (validMeshCounter == gpuMeshIndex) {
                    return static_cast<int32_t>(i);
                }
                ++validMeshCounter;
            }
        }
        return INVALID_NODE_INDEX;
    }

    bool ModelApiImpl::GetNodeTransform(uint32_t modelId, int32_t descriptorIndex, ModelNodeTransformData& outTransform) const {
        const CpuModelData* cpuData = GetModelCpuData(modelId);
        if (!cpuData || descriptorIndex < 0 || static_cast<size_t>(descriptorIndex) >= cpuData->meshNodeDescriptors.size()) {
            return false;
        }

        const auto& desc = cpuData->meshNodeDescriptors[descriptorIndex];
        if (desc.nodeIndex >= cpuData->nodeTransforms.size()) {
            return false;
        }

        const glm::mat4 globalMat = cpuData->nodeTransforms[desc.nodeIndex];
        const glm::mat4 parentMat = (desc.parentNodeIndex != UINT32_MAX && desc.parentNodeIndex < cpuData->nodeTransforms.size())
            ? cpuData->nodeTransforms[desc.parentNodeIndex]
            : glm::mat4(1.0f);

        const float parentDet = glm::determinant(glm::mat3(parentMat));
        const glm::mat4 localMat = (std::abs(parentDet) > 1e-8f)
            ? (glm::inverse(parentMat) * globalMat)
            : globalMat;

        const glm::vec3 localPivot = ComputeNodeLocalPivot(*cpuData, descriptorIndex);
        const glm::mat4 pivotMat = glm::translate(glm::mat4(1.0f), localPivot);
        const glm::mat4 invPivotMat = glm::translate(glm::mat4(1.0f), -localPivot);

        outTransform.localPivot = localPivot;
        outTransform.localMatrix = localMat;
        outTransform.globalMatrix = globalMat;
        outTransform.pivotedGlobalMatrix = globalMat * pivotMat;
        outTransform.parentGlobalMatrix = parentMat;

        const uint64_t key = MakeNodeKey(modelId, desc.nodeIndex);
        if (auto it = _cachedEulerTRS.find(key); it != _cachedEulerTRS.end()) {
            outTransform.position = it->second.position;
            outTransform.rotation = it->second.rotation;
            outTransform.scale = it->second.scale;
        } else {
            // Decompose around the mesh's own center pivot so identity-imported meshes read clean (0,0,0) / (0,0,0) / (1,1,1)
            const glm::mat4 pivotedLocal = invPivotMat * localMat * pivotMat;
            DecomposeTRS(pivotedLocal, outTransform.position, outTransform.rotation, outTransform.scale);
        }

        return true;
    }

    void ModelApiImpl::EnsureBaselineSnapshot(uint32_t modelId, const CpuModelData& cpuData) {
        if (!_originalNodeTransforms.contains(modelId)) {
            _originalNodeTransforms.emplace(modelId, cpuData.nodeTransforms);
        }
    }

    void ModelApiImpl::PropagateSubtreeTransform(uint32_t modelId, const CpuModelData& cpuData,
        uint32_t targetNodeIndex, const glm::mat4& newGlobalMatrix)
    {
        if (!_modelManager || targetNodeIndex >= cpuData.nodeTransforms.size()) return;

        std::vector<glm::mat4> updatedGlobals = cpuData.nodeTransforms;
        const glm::mat4 oldGlobal = updatedGlobals[targetNodeIndex];
        updatedGlobals[targetNodeIndex] = newGlobalMatrix;

        std::unordered_map<uint32_t, std::vector<uint32_t>> childNodes;
        std::unordered_set<uint64_t> seenEdges;
        for (const auto& d : cpuData.meshNodeDescriptors) {
            if (d.parentNodeIndex != UINT32_MAX && d.nodeIndex != d.parentNodeIndex) {
                const uint64_t edgeKey = (static_cast<uint64_t>(d.parentNodeIndex) << 32) | d.nodeIndex;
                if (seenEdges.insert(edgeKey).second) {
                    childNodes[d.parentNodeIndex].push_back(d.nodeIndex);
                }
            }
        }

        const float oldDet = glm::determinant(glm::mat3(oldGlobal));
        if (std::abs(oldDet) > 1e-8f) {
            const glm::mat4 delta = newGlobalMatrix * glm::inverse(oldGlobal);
            std::queue<uint32_t> bfs;
            std::unordered_set<uint32_t> visited;
            visited.insert(targetNodeIndex);

            if (auto it = childNodes.find(targetNodeIndex); it != childNodes.end()) {
                for (uint32_t c : it->second) {
                    if (visited.insert(c).second) bfs.push(c);
                }
            }

            while (!bfs.empty()) {
                const uint32_t curr = bfs.front();
                bfs.pop();
                if (curr < updatedGlobals.size()) {
                    updatedGlobals[curr] = delta * updatedGlobals[curr];
                }
                if (auto it = childNodes.find(curr); it != childNodes.end()) {
                    for (uint32_t c : it->second) {
                        if (visited.insert(c).second) bfs.push(c);
                    }
                }
            }
        }

        if (_modelManager->UpdateNodeTransforms(modelId, updatedGlobals)) {
            ++_transformRevision;
        }
    }

    void ModelApiImpl::SetNodeLocalTransform(uint32_t modelId, int32_t descriptorIndex,
        const glm::vec3& position, const glm::vec3& rotationDeg, const glm::vec3& scale)
    {
        const CpuModelData* cpuData = GetModelCpuData(modelId);
        if (!cpuData || descriptorIndex < 0 || static_cast<size_t>(descriptorIndex) >= cpuData->meshNodeDescriptors.size()) {
            return;
        }

        const auto& desc = cpuData->meshNodeDescriptors[descriptorIndex];
        if (desc.nodeIndex >= cpuData->nodeTransforms.size()) return;

        EnsureBaselineSnapshot(modelId, *cpuData);

        glm::vec3 safeScale = scale;
        if (std::abs(safeScale.x) < 1e-4f) safeScale.x = (safeScale.x >= 0.0f) ? 1e-4f : -1e-4f;
        if (std::abs(safeScale.y) < 1e-4f) safeScale.y = (safeScale.y >= 0.0f) ? 1e-4f : -1e-4f;
        if (std::abs(safeScale.z) < 1e-4f) safeScale.z = (safeScale.z >= 0.0f) ? 1e-4f : -1e-4f;

        _cachedEulerTRS[MakeNodeKey(modelId, desc.nodeIndex)] = { position, rotationDeg, safeScale };

        const glm::mat4 parentMat = (desc.parentNodeIndex != UINT32_MAX && desc.parentNodeIndex < cpuData->nodeTransforms.size())
            ? cpuData->nodeTransforms[desc.parentNodeIndex]
            : glm::mat4(1.0f);

        // Apply rotation & scale around the node's own local pivot center
        const glm::vec3 localPivot = ComputeNodeLocalPivot(*cpuData, descriptorIndex);
        const glm::mat4 pivotMat = glm::translate(glm::mat4(1.0f), localPivot);
        const glm::mat4 invPivotMat = glm::translate(glm::mat4(1.0f), -localPivot);

        const glm::mat4 newLocal = pivotMat * ComposeTRS(position, rotationDeg, safeScale) * invPivotMat;
        const glm::mat4 newGlobal = parentMat * newLocal;

        PropagateSubtreeTransform(modelId, *cpuData, desc.nodeIndex, newGlobal);
    }

    void ModelApiImpl::SetNodeGlobalTransform(uint32_t modelId, int32_t descriptorIndex, const glm::mat4& newGlobalMatrix) {
        const CpuModelData* cpuData = GetModelCpuData(modelId);
        if (!cpuData || descriptorIndex < 0 || static_cast<size_t>(descriptorIndex) >= cpuData->meshNodeDescriptors.size()) {
            return;
        }

        const auto& desc = cpuData->meshNodeDescriptors[descriptorIndex];
        if (desc.nodeIndex >= cpuData->nodeTransforms.size()) return;

        EnsureBaselineSnapshot(modelId, *cpuData);

        const glm::mat4 parentMat = (desc.parentNodeIndex != UINT32_MAX && desc.parentNodeIndex < cpuData->nodeTransforms.size())
            ? cpuData->nodeTransforms[desc.parentNodeIndex]
            : glm::mat4(1.0f);
        const float parentDet = glm::determinant(glm::mat3(parentMat));
        const glm::mat4 newLocal = (std::abs(parentDet) > 1e-8f)
            ? (glm::inverse(parentMat) * newGlobalMatrix)
            : newGlobalMatrix;

        const glm::vec3 localPivot = ComputeNodeLocalPivot(*cpuData, descriptorIndex);
        const glm::mat4 pivotMat = glm::translate(glm::mat4(1.0f), localPivot);
        const glm::mat4 invPivotMat = glm::translate(glm::mat4(1.0f), -localPivot);

        CachedEulerTRS trs{};
        DecomposeTRS(invPivotMat * newLocal * pivotMat, trs.position, trs.rotation, trs.scale);
        _cachedEulerTRS[MakeNodeKey(modelId, desc.nodeIndex)] = trs;

        PropagateSubtreeTransform(modelId, *cpuData, desc.nodeIndex, newGlobalMatrix);
    }

    void ModelApiImpl::ResetNodeTransform(uint32_t modelId, int32_t descriptorIndex) {
        const CpuModelData* cpuData = GetModelCpuData(modelId);
        if (!cpuData || descriptorIndex < 0 || static_cast<size_t>(descriptorIndex) >= cpuData->meshNodeDescriptors.size()) {
            return;
        }

        const auto itBase = _originalNodeTransforms.find(modelId);
        if (itBase == _originalNodeTransforms.end()) return;

        const auto& desc = cpuData->meshNodeDescriptors[descriptorIndex];
        if (desc.nodeIndex >= itBase->second.size() || desc.nodeIndex >= cpuData->nodeTransforms.size()) return;

        const glm::mat4 origGlobal = itBase->second[desc.nodeIndex];
        const glm::mat4 origParent = (desc.parentNodeIndex != UINT32_MAX && desc.parentNodeIndex < itBase->second.size())
            ? itBase->second[desc.parentNodeIndex]
            : glm::mat4(1.0f);
        const float origParentDet = glm::determinant(glm::mat3(origParent));
        const glm::mat4 origLocal = (std::abs(origParentDet) > 1e-8f)
            ? (glm::inverse(origParent) * origGlobal)
            : origGlobal;

        const glm::mat4 curParent = (desc.parentNodeIndex != UINT32_MAX && desc.parentNodeIndex < cpuData->nodeTransforms.size())
            ? cpuData->nodeTransforms[desc.parentNodeIndex]
            : glm::mat4(1.0f);

        _cachedEulerTRS.erase(MakeNodeKey(modelId, desc.nodeIndex));
        PropagateSubtreeTransform(modelId, *cpuData, desc.nodeIndex, curParent * origLocal);
    }

    void ModelApiImpl::ResetAllNodeTransforms(uint32_t modelId) {
        auto itBase = _originalNodeTransforms.find(modelId);
        if (itBase == _originalNodeTransforms.end() || !_modelManager) return;

        if (_modelManager->UpdateNodeTransforms(modelId, itBase->second)) {
            std::erase_if(_cachedEulerTRS, [modelId](const auto& kv) {
                return (kv.first >> 32) == static_cast<uint64_t>(modelId);
            });
            _originalNodeTransforms.erase(itBase);
            ++_transformRevision;
        }
    }

    bool ModelApiImpl::HasModifiedNodeTransforms(uint32_t modelId) const {
        return _originalNodeTransforms.contains(modelId);
    }

    void ModelApiImpl::ApplyModelToPreviewObject(uint32_t modelId) {
        if (!_sceneManager) return;
        auto scene = _sceneManager->GetActiveScene();
        if (!scene) return;

        auto& registry = SceneInsider::GetRegistry(*scene, SceneInsider::GetKey());
        auto tagPool = registry.GetPool<TagComponent>();
        if (!tagPool) return;

        for (EntityID entity : tagPool->GetDenseEntities()) {
            const auto& tag = tagPool->Get(entity);
            if (tag.tag == "Preview" && registry.HasComponent<ModelComponent>(entity)) {
                EditorApiUtils::ModifyComponent<ModelComponent>(
                    _sceneManager,
                    entity,
                    [modelId](auto& modelComp, auto) {
                        modelComp.modelIndex = modelId;
                    }
                );
            }
        }

        if (modelId != INVALID_MODEL_ID && _modelManager) {
            auto resource = _modelManager->GetResource(modelId);
            if (resource) {
                const glm::vec3 center = resource->cpuData.globalCollider.center;
                const float radius = std::max(0.01f, resource->cpuData.globalCollider.radius * 1.05f);

                float targetSize = radius;
                if (targetSize > 100.0f) targetSize = 100.0f;

                const float scaleFactor = targetSize / (radius * 2.0f);

                for (EntityID entity : tagPool->GetDenseEntities()) {
                    const auto& tag = tagPool->Get(entity);

                    if (tag.tag == "Preview" && registry.HasComponent<TransformComponent>(entity)) {
                        EditorApiUtils::ModifyComponent<TransformComponent>(
                            _sceneManager,
                            entity,
                            [center, scaleFactor](auto& transformComp, auto) {
                                transformComp.scale = glm::vec3(scaleFactor);
                            }
                        );
                    }

                    if (tag.tag == "Camera" && registry.HasComponent<CameraComponent>(entity)) {
                        EditorApiUtils::ModifyComponent<CameraComponent>(
                            _sceneManager,
                            entity,
                            [targetSize](auto& camComp, auto) {
                                camComp.target = glm::vec3(0.0f);
                                camComp.distance = targetSize * 1.25f;
                            }
                        );
                    }
                }
            }
        }

        SyncSceneMeshOutline();
        Syn::Info("ModelApiImpl: Applied model {} to preview object and adjusted camera.", modelId);
    }

    glm::mat4 ModelApiImpl::GetPreviewEntityWorldMatrix() const {
        if (!_sceneManager) return glm::mat4(1.0f);
        const EntityID previewEntity = FindPreviewEntity();
        if (previewEntity == NULL_ENTITY) return glm::mat4(1.0f);

        return EditorApiUtils::ReadComponent<TransformComponent>(
            _sceneManager,
            previewEntity,
            [](const auto& t) { return t.transform; },
            glm::mat4(1.0f)
        );
    }
}
