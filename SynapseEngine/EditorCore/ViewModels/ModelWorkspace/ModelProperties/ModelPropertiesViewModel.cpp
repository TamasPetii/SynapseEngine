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

#include "ModelPropertiesViewModel.h"

namespace Syn {
    ModelPropertiesViewModel::ModelPropertiesViewModel(IModelApi* modelApi, IMaterialApi* materialApi)
        : _modelApi(modelApi), _materialApi(materialApi)
    {}

    void ModelPropertiesViewModel::SyncWithEngine() {
        if (!_modelApi) return;

        const auto [selModel, selDesc] = _modelApi->GetSelected();
        const uint64_t modelVer = _modelApi->GetVersion();
        const uint64_t xfRev = _modelApi->GetTransformRevision();

        if (selModel != _lastModelId ||
            selDesc != _lastDescriptorIndex ||
            modelVer != _lastModelVersion ||
            xfRev != _lastTransformRevision)
        {
            _lastModelId = selModel;
            _lastDescriptorIndex = selDesc;
            _lastModelVersion = modelVer;
            _lastTransformRevision = xfRev;
            UpdateState();
        }
    }

    void ModelPropertiesViewModel::Dispatch(const ModelPropertiesIntent& intent) {
        std::visit([this](auto&& arg) {
            using T = std::decay_t<decltype(arg)>;

            if constexpr (std::is_same_v<T, ModelPropertiesRefreshIntent>) {
                UpdateState();
            }
            else if constexpr (std::is_same_v<T, ModelPropertiesSetNodeTransformIntent>) {
                if (!_modelApi || !_state.hasSelection || !_state.isNodeSelected) return;
                _state.localPosition = arg.position;
                _state.localRotation = arg.rotation;
                _state.localScale = arg.scale;
                _modelApi->SetNodeLocalTransform(
                    _state.selectedModelId,
                    _state.selectedDescriptorIndex,
                    arg.position,
                    arg.rotation,
                    arg.scale
                );
                _lastTransformRevision = _modelApi->GetTransformRevision();
                _state.hasModifiedTransforms = _modelApi->HasModifiedNodeTransforms(_state.selectedModelId);
            }
            else if constexpr (std::is_same_v<T, ModelPropertiesResetNodeTransformIntent>) {
                if (!_modelApi || !_state.hasSelection || !_state.isNodeSelected) return;
                _modelApi->ResetNodeTransform(_state.selectedModelId, _state.selectedDescriptorIndex);
                _lastTransformRevision = _modelApi->GetTransformRevision();
                UpdateState();
            }
            else if constexpr (std::is_same_v<T, ModelPropertiesResetAllTransformsIntent>) {
                if (!_modelApi || !_state.hasSelection) return;
                _modelApi->ResetAllNodeTransforms(_state.selectedModelId);
                _lastTransformRevision = _modelApi->GetTransformRevision();
                UpdateState();
            }
        }, intent);
    }

