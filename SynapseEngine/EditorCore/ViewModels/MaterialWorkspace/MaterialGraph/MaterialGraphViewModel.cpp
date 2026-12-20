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

#include "MaterialGraphViewModel.h"
#include <algorithm>
#include <unordered_map>

namespace Syn {

    MaterialGraphViewModel::MaterialGraphViewModel(IMaterialApi* materialApi, ITextureApi* textureApi, IPreviewApi* previewApi)
        : _materialApi(materialApi), _textureApi(textureApi), _previewApi(previewApi)
    {}

    void MaterialGraphViewModel::SyncWithEngine() {
        if (!_materialApi) return;

        RefreshTextureCatalogIfNeeded();

        const uint32_t currentSel = _materialApi->GetSelectedMaterial();
        const uint64_t currentVer = _materialApi->GetVersion();

        if (currentSel != _lastSelectedMaterial) {
            RebuildGraphForSelectedMaterial(currentSel);
            _lastSelectedMaterial = currentSel;
            _lastEngineVersion = currentVer;
            _suppressNextExternalRebuild = false;
        } else if (currentVer != _lastEngineVersion) {
            _lastEngineVersion = currentVer;
            if (_suppressNextExternalRebuild) {
                _suppressNextExternalRebuild = false;
            } else if (currentSel != INVALID_MATERIAL_ID) {
                SyncExternalMaterialChanges();
            }
        }

        if (_state.isMaterialSelected) {
            RefreshMaterialPreview();
        }
    }

    void MaterialGraphViewModel::Dispatch(const MaterialGraphIntent& intent) {
        std::visit([this](auto&& arg) {
            using T = std::decay_t<decltype(arg)>;

            if constexpr (std::is_same_v<T, CreateLinkIntent>) {
                HandleCreateLink(arg);
            }
            else if constexpr (std::is_same_v<T, DeleteLinkIntent>) {
                HandleDeleteLink(arg);
            }
            else if constexpr (std::is_same_v<T, BreakPinLinksIntent>) {
                HandleBreakPinLinks(arg.pinId);
            }
            else if constexpr (std::is_same_v<T, CreateTextureNodeIntent>) {
                if (!_state.isMaterialSelected) return;
                GraphNodeData node{};
                node.id = _state.nextId++;
                node.type = GraphNodeType::Texture;
                node.pendingPosition = arg.position;
                node.hasPendingPosition = true;
                PopulateTextureNodeAsset(node, arg.textureId);

                const GraphID outPinId = _state.nextId++;
                node.pins.push_back({ outPinId, node.id, GraphPinType::TextureOutput, GraphPinDataType::Texture, false });
                _state.nodes.push_back(std::move(node));

                if (arg.autoConnectPinId != 0) {
                    HandleCreateLink({ outPinId, arg.autoConnectPinId });
                }
            }
            else if constexpr (std::is_same_v<T, CreateColorNodeIntent>) {
                if (!_state.isMaterialSelected) return;
                GraphNodeData node{};
                node.id = _state.nextId++;
                node.type = GraphNodeType::Color;
                node.name = arg.label.empty() ? "Color" : arg.label;
                node.colorValue = arg.color;
                node.pendingPosition = arg.position;
                node.hasPendingPosition = true;

                const GraphID outPinId = _state.nextId++;
                node.pins.push_back({ outPinId, node.id, GraphPinType::ColorOutput, GraphPinDataType::Color, false });
                _state.nodes.push_back(std::move(node));

                if (arg.autoConnectPinId != 0) {
                    HandleCreateLink({ outPinId, arg.autoConnectPinId });
                }
            }
            else if constexpr (std::is_same_v<T, CreateScalarNodeIntent>) {
                if (!_state.isMaterialSelected) return;
                GraphNodeData node{};
                node.id = _state.nextId++;
                node.type = GraphNodeType::Scalar;
                node.name = arg.label.empty() ? "Scalar" : arg.label;
                node.scalarValue = arg.value;
                node.scalarMin = arg.minVal;
                node.scalarMax = arg.maxVal;
                node.pendingPosition = arg.position;
                node.hasPendingPosition = true;

                const GraphID outPinId = _state.nextId++;
                node.pins.push_back({ outPinId, node.id, GraphPinType::ScalarOutput, GraphPinDataType::Scalar, false });
                _state.nodes.push_back(std::move(node));

                if (arg.autoConnectPinId != 0) {
                    HandleCreateLink({ outPinId, arg.autoConnectPinId });
                }
            }
            else if constexpr (std::is_same_v<T, DeleteNodeIntent>) {
                HandleDeleteNode(arg.nodeId);
            }
            else if constexpr (std::is_same_v<T, SetTextureNodeAssetIntent>) {
                GraphNodeData* node = FindNodeMut(arg.nodeId);
                if (!node || node->type != GraphNodeType::Texture) return;
                PopulateTextureNodeAsset(*node, arg.textureId);
                PropagateNodeOutputToMaterial(*node);
            }
            else if constexpr (std::is_same_v<T, SetColorNodeValueIntent>) {
                GraphNodeData* node = FindNodeMut(arg.nodeId);
                if (!node || node->type != GraphNodeType::Color) return;
                node->colorValue = arg.color;
                PropagateNodeOutputToMaterial(*node);
            }
            else if constexpr (std::is_same_v<T, SetScalarNodeValueIntent>) {
                GraphNodeData* node = FindNodeMut(arg.nodeId);
                if (!node || node->type != GraphNodeType::Scalar) return;
                node->scalarValue = arg.value;
                PropagateNodeOutputToMaterial(*node);
            }
            else if constexpr (std::is_same_v<T, RequestAutoLayoutIntent>) {
                ApplyAutoLayout();
            }
            else if constexpr (std::is_same_v<T, RefreshMaterialGraphIntent>) {
                if (_state.isMaterialSelected) {
                    RebuildGraphForSelectedMaterial(_state.selectedMaterialId);
                }
            }
            else if constexpr (std::is_same_v<T, ClearPendingNodePositionsIntent>) {
                for (auto& node : _state.nodes) {
                    node.hasPendingPosition = false;
                }
            }
        }, intent);
    }

