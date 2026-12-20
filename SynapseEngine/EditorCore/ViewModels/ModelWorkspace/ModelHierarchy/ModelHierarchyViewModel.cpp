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

#include "ModelHierarchyViewModel.h"
#include "Editor/Manager/EditorIcons.h"
#include <algorithm>
#include <cctype>

namespace Syn {
    namespace {
        std::string ToLowerStr(std::string_view input) {
            std::string out(input);
            std::transform(out.begin(), out.end(), out.begin(),
                [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return out;
        }
    }

    ModelHierarchyViewModel::ModelHierarchyViewModel(IModelApi* modelApi, IPreviewApi* previewApi)
        : _modelApi(modelApi), _previewApi(previewApi)
    {}

    uint64_t ModelHierarchyViewModel::GetNodeKey(uint32_t modelId, int32_t descriptorIndex) const {
        return (static_cast<uint64_t>(modelId) << 32) | static_cast<uint32_t>(descriptorIndex);
    }

    void ModelHierarchyViewModel::SyncWithEngine() {
        if (!_modelApi) return;

        const uint64_t currentVersion = _modelApi->GetVersion();
        const auto [selModelId, selDescriptorIdx] = _modelApi->GetSelected();

        if (currentVersion != _lastEngineVersion) {
            _lastEngineVersion = currentVersion;
            _isModelsDirty = true;
            _isTreeDirty = true;
        }

        const bool modelChanged = (_state.selectedModelId != selModelId);
        const bool nodeChanged = (_state.selectedDescriptorIndex != selDescriptorIdx);

        if (modelChanged || nodeChanged) {
            _state.selectedModelId = selModelId;
            _state.selectedDescriptorIndex = selDescriptorIdx;

            if (modelChanged && selModelId != INVALID_MODEL_ID) {
                if (_initializedModels.insert(selModelId).second) {
                    ExpandAllForSelectedModel();
                }
                _isTreeDirty = true;
            } else if (nodeChanged && selModelId != INVALID_MODEL_ID && selDescriptorIdx >= 0) {
                ExpandAncestorsOfDescriptor(selModelId, selDescriptorIdx);
                _isTreeDirty = true;
            } else if (modelChanged) {
                _isTreeDirty = true;
            }
        }

        if (_isModelsDirty) {
            RebuildModelList();
            _isModelsDirty = false;
        }

        if (_isTreeDirty) {
            RebuildFlatList();
            _isTreeDirty = false;
        }

        _state.hasModifiedTransforms = (_state.selectedModelId != INVALID_MODEL_ID)
            && _modelApi->HasModifiedNodeTransforms(_state.selectedModelId);

        if (_previewApi) {
            _state.atlasHandle = _previewApi->GetAtlasHandle();

            for (auto& node : _state.filteredModels) {
                if (!node.hasPreview) {
                    if (_previewApi->GetPreviewUVs(PreviewResourceType::Model, node.id, node.uv0, node.uv1)) {
                        node.hasPreview = true;
                    }
                }
            }
        }
    }

    void ModelHierarchyViewModel::Dispatch(const ModelHierarchyIntent& intent) {
        std::visit([this](auto&& arg) {
            using T = std::decay_t<decltype(arg)>;

            if constexpr (std::is_same_v<T, ModelHierarchySelectIntent>) {
                const bool modelChanged = (_state.selectedModelId != arg.modelId);
                if (_modelApi) {
                    _modelApi->SetSelected(arg.modelId, arg.descriptorIndex);
                    if (modelChanged && arg.modelId != INVALID_MODEL_ID) {
                        _modelApi->ApplyModelToPreviewObject(arg.modelId);
                    }
                }

                _state.selectedModelId = arg.modelId;
                _state.selectedDescriptorIndex = arg.descriptorIndex;

                if (modelChanged) {
                    if (arg.modelId != INVALID_MODEL_ID && _initializedModels.insert(arg.modelId).second) {
                        ExpandAllForSelectedModel();
                    }
                    _isTreeDirty = true;
                }
            }
            else if constexpr (std::is_same_v<T, ModelHierarchyToggleExpandIntent>) {
                const uint64_t key = GetNodeKey(arg.modelId, arg.descriptorIndex);
                if (arg.expand) _expandedNodes.insert(key);
                else _expandedNodes.erase(key);
                _isTreeDirty = true;
            }
            else if constexpr (std::is_same_v<T, ModelHierarchyExpandAllNodesIntent>) {
                ExpandAllForSelectedModel();
                _isTreeDirty = true;
            }
            else if constexpr (std::is_same_v<T, ModelHierarchyCollapseAllNodesIntent>) {
                if (_state.selectedModelId != INVALID_MODEL_ID) {
                    const uint32_t mId = _state.selectedModelId;
                    std::erase_if(_expandedNodes, [mId](uint64_t k) {
                        return static_cast<uint32_t>(k >> 32) == mId;
                    });
                    // Keep root model node expanded so top-level children remain visible
                    _expandedNodes.insert(GetNodeKey(mId, -1));
                    _isTreeDirty = true;
                }
            }
            else if constexpr (std::is_same_v<T, ModelHierarchySetSearchIntent>) {
                if (_state.searchQuery != arg.query) {
                    _state.searchQuery = arg.query;
                    _isModelsDirty = true;
                }
            }
            else if constexpr (std::is_same_v<T, ModelHierarchySetNodeSearchIntent>) {
                if (_state.nodeSearchQuery != arg.query) {
                    _state.nodeSearchQuery = arg.query;
                    _isTreeDirty = true;
                }
            }
            else if constexpr (std::is_same_v<T, ModelHierarchySetViewModeIntent>) {
                _state.viewMode = arg.mode;
            }
            else if constexpr (std::is_same_v<T, ModelHierarchySetThumbnailSizeIntent>) {
                _state.thumbnailSize = std::clamp(arg.size, 56.0f, 160.0f);
            }
            else if constexpr (std::is_same_v<T, ModelHierarchySetSortModeIntent>) {
                if (_state.sortMode != arg.mode) {
                    _state.sortMode = arg.mode;
                    _isModelsDirty = true;
                }
            }
            else if constexpr (std::is_same_v<T, ModelHierarchyResetNodeTransformIntent>) {
                if (_modelApi) {
                    if (arg.descriptorIndex < 0) {
                        _modelApi->ResetAllNodeTransforms(arg.modelId);
                    } else {
                        _modelApi->ResetNodeTransform(arg.modelId, arg.descriptorIndex);
                    }
                }
            }
            else if constexpr (std::is_same_v<T, ModelHierarchyRefreshIntent>) {
                _isModelsDirty = true;
                _isTreeDirty = true;
            }
        }, intent);
    }

    void ModelHierarchyViewModel::ExpandAllForSelectedModel() {
        if (!_modelApi || _state.selectedModelId == INVALID_MODEL_ID) return;
        const CpuModelData* cpuData = _modelApi->GetModelCpuData(_state.selectedModelId);
        if (!cpuData) return;

        _expandedNodes.insert(GetNodeKey(_state.selectedModelId, -1));
        for (size_t i = 0; i < cpuData->meshNodeDescriptors.size(); ++i) {
            _expandedNodes.insert(GetNodeKey(_state.selectedModelId, static_cast<int32_t>(i)));
        }
    }

    void ModelHierarchyViewModel::ExpandAncestorsOfDescriptor(uint32_t modelId, int32_t descriptorIndex) {
        if (!_modelApi || modelId == INVALID_MODEL_ID || descriptorIndex < 0) return;
        const CpuModelData* cpuData = _modelApi->GetModelCpuData(modelId);
        if (!cpuData || static_cast<size_t>(descriptorIndex) >= cpuData->meshNodeDescriptors.size()) return;

        // Always expand root
        _expandedNodes.insert(GetNodeKey(modelId, -1));

        // Map nodeIndex -> first descriptor index representing that transform node
        std::unordered_map<uint32_t, int32_t> nodeIdxToDesc;
        for (size_t i = 0; i < cpuData->meshNodeDescriptors.size(); ++i) {
            nodeIdxToDesc.try_emplace(cpuData->meshNodeDescriptors[i].nodeIndex, static_cast<int32_t>(i));
        }

        uint32_t currParent = cpuData->meshNodeDescriptors[descriptorIndex].parentNodeIndex;
        int guard = 0;
        while (currParent != UINT32_MAX && guard++ < 256) {
            auto it = nodeIdxToDesc.find(currParent);
            if (it == nodeIdxToDesc.end()) break;
            _expandedNodes.insert(GetNodeKey(modelId, it->second));
            const uint32_t nextParent = cpuData->meshNodeDescriptors[it->second].parentNodeIndex;
            if (nextParent == currParent) break;
            currParent = nextParent;
        }
    }

    void ModelHierarchyViewModel::RebuildModelList() {
        if (!_modelApi) return;

        _state.filteredModels.clear();
        const auto allModels = _modelApi->GetAllModels();
        _state.totalModels = static_cast<uint32_t>(allModels.size());

        const std::string searchLower = ToLowerStr(_state.searchQuery);

        for (const auto& mod : allModels) {
            if (!searchLower.empty()) {
                const std::string nameLower = ToLowerStr(mod.name);
                const std::string pathLower = ToLowerStr(mod.path);
                if (nameLower.find(searchLower) == std::string::npos &&
                    pathLower.find(searchLower) == std::string::npos) {
                    continue;
                }
            }

            ModelNode node;
            node.id = mod.id;
            node.name = mod.name;
            node.path = mod.path;
            node.meshCount = mod.meshCount;
            node.vertexCount = mod.vertexCount;
            node.triangleCount = mod.triangleCount;
            node.nodeCount = mod.nodeCount;
            node.gpuMemoryBytes = mod.gpuMemoryBytes;

            if (_previewApi) {
                if (_previewApi->GetPreviewUVs(PreviewResourceType::Model, mod.id, node.uv0, node.uv1)) {
                    node.hasPreview = true;
                } else {
                    node.hasPreview = false;
                    _previewApi->RequestPreview(PreviewResourceType::Model, mod.id);
                }
            }

            _state.filteredModels.push_back(std::move(node));
        }

        std::sort(_state.filteredModels.begin(), _state.filteredModels.end(),
            [mode = _state.sortMode](const ModelNode& a, const ModelNode& b) {
                switch (mode) {
                    case ModelSortMode::NameAsc:
                        return ToLowerStr(a.name) < ToLowerStr(b.name);
                    case ModelSortMode::NameDesc:
                        return ToLowerStr(a.name) > ToLowerStr(b.name);
                    case ModelSortMode::TrianglesDesc:
                        return (a.triangleCount != b.triangleCount)
                            ? (a.triangleCount > b.triangleCount)
                            : (ToLowerStr(a.name) < ToLowerStr(b.name));
                    case ModelSortMode::MeshesDesc:
                        return (a.meshCount != b.meshCount)
                            ? (a.meshCount > b.meshCount)
                            : (ToLowerStr(a.name) < ToLowerStr(b.name));
                    case ModelSortMode::MemoryDesc:
                        return (a.gpuMemoryBytes != b.gpuMemoryBytes)
                            ? (a.gpuMemoryBytes > b.gpuMemoryBytes)
                            : (ToLowerStr(a.name) < ToLowerStr(b.name));
                    case ModelSortMode::IdAsc:
                        return a.id < b.id;
                    case ModelSortMode::IdDesc:
                        return a.id > b.id;
                    default:
                        return a.id < b.id;
                }
            });
    }

    void ModelHierarchyViewModel::RebuildFlatList() {
        _state.flatNodes.clear();
        _state.totalModelNodes = 0;
        _state.totalMeshNodes = 0;

        if (!_modelApi || _state.selectedModelId == INVALID_MODEL_ID) return;

        if (const CpuModelData* cpuData = _modelApi->GetModelCpuData(_state.selectedModelId)) {
            _state.totalModelNodes = static_cast<uint32_t>(cpuData->meshNodeDescriptors.size());

            std::unordered_map<uint32_t, std::vector<uint32_t>> childMap;
            for (uint32_t i = 0; i < cpuData->meshNodeDescriptors.size(); ++i) {
                const auto& desc = cpuData->meshNodeDescriptors[i];
                childMap[desc.parentNodeIndex].push_back(i);
                if (desc.meshIndex != UINT32_MAX) {
                    ++_state.totalMeshNodes;
                }
            }

            std::string modelName = "Selected Model";
            const auto allModels = _modelApi->GetAllModels();
            for (const auto& mod : allModels) {
                if (mod.id == _state.selectedModelId) {
                    modelName = mod.name;
                    break;
                }
            }

            TraverseAndFlatten(_state.selectedModelId, -1, UINT32_MAX, 0, *cpuData, childMap, modelName);
        }
    }

    bool ModelHierarchyViewModel::TraverseAndFlatten(
        uint32_t modelId,
        int32_t descriptorIndex,
        uint32_t currentTransformIndex,
        int depth,
        const CpuModelData& cpuData,
        const std::unordered_map<uint32_t, std::vector<uint32_t>>& childMap,
        const std::string& nodeName)
    {
        const std::string filterLow = ToLowerStr(_state.nodeSearchQuery);
        const bool matchesSearch = filterLow.empty() ||
            (ToLowerStr(nodeName).find(filterLow) != std::string::npos);

        const bool hasChildren = childMap.contains(currentTransformIndex);
        const uint64_t key = GetNodeKey(modelId, descriptorIndex);
        const bool isExpanded = _expandedNodes.contains(key) || !filterLow.empty();

        const size_t flattenIndex = _state.flatNodes.size();

        ModelHierarchyNode node;
        node.modelId = modelId;
        node.descriptorIndex = descriptorIndex;
        node.name = nodeName;
        node.depth = depth;
        node.hasChildren = hasChildren;
        node.isExpanded = isExpanded;

        if (descriptorIndex == -1) {
            node.isRootModel = true;
            node.icon = SYN_ICON_CUBE;
            node.isMeshNode = false;
            node.vertexCount = cpuData.globalVertexCount;
            node.triangleCount = (cpuData.globalLod0IndexCount > 0 ? cpuData.globalLod0IndexCount : cpuData.globalIndexCount) / 3u;
        } else {
            const auto& desc = cpuData.meshNodeDescriptors[descriptorIndex];
            node.nodeIndex = desc.nodeIndex;
            node.meshIndex = desc.meshIndex;
            node.isMeshNode = (desc.meshIndex != UINT32_MAX);
            node.icon = node.isMeshNode ? SYN_ICON_DRAW_POLYGON : SYN_ICON_PROJECT_DIAGRAM;
            node.vertexCount = desc.vertexCount;
            node.triangleCount = desc.indexCount / 3u;
        }

        _state.flatNodes.push_back(std::move(node));

        bool anyChildMatches = false;
        if (isExpanded && hasChildren) {
            for (uint32_t childDescIdx : childMap.at(currentTransformIndex)) {
                const auto& childDesc = cpuData.meshNodeDescriptors[childDescIdx];
                std::string childName = childDesc.name.empty()
                    ? ("Node_" + std::to_string(childDescIdx))
                    : childDesc.name;

                if (TraverseAndFlatten(modelId, static_cast<int32_t>(childDescIdx), childDesc.nodeIndex, depth + 1, cpuData, childMap, childName)) {
                    anyChildMatches = true;
                }
            }
        }

        if (!filterLow.empty() && !matchesSearch && !anyChildMatches) {
            _state.flatNodes.resize(flattenIndex);
            return false;
        }

        return true;
    }
}