    void ModelPropertiesViewModel::UpdateState() {
        _state = ModelPropertiesState{};
        _state.hasSelection = (_lastModelId != INVALID_MODEL_ID);
        _state.selectedModelId = _lastModelId;
        _state.selectedDescriptorIndex = _lastDescriptorIndex;

        if (!_state.hasSelection || !_modelApi) return;

        const CpuModelData* cpuData = _modelApi->GetModelCpuData(_lastModelId);
        if (!cpuData) {
            _state.hasSelection = false;
            return;
        }

        const auto models = _modelApi->GetAllModels();
        for (const auto& m : models) {
            if (m.id == _lastModelId) {
                _state.modelName = m.name;
                _state.modelPath = m.path;
                break;
            }
        }

        _state.globalVertexCount = cpuData->globalVertexCount;
        _state.globalIndexCount = cpuData->globalIndexCount;
        _state.globalLod0IndexCount = cpuData->globalLod0IndexCount;
        _state.globalMeshCount = cpuData->globalMeshCount;
        _state.totalNodeCount = static_cast<uint32_t>(cpuData->meshNodeDescriptors.size());
        _state.gpuMemoryBytes = _modelApi->GetModelGpuMemoryBytes(_lastModelId);
        _state.globalAabbMin = cpuData->globalCollider.aabbMin;
        _state.globalAabbMax = cpuData->globalCollider.aabbMax;
        _state.globalCenter = cpuData->globalCollider.center;
        _state.globalRadius = cpuData->globalCollider.radius;
        _state.hasModifiedTransforms = _modelApi->HasModifiedNodeTransforms(_lastModelId);

        if (_lastDescriptorIndex >= 0 && static_cast<size_t>(_lastDescriptorIndex) < cpuData->meshNodeDescriptors.size()) {
            _state.isNodeSelected = true;
            const auto& desc = cpuData->meshNodeDescriptors[_lastDescriptorIndex];

            _state.nodeName = desc.name.empty() ? ("Node_" + std::to_string(_lastDescriptorIndex)) : desc.name;
            _state.nodeIndex = desc.nodeIndex;
            _state.parentNodeIndex = desc.parentNodeIndex;
            _state.meshIndex = desc.meshIndex;
            _state.isMeshNode = (desc.meshIndex != UINT32_MAX);
            _state.nodeVertexCount = desc.vertexCount;
            _state.nodeIndexCount = desc.indexCount;

            if (desc.parentNodeIndex == UINT32_MAX) {
                _state.parentNodeName = "Model Root";
            } else {
                _state.parentNodeName = "Node #" + std::to_string(desc.parentNodeIndex);
                for (const auto& candidate : cpuData->meshNodeDescriptors) {
                    if (candidate.nodeIndex == desc.parentNodeIndex && !candidate.name.empty()) {
                        _state.parentNodeName = candidate.name;
                        break;
                    }
                }
            }

            ModelNodeTransformData xf{};
            if (_modelApi->GetNodeTransform(_lastModelId, _lastDescriptorIndex, xf)) {
                _state.localPosition = xf.position;
                _state.localRotation = xf.rotation;
                _state.localScale = xf.scale;
            }

            if (_state.isMeshNode) {
                uint32_t validMeshCounter = 0;
                for (int32_t i = 0; i < _lastDescriptorIndex; ++i) {
                    if (cpuData->meshNodeDescriptors[i].meshIndex != UINT32_MAX) {
                        ++validMeshCounter;
                    }
                }
                _state.gpuMeshIndex = validMeshCounter;

                for (uint32_t lod = 0; lod < 4; ++lod) {
                    const uint32_t flatLodIdx = validMeshCounter * 4u + lod;
                    if (flatLodIdx < cpuData->meshDescriptors.size()) {
                        _state.lodStats[lod].triangleCount = cpuData->meshDescriptors[flatLodIdx].indexCount / 3u;
                    }
                    if (flatLodIdx < cpuData->meshletDrawDescriptors.size()) {
                        _state.lodStats[lod].meshletCount = cpuData->meshletDrawDescriptors[flatLodIdx].meshletCount;
                    }
                }

                _state.nodeMeshletCount = _state.lodStats[0].meshletCount;

                if (validMeshCounter < cpuData->meshMaterialIndices.size()) {
                    _state.nodeMaterialId = cpuData->meshMaterialIndices[validMeshCounter];
                    if (_materialApi && _state.nodeMaterialId != INVALID_MATERIAL_ID) {
                        _state.nodeMaterialName = _materialApi->GetMaterialName(_state.nodeMaterialId);
                    }
                }

                if (validMeshCounter < cpuData->meshColliders.size()) {
                    _state.nodeAabbMin = cpuData->meshColliders[validMeshCounter].aabbMin;
                    _state.nodeAabbMax = cpuData->meshColliders[validMeshCounter].aabbMax;
                    _state.nodeRadius = cpuData->meshColliders[validMeshCounter].radius;
                }
            }
        }
    }
}