    bool MaterialGraphViewModel::CanCreateLink(GraphID pinAId, GraphID pinBId) const {
        if (pinAId == pinBId) return false;
        const GraphPinData* a = FindPin(pinAId);
        const GraphPinData* b = FindPin(pinBId);
        if (!a || !b) return false;
        if (a->parentNodeId == b->parentNodeId) return false;
        if (a->isInput == b->isInput) return false;
        return a->dataType == b->dataType;
    }

    bool MaterialGraphViewModel::IsPinConnected(GraphID pinId) const {
        for (const auto& link : _state.links) {
            if (link.startPinId == pinId || link.endPinId == pinId) {
                return true;
            }
        }
        return false;
    }

    const GraphPinData* MaterialGraphViewModel::FindPin(GraphID pinId) const {
        for (const auto& node : _state.nodes) {
            for (const auto& pin : node.pins) {
                if (pin.id == pinId) return &pin;
            }
        }
        return nullptr;
    }

    const GraphNodeData* MaterialGraphViewModel::FindNode(GraphID nodeId) const {
        for (const auto& node : _state.nodes) {
            if (node.id == nodeId) return &node;
        }
        return nullptr;
    }

    void MaterialGraphViewModel::RefreshTextureCatalogIfNeeded() {
        if (!_textureApi) return;
        const uint64_t currentTexVer = _textureApi->GetVersion();
        if (currentTexVer == _lastTextureVersion && !_state.availableTextures.empty()) return;
        _lastTextureVersion = currentTexVer;

        _state.availableTextures.clear();
        const auto all = _textureApi->GetAllTextures();
        _state.availableTextures.reserve(all.size());
        for (const auto& t : all) {
            _state.availableTextures.push_back({ t.id, t.name, t.handle });
        }
    }

    void MaterialGraphViewModel::RefreshMaterialPreview() {
        if (!_previewApi || !_state.isMaterialSelected) return;
        for (auto& node : _state.nodes) {
            if (node.type == GraphNodeType::Material) {
                const TextureHandle atlas = _previewApi->GetAtlasHandle();
                if (atlas != InvalidTextureHandle &&
                    _previewApi->GetPreviewUVs(PreviewResourceType::Material, _state.selectedMaterialId, node.uv0, node.uv1)) {
                    node.textureHandle = atlas;
                    node.hasPreview = true;
                } else {
                    _previewApi->RequestPreview(PreviewResourceType::Material, _state.selectedMaterialId);
                }
                break;
            }
        }
    }

