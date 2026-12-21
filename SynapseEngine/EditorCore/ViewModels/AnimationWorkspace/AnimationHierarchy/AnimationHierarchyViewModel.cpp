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

#include "AnimationHierarchyViewModel.h"
#include "Editor/Manager/EditorIcons.h"
#include <algorithm>
#include <cctype>

namespace Syn
{
    namespace {
        std::string ToLowerStr(std::string_view input) {
            std::string out(input);
            std::transform(out.begin(), out.end(), out.begin(),
                [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return out;
        }
    }

    AnimationHierarchyViewModel::AnimationHierarchyViewModel(IAnimationApi* animationApi, IModelApi* modelApi, IPreviewApi* previewApi)
        : _animationApi(animationApi), _modelApi(modelApi), _previewApi(previewApi)
    {}

    uint64_t AnimationHierarchyViewModel::GetNodeKey(uint32_t animationId, int32_t descriptorIndex) const {
        return (static_cast<uint64_t>(animationId) << 32) | static_cast<uint32_t>(descriptorIndex);
    }

    void AnimationHierarchyViewModel::SyncWithEngine() {
        if (!_animationApi) return;

        const uint64_t currentVersion = _animationApi->GetVersion() ^ (_animationApi->GetEditVersion() * 2654435761ULL);
        const uint32_t currentSelection = _animationApi->GetSelected();
        const int32_t currentNodeSelection = _animationApi->GetSelectedNode();

        if (currentVersion != _lastEngineVersion) {
            _lastEngineVersion = currentVersion;
            _isAnimationsDirty = true;
            _isTreeDirty = true;
        }

        if (_state.selectedAnimationId != currentSelection) {
            _state.selectedAnimationId = currentSelection;
            _state.selectedDescriptorIndex = currentNodeSelection;
            if (currentSelection != INVALID_ANIMATION_ID && _initializedAnimations.insert(currentSelection).second) {
                ExpandAllForSelectedAnimation();
            }
            _isTreeDirty = true;
        } else if (_state.selectedDescriptorIndex != currentNodeSelection) {
            _state.selectedDescriptorIndex = currentNodeSelection;
        }

        if (_isAnimationsDirty) {
            RebuildAnimationList();
            _isAnimationsDirty = false;
        }

        if (_isTreeDirty) {
            RebuildFlatList();
            _isTreeDirty = false;
        }

        if (_previewApi) {
            _state.atlasHandle = _previewApi->GetAtlasHandle();

            for (auto& item : _state.filteredAnimations) {
                if (!item.hasPreview) {
                    if (_previewApi->GetPreviewUVs(PreviewResourceType::Animation, item.id, item.uv0, item.uv1)) {
                        item.hasPreview = true;
                    }
                }
            }
        }
    }

    void AnimationHierarchyViewModel::Dispatch(const AnimationHierarchyIntent& intent) {
        std::visit([this](auto&& arg) {
            using T = std::decay_t<decltype(arg)>;

            if constexpr (std::is_same_v<T, AnimationHierarchySelectIntent>) {
                const bool animChanged = (_state.selectedAnimationId != arg.animationId);
                if (_animationApi) {
                    _animationApi->SetSelected(arg.animationId);
                    _animationApi->SetSelectedNode(arg.descriptorIndex);
                    if (animChanged && arg.animationId != INVALID_ANIMATION_ID) {
                        _animationApi->ApplyAnimationToPreviewObject(arg.animationId);
                    }
                }

                _state.selectedAnimationId = arg.animationId;
                _state.selectedDescriptorIndex = arg.descriptorIndex;

                if (animChanged) {
                    if (arg.animationId != INVALID_ANIMATION_ID && _initializedAnimations.insert(arg.animationId).second) {
                        ExpandAllForSelectedAnimation();
                    }
                    _isTreeDirty = true;
                }
            }
            else if constexpr (std::is_same_v<T, AnimationHierarchyToggleExpandIntent>) {
                const uint64_t key = GetNodeKey(arg.animationId, arg.descriptorIndex);
                if (arg.expand) _expandedNodes.insert(key);
                else _expandedNodes.erase(key);
                _isTreeDirty = true;
            }
            else if constexpr (std::is_same_v<T, AnimationHierarchyExpandAllNodesIntent>) {
                ExpandAllForSelectedAnimation();
                _isTreeDirty = true;
            }
            else if constexpr (std::is_same_v<T, AnimationHierarchyCollapseAllNodesIntent>) {
                if (_state.selectedAnimationId != INVALID_ANIMATION_ID) {
                    const uint32_t aId = _state.selectedAnimationId;
                    std::erase_if(_expandedNodes, [aId](uint64_t k) {
                        return static_cast<uint32_t>(k >> 32) == aId;
                    });
                    // Keep animation root expanded so top-level skeleton nodes stay visible
                    _expandedNodes.insert(GetNodeKey(aId, -1));
                    _isTreeDirty = true;
                }
            }
            else if constexpr (std::is_same_v<T, AnimationHierarchySetSearchIntent>) {
                if (_state.searchQuery != arg.query) {
                    _state.searchQuery = arg.query;
                    _isAnimationsDirty = true;
                }
            }
            else if constexpr (std::is_same_v<T, AnimationHierarchySetNodeSearchIntent>) {
                if (_state.nodeSearchQuery != arg.query) {
                    _state.nodeSearchQuery = arg.query;
                    _isTreeDirty = true;
                }
            }
            else if constexpr (std::is_same_v<T, AnimationHierarchySetViewModeIntent>) {
                _state.viewMode = arg.mode;
            }
            else if constexpr (std::is_same_v<T, AnimationHierarchySetThumbnailSizeIntent>) {
                _state.thumbnailSize = std::clamp(arg.size, 56.0f, 160.0f);
            }
            else if constexpr (std::is_same_v<T, AnimationHierarchySetSortModeIntent>) {
                if (_state.sortMode != arg.mode) {
                    _state.sortMode = arg.mode;
                    _isAnimationsDirty = true;
                }
            }
            else if constexpr (std::is_same_v<T, AnimationHierarchyRefreshIntent>) {
                _isAnimationsDirty = true;
                _isTreeDirty = true;
            }
        }, intent);
    }

    void AnimationHierarchyViewModel::ExpandAllForSelectedAnimation() {
        if (!_animationApi || _state.selectedAnimationId == INVALID_ANIMATION_ID) return;
        const CpuAnimationData* animData = _animationApi->GetAnimationCpuData(_state.selectedAnimationId);
        if (!animData) return;

        _expandedNodes.insert(GetNodeKey(_state.selectedAnimationId, -1));
        if (!animData->nodes.empty()) {
            for (size_t i = 0; i < animData->nodes.size(); ++i) {
                _expandedNodes.insert(GetNodeKey(_state.selectedAnimationId, static_cast<int32_t>(i)));
            }
        } else if (_modelApi) {
            if (const CpuModelData* cpuData = _modelApi->GetModelCpuData(animData->baseModelId)) {
                for (size_t i = 0; i < cpuData->meshNodeDescriptors.size(); ++i) {
                    _expandedNodes.insert(GetNodeKey(_state.selectedAnimationId, static_cast<int32_t>(i)));
                }
            }
        }
    }

    void AnimationHierarchyViewModel::RebuildAnimationList() {
        if (!_animationApi) return;

        _state.filteredAnimations.clear();
        const auto allAnims = _animationApi->GetAllAnimations();
        _state.totalAnimations = static_cast<uint32_t>(allAnims.size());

        const std::string searchLower = ToLowerStr(_state.searchQuery);

        for (const auto& anim : allAnims) {
            if (!searchLower.empty()) {
                const std::string nameLower = ToLowerStr(anim.name);
                const std::string pathLower = ToLowerStr(anim.path);
                if (nameLower.find(searchLower) == std::string::npos &&
                    pathLower.find(searchLower) == std::string::npos) {
                    continue;
                }
            }

            AnimationItem item;
            item.id = anim.id;
            item.name = anim.name;
            item.path = anim.path;
            item.baseModelId = anim.baseModelId;
            item.frameCount = anim.frameCount;
            item.nodeCount = anim.nodeCount;
            item.trackCount = anim.trackCount;
            item.durationInSeconds = anim.durationInSeconds;
            item.sampleRate = anim.sampleRate;
            item.gpuMemoryBytes = anim.gpuMemoryBytes;

            if (_previewApi) {
                if (_previewApi->GetPreviewUVs(PreviewResourceType::Animation, anim.id, item.uv0, item.uv1)) {
                    item.hasPreview = true;
                } else {
                    item.hasPreview = false;
                    _previewApi->RequestPreview(PreviewResourceType::Animation, anim.id);
                }
            }

            _state.filteredAnimations.push_back(std::move(item));
        }

        std::sort(_state.filteredAnimations.begin(), _state.filteredAnimations.end(),
            [mode = _state.sortMode](const AnimationItem& a, const AnimationItem& b) {
                switch (mode) {
                    case AnimationSortMode::NameAsc:
                        return ToLowerStr(a.name) < ToLowerStr(b.name);
                    case AnimationSortMode::NameDesc:
                        return ToLowerStr(a.name) > ToLowerStr(b.name);
                    case AnimationSortMode::DurationDesc:
                        return (a.durationInSeconds != b.durationInSeconds)
                            ? (a.durationInSeconds > b.durationInSeconds)
                            : (ToLowerStr(a.name) < ToLowerStr(b.name));
                    case AnimationSortMode::FramesDesc:
                        return (a.frameCount != b.frameCount)
                            ? (a.frameCount > b.frameCount)
                            : (ToLowerStr(a.name) < ToLowerStr(b.name));
                    case AnimationSortMode::BonesDesc:
                        return (a.trackCount != b.trackCount)
                            ? (a.trackCount > b.trackCount)
                            : (ToLowerStr(a.name) < ToLowerStr(b.name));
                    case AnimationSortMode::MemoryDesc:
                        return (a.gpuMemoryBytes != b.gpuMemoryBytes)
                            ? (a.gpuMemoryBytes > b.gpuMemoryBytes)
                            : (ToLowerStr(a.name) < ToLowerStr(b.name));
                    case AnimationSortMode::IdAsc:
                        return a.id < b.id;
                    case AnimationSortMode::IdDesc:
                        return a.id > b.id;
                    default:
                        return a.id < b.id;
                }
            });
    }

    void AnimationHierarchyViewModel::RebuildFlatList() {
        _state.flatNodes.clear();
        _state.totalSkeletonNodes = 0;
        _state.totalAnimatedBones = 0;
        _state.selectedFrameCount = 0;
        _state.selectedDurationSeconds = 0.0f;
        _state.selectedSampleRate = 0.0f;

        if (!_animationApi || _state.selectedAnimationId == INVALID_ANIMATION_ID) return;

        const CpuAnimationData* animData = _animationApi->GetAnimationCpuData(_state.selectedAnimationId);
        if (!animData) return;

        _state.selectedFrameCount = animData->descriptor.frameCount;
        _state.selectedDurationSeconds = animData->descriptor.durationInSeconds;
        _state.selectedSampleRate = animData->descriptor.sampleRate;

        std::string rootName = "Selected Animation";
        const auto allAnims = _animationApi->GetAllAnimations();
        for (const auto& a : allAnims) {
            if (a.id == _state.selectedAnimationId) {
                rootName = a.name;
                break;
            }
        }

        if (!animData->nodes.empty()) {
            _state.totalSkeletonNodes = static_cast<uint32_t>(animData->nodes.size());

            std::unordered_map<uint32_t, std::vector<uint32_t>> childMap;
            for (uint32_t i = 0; i < animData->nodes.size(); ++i) {
                const auto& n = animData->nodes[i];
                const uint32_t parentKey = (n.parentIndex < animData->nodes.size() && n.parentIndex != i)
                    ? n.parentIndex
                    : UINT32_MAX;
                childMap[parentKey].push_back(i);
                if (n.trackIndex != UINT32_MAX && n.trackIndex < animData->tracks.size()) {
                    ++_state.totalAnimatedBones;
                }
            }

            TraverseAnimationNodes(_state.selectedAnimationId, -1, 0, *animData, childMap, rootName);
        } else if (_modelApi) {
            const CpuModelData* cpuData = _modelApi->GetModelCpuData(animData->baseModelId);
            if (!cpuData) return;

            _state.totalSkeletonNodes = static_cast<uint32_t>(cpuData->meshNodeDescriptors.size());

            std::unordered_map<std::string, uint32_t> trackNameToIdx;
            for (uint32_t t = 0; t < animData->tracks.size(); ++t) {
                trackNameToIdx.try_emplace(animData->tracks[t].nodeName, t);
            }

            std::unordered_map<uint32_t, std::vector<uint32_t>> childMap;
            for (uint32_t i = 0; i < cpuData->meshNodeDescriptors.size(); ++i) {
                const auto& d = cpuData->meshNodeDescriptors[i];
                childMap[d.parentNodeIndex].push_back(i);
                if (trackNameToIdx.contains(d.name)) {
                    ++_state.totalAnimatedBones;
                }
            }

            TraverseModelFallbackNodes(_state.selectedAnimationId, -1, UINT32_MAX, 0, *cpuData, childMap, trackNameToIdx, *animData, rootName);
        }
    }

    bool AnimationHierarchyViewModel::TraverseAnimationNodes(
        uint32_t animationId,
        int32_t nodeIdx,
        int depth,
        const CpuAnimationData& animData,
        const std::unordered_map<uint32_t, std::vector<uint32_t>>& childMap,
        const std::string& nodeName)
    {
        const std::string filterLow = ToLowerStr(_state.nodeSearchQuery);
        const bool matchesSearch = filterLow.empty() ||
            (ToLowerStr(nodeName).find(filterLow) != std::string::npos);

        const uint32_t lookupKey = (nodeIdx < 0) ? UINT32_MAX : static_cast<uint32_t>(nodeIdx);
        const bool hasChildren = childMap.contains(lookupKey);
        const uint64_t key = GetNodeKey(animationId, nodeIdx);
        const bool isExpanded = _expandedNodes.contains(key) || !filterLow.empty();

        const size_t flattenIndex = _state.flatNodes.size();

        AnimationHierarchyNode node;
        node.animationId = animationId;
        node.descriptorIndex = nodeIdx;
        node.name = nodeName;
        node.depth = depth;
        node.hasChildren = hasChildren;
        node.isExpanded = isExpanded;

        if (nodeIdx < 0) {
            node.isRootAnimation = true;
            node.icon = SYN_ICON_FILM;
        } else {
            const auto& animNode = animData.nodes[nodeIdx];
            node.nodeIndex = static_cast<uint32_t>(nodeIdx);
            node.trackIndex = animNode.trackIndex;
            if (animNode.trackIndex != UINT32_MAX && animNode.trackIndex < animData.tracks.size()) {
                const auto& track = animData.tracks[animNode.trackIndex];
                node.isAnimatedNode = true;
                node.icon = SYN_ICON_BONE;
                node.positionKeyCount = static_cast<uint32_t>(track.positions.size());
                node.rotationKeyCount = static_cast<uint32_t>(track.rotations.size());
                node.scaleKeyCount = static_cast<uint32_t>(track.scales.size());
            } else {
                node.isAnimatedNode = false;
                node.icon = SYN_ICON_PROJECT_DIAGRAM;
            }
        }

        _state.flatNodes.push_back(std::move(node));

        bool anyChildMatches = false;
        if (isExpanded && hasChildren) {
            for (uint32_t childIdx : childMap.at(lookupKey)) {
                const auto& childAnimNode = animData.nodes[childIdx];
                std::string childName = childAnimNode.name.empty()
                    ? ("Node_" + std::to_string(childIdx))
                    : childAnimNode.name;

                if (TraverseAnimationNodes(animationId, static_cast<int32_t>(childIdx), depth + 1, animData, childMap, childName)) {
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

    bool AnimationHierarchyViewModel::TraverseModelFallbackNodes(
        uint32_t animationId,
        int32_t descriptorIndex,
        uint32_t currentTransformIndex,
        int depth,
        const CpuModelData& cpuData,
        const std::unordered_map<uint32_t, std::vector<uint32_t>>& childMap,
        const std::unordered_map<std::string, uint32_t>& trackNameToIdx,
        const CpuAnimationData& animData,
        const std::string& nodeName)
    {
        const std::string filterLow = ToLowerStr(_state.nodeSearchQuery);
        const bool matchesSearch = filterLow.empty() ||
            (ToLowerStr(nodeName).find(filterLow) != std::string::npos);

        const bool hasChildren = childMap.contains(currentTransformIndex);
        const uint64_t key = GetNodeKey(animationId, descriptorIndex);
        const bool isExpanded = _expandedNodes.contains(key) || !filterLow.empty();

        const size_t flattenIndex = _state.flatNodes.size();

        AnimationHierarchyNode node;
        node.animationId = animationId;
        node.descriptorIndex = descriptorIndex;
        node.name = nodeName;
        node.depth = depth;
        node.hasChildren = hasChildren;
        node.isExpanded = isExpanded;

        if (descriptorIndex < 0) {
            node.isRootAnimation = true;
            node.icon = SYN_ICON_FILM;
        } else {
            const auto& desc = cpuData.meshNodeDescriptors[descriptorIndex];
            node.nodeIndex = desc.nodeIndex;
            auto it = trackNameToIdx.find(desc.name);
            if (it != trackNameToIdx.end() && it->second < animData.tracks.size()) {
                const auto& track = animData.tracks[it->second];
                node.trackIndex = it->second;
                node.isAnimatedNode = true;
                node.icon = SYN_ICON_BONE;
                node.positionKeyCount = static_cast<uint32_t>(track.positions.size());
                node.rotationKeyCount = static_cast<uint32_t>(track.rotations.size());
                node.scaleKeyCount = static_cast<uint32_t>(track.scales.size());
            } else {
                node.isAnimatedNode = false;
                node.icon = SYN_ICON_PROJECT_DIAGRAM;
            }
        }

        _state.flatNodes.push_back(std::move(node));

        bool anyChildMatches = false;
        if (isExpanded && hasChildren) {
            for (uint32_t childDescIdx : childMap.at(currentTransformIndex)) {
                const auto& childDesc = cpuData.meshNodeDescriptors[childDescIdx];
                std::string childName = childDesc.name.empty()
                    ? ("Node_" + std::to_string(childDescIdx))
                    : childDesc.name;

                if (TraverseModelFallbackNodes(animationId, static_cast<int32_t>(childDescIdx), childDesc.nodeIndex, depth + 1, cpuData, childMap, trackNameToIdx, animData, childName)) {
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