    void MaterialGraphViewModel::RebuildGraphForSelectedMaterial(uint32_t materialId) {
        _state.nodes.clear();
        _state.links.clear();
        _state.nextId = 1;

        if (materialId == INVALID_MATERIAL_ID || !_materialApi) {
            _state.isMaterialSelected = false;
            _state.selectedMaterialId = INVALID_MATERIAL_ID;
            _state.selectedMaterialName.clear();
            return;
        }

        Material matData{};
        if (!_materialApi->GetMaterialData(materialId, matData)) {
            _state.isMaterialSelected = false;
            _state.selectedMaterialId = INVALID_MATERIAL_ID;
            return;
        }

        _state.isMaterialSelected = true;
        _state.selectedMaterialId = materialId;
        _state.selectedMaterialName = _materialApi->GetMaterialName(materialId);
        _state.materialData = matData;

        GraphNodeData matNode{};
        matNode.id = _state.nextId++;
        matNode.type = GraphNodeType::Material;
        matNode.engineResourceId = materialId;
        matNode.name = _state.selectedMaterialName;

        std::unordered_map<uint32_t, GraphID> texIdToOutPin;
        GraphID baseColorPinId = 0;
        GraphID emissiveColorPinId = 0;

        for (const auto& spec : MaterialPinRegistry::GetMaterialInputSpecs()) {
            const GraphID inputPinId = _state.nextId++;
            matNode.pins.push_back({ inputPinId, matNode.id, spec.pinType, spec.dataType, true });

            if (spec.pinType == GraphPinType::BaseColor) baseColorPinId = inputPinId;
            else if (spec.pinType == GraphPinType::EmissiveColor) emissiveColorPinId = inputPinId;

            if (spec.dataType == GraphPinDataType::Texture) {
                const uint32_t texId = MaterialPinRegistry::GetTextureSlot(matData, spec.pinType);
                if (texId == INVALID_TEXTURE_ID) continue;

                GraphID outPinId = 0;
                if (auto it = texIdToOutPin.find(texId); it != texIdToOutPin.end()) {
                    outPinId = it->second;
                } else {
                    GraphNodeData texNode{};
                    texNode.id = _state.nextId++;
                    texNode.type = GraphNodeType::Texture;
                    PopulateTextureNodeAsset(texNode, texId);

                    outPinId = _state.nextId++;
                    texNode.pins.push_back({ outPinId, texNode.id, GraphPinType::TextureOutput, GraphPinDataType::Texture, false });
                    _state.nodes.push_back(std::move(texNode));
                    texIdToOutPin.emplace(texId, outPinId);
                }

                _state.links.push_back({ _state.nextId++, outPinId, inputPinId, GraphPinDataType::Texture });
            }
        }

        // Spawn Base Color node connected by default for immediate color editing
        if (baseColorPinId != 0) {
            GraphNodeData colorNode{};
            colorNode.id = _state.nextId++;
            colorNode.type = GraphNodeType::Color;
            colorNode.name = "Base Color";
            colorNode.colorValue = matData.color;
            const GraphID outPinId = _state.nextId++;
            colorNode.pins.push_back({ outPinId, colorNode.id, GraphPinType::ColorOutput, GraphPinDataType::Color, false });
            _state.nodes.push_back(std::move(colorNode));
            _state.links.push_back({ _state.nextId++, outPinId, baseColorPinId, GraphPinDataType::Color });
        }

        // Spawn Emissive Color node automatically when emissive color is non-black
        if (emissiveColorPinId != 0 &&
            (matData.emissiveColor.r > 0.001f || matData.emissiveColor.g > 0.001f || matData.emissiveColor.b > 0.001f)) {
            GraphNodeData emissiveNode{};
            emissiveNode.id = _state.nextId++;
            emissiveNode.type = GraphNodeType::Color;
            emissiveNode.name = "Emissive Color";
            emissiveNode.colorValue = glm::vec4(matData.emissiveColor, 1.0f);
            const GraphID outPinId = _state.nextId++;
            emissiveNode.pins.push_back({ outPinId, emissiveNode.id, GraphPinType::ColorOutput, GraphPinDataType::Color, false });
            _state.nodes.push_back(std::move(emissiveNode));
            _state.links.push_back({ _state.nextId++, outPinId, emissiveColorPinId, GraphPinDataType::Color });
        }

        _state.nodes.push_back(std::move(matNode));
        RefreshMaterialPreview();
        ApplyAutoLayout();
    }

    void MaterialGraphViewModel::SyncExternalMaterialChanges() {
        if (!_materialApi || !_state.isMaterialSelected) return;

        Material matData{};
        if (!_materialApi->GetMaterialData(_state.selectedMaterialId, matData)) return;

        const bool texturesChanged = MaterialPinRegistry::HaveTextureSlotsChanged(matData, _state.materialData);
        _state.materialData = matData;

        if (texturesChanged) {
            RebuildGraphForSelectedMaterial(_state.selectedMaterialId);
            return;
        }

        // Sync connected Color & Scalar nodes smoothly without rebuilding layout
        for (const auto& link : _state.links) {
            const GraphPinData* startPin = FindPin(link.startPinId);
            const GraphPinData* endPin = FindPin(link.endPinId);
            if (!startPin || !endPin) continue;
            GraphNodeData* srcNode = FindNodeMut(startPin->parentNodeId);
            if (!srcNode) continue;

            if (srcNode->type == GraphNodeType::Color && MaterialPinRegistry::IsColorInput(endPin->type)) {
                srcNode->colorValue = MaterialPinRegistry::GetColorSlot(matData, endPin->type);
            } else if (srcNode->type == GraphNodeType::Scalar && MaterialPinRegistry::IsScalarInput(endPin->type)) {
                srcNode->scalarValue = MaterialPinRegistry::GetScalarSlot(matData, endPin->type);
            }
        }
    }

    void MaterialGraphViewModel::ApplyAutoLayout() {
        constexpr float kStartX = 40.0f;
        constexpr float kStartY = 24.0f;
        constexpr float kTexturePitchY = 276.0f;
        constexpr float kColorPitchY = 160.0f;
        constexpr float kScalarPitchY = 132.0f;

        int texCount = 0;
        int paramCount = 0;
        for (const auto& node : _state.nodes) {
            if (node.type == GraphNodeType::Texture) ++texCount;
            else if (node.type == GraphNodeType::Color || node.type == GraphNodeType::Scalar) ++paramCount;
        }

        const float paramX = (texCount > 0) ? 310.0f : kStartX;
        float masterX = kStartX;
        if (texCount > 0 && paramCount > 0) masterX = 590.0f;
        else if (texCount > 0 || paramCount > 0) masterX = 330.0f;

        float texY = kStartY;
        float paramY = kStartY;

        for (auto& node : _state.nodes) {
            if (node.type == GraphNodeType::Texture) {
                node.pendingPosition = glm::vec2(kStartX, texY);
                node.hasPendingPosition = true;
                texY += kTexturePitchY;
            } else if (node.type == GraphNodeType::Color || node.type == GraphNodeType::Scalar) {
                node.pendingPosition = glm::vec2(paramX, paramY);
                node.hasPendingPosition = true;
                paramY += (node.type == GraphNodeType::Color) ? kColorPitchY : kScalarPitchY;
            } else if (node.type == GraphNodeType::Material) {
                node.pendingPosition = glm::vec2(masterX, kStartY);
                node.hasPendingPosition = true;
            }
        }

        _state.layoutRevision++;
    }

    void MaterialGraphViewModel::HandleCreateLink(const CreateLinkIntent& intent) {
        if (!CanCreateLink(intent.startPinId, intent.endPinId)) return;

        const GraphPinData* pinA = FindPin(intent.startPinId);
        const GraphPinData* pinB = FindPin(intent.endPinId);
        if (!pinA || !pinB) return;

        // Normalize direction: startPin = Output (source), endPin = Input (target on Master Material)
        const GraphPinData* outPin = pinA->isInput ? pinB : pinA;
        const GraphPinData* inPin  = pinA->isInput ? pinA : pinB;

        // Single link per input pin: replace existing link on inPin
        std::erase_if(_state.links, [&](const GraphLinkData& l) {
            return l.endPinId == inPin->id;
        });

        _state.links.push_back({ _state.nextId++, outPin->id, inPin->id, inPin->dataType });

        if (GraphNodeData* srcNode = FindNodeMut(outPin->parentNodeId)) {
            if (srcNode->type == GraphNodeType::Scalar) {
                if (const MaterialPinSpec* spec = MaterialPinRegistry::FindSpec(inPin->type)) {
                    srcNode->scalarMin = spec->minValue;
                    srcNode->scalarMax = spec->maxValue;
                    srcNode->scalarValue = std::clamp(srcNode->scalarValue, srcNode->scalarMin, srcNode->scalarMax);
                    if (srcNode->name == "Scalar") {
                        srcNode->name = spec->displayName;
                    }
                }
            } else if (srcNode->type == GraphNodeType::Color && srcNode->name == "Color") {
                srcNode->name = MaterialPinRegistry::GetDisplayName(inPin->type);
            }
            ApplyLinkToMaterial(*srcNode, *inPin);
        }
    }

    void MaterialGraphViewModel::HandleDeleteLink(const DeleteLinkIntent& intent) {
        auto it = std::find_if(_state.links.begin(), _state.links.end(), [&](const GraphLinkData& l) {
            return l.id == intent.linkId;
        });
        if (it == _state.links.end()) return;

        const GraphID endPinId = it->endPinId;
        _state.links.erase(it);

        if (const GraphPinData* targetPin = FindPin(endPinId)) {
            ClearMaterialPin(targetPin->type);
        }
    }

    void MaterialGraphViewModel::HandleBreakPinLinks(GraphID pinId) {
        std::vector<GraphID> toDelete;
        for (const auto& link : _state.links) {
            if (link.startPinId == pinId || link.endPinId == pinId) {
                toDelete.push_back(link.id);
            }
        }
        for (GraphID lid : toDelete) {
            HandleDeleteLink({ lid });
        }
    }

    void MaterialGraphViewModel::HandleDeleteNode(GraphID nodeId) {
        const GraphNodeData* node = FindNode(nodeId);
        if (!node || node->type == GraphNodeType::Material) return;

        std::vector<GraphID> pinIds;
        pinIds.reserve(node->pins.size());
        for (const auto& p : node->pins) pinIds.push_back(p.id);
        for (GraphID pid : pinIds) {
            HandleBreakPinLinks(pid);
        }

        std::erase_if(_state.nodes, [&](const GraphNodeData& n) {
            return n.id == nodeId;
        });
    }

    void MaterialGraphViewModel::PopulateTextureNodeAsset(GraphNodeData& node, uint32_t textureId) const {
        node.engineResourceId = textureId;
        if (const auto* opt = FindTextureOption(textureId)) {
            node.name = opt->name;
            node.textureHandle = opt->handle;
            node.hasPreview = (opt->handle != InvalidTextureHandle);
        } else if (textureId != INVALID_TEXTURE_ID && _textureApi) {
            node.name = "Texture #" + std::to_string(textureId);
            node.textureHandle = _textureApi->GetTextureHandle(textureId);
            node.hasPreview = (node.textureHandle != InvalidTextureHandle);
        } else {
            node.name.clear();
            node.textureHandle = InvalidTextureHandle;
            node.hasPreview = false;
        }
    }

    void MaterialGraphViewModel::PropagateNodeOutputToMaterial(const GraphNodeData& node) {
        if (node.pins.empty()) return;
        const GraphID outPinId = node.pins[0].id;
        for (const auto& link : _state.links) {
            if (link.startPinId == outPinId) {
                if (const GraphPinData* targetPin = FindPin(link.endPinId)) {
                    ApplyLinkToMaterial(node, *targetPin);
                }
            }
        }
    }

    void MaterialGraphViewModel::ApplyLinkToMaterial(const GraphNodeData& sourceNode, const GraphPinData& targetPin) {
        if (!_materialApi || !_state.isMaterialSelected) return;

        bool changed = false;
        if (sourceNode.type == GraphNodeType::Texture && MaterialPinRegistry::IsTextureInput(targetPin.type)) {
            changed = MaterialPinRegistry::SetTextureSlot(_state.materialData, targetPin.type, sourceNode.engineResourceId);
        } else if (sourceNode.type == GraphNodeType::Color && MaterialPinRegistry::IsColorInput(targetPin.type)) {
            changed = MaterialPinRegistry::SetColorSlot(_state.materialData, targetPin.type, sourceNode.colorValue);
        } else if (sourceNode.type == GraphNodeType::Scalar && MaterialPinRegistry::IsScalarInput(targetPin.type)) {
            changed = MaterialPinRegistry::SetScalarSlot(_state.materialData, targetPin.type, sourceNode.scalarValue);
        }

        if (changed) {
            PushMaterialUpdate();
        }
    }

    void MaterialGraphViewModel::ClearMaterialPin(GraphPinType targetPinType) {
        if (!_materialApi || !_state.isMaterialSelected) return;
        if (MaterialPinRegistry::SetTextureSlot(_state.materialData, targetPinType, INVALID_TEXTURE_ID)) {
            PushMaterialUpdate();
        }
    }

    void MaterialGraphViewModel::PushMaterialUpdate() {
        if (!_materialApi || !_state.isMaterialSelected) return;
        _suppressNextExternalRebuild = true;
        _materialApi->UpdateMaterialData(_state.selectedMaterialId, _state.materialData);
    }

    GraphNodeData* MaterialGraphViewModel::FindNodeMut(GraphID nodeId) {
        for (auto& node : _state.nodes) {
            if (node.id == nodeId) return &node;
        }
        return nullptr;
    }

    const GraphTextureOption* MaterialGraphViewModel::FindTextureOption(uint32_t textureId) const {
        if (textureId == INVALID_TEXTURE_ID) return nullptr;
        for (const auto& opt : _state.availableTextures) {
            if (opt.id == textureId) return &opt;
        }
        return nullptr;
    }
}
