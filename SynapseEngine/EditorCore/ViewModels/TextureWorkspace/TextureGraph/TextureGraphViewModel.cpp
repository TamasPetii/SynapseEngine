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

#include "TextureGraphViewModel.h"
#include <algorithm>

namespace Syn {

    TextureGraphViewModel::TextureGraphViewModel(ITextureApi* textureApi)
        : _textureApi(textureApi)
    {}

    void TextureGraphViewModel::SyncWithEngine() {
        if (!_textureApi) return;

        RefreshCatalogsIfNeeded();

        const uint32_t selectedId = _textureApi->GetSelectedTexture();
        if (selectedId != _lastSelectedId) {
            _lastSelectedId = selectedId;
            RebuildGraphForSelectedTexture(selectedId);
        }
    }

    void TextureGraphViewModel::Dispatch(const TextureGraphIntent& intent) {
        std::visit([this](auto&& arg) {
            using T = std::decay_t<decltype(arg)>;

            if constexpr (std::is_same_v<T, TexGraphCreateLinkIntent>) {
                HandleCreateLink(arg);
            }
            else if constexpr (std::is_same_v<T, TexGraphDeleteLinkIntent>) {
                HandleDeleteLink(arg);
            }
            else if constexpr (std::is_same_v<T, TexGraphBreakPinLinksIntent>) {
                HandleBreakPinLinks(arg.pinId);
            }
            else if constexpr (std::is_same_v<T, TexGraphCreateTextureNodeIntent>) {
                if (!_state.isTextureSelected) return;
                TextureGraphNodeData node{};
                node.id = _state.nextId++;
                node.type = TextureGraphNodeType::TextureSource;
                node.pendingPosition = arg.position;
                node.hasPendingPosition = true;
                PopulateTextureNode(node, arg.textureId);

                const TextureGraphID outPinId = _state.nextId++;
                node.pins.push_back({ outPinId, node.id, TextureGraphPinType::TextureOutput, TexturePinDataType::Texture, false });
                _state.nodes.push_back(std::move(node));

                if (arg.autoConnectPinId != 0) {
                    HandleCreateLink({ outPinId, arg.autoConnectPinId });
                }
            }
            else if constexpr (std::is_same_v<T, TexGraphCreateColorNodeIntent>) {
                if (!_state.isTextureSelected) return;
                TextureGraphNodeData node{};
                node.id = _state.nextId++;
                node.type = TextureGraphNodeType::ColorTint;
                node.name = arg.label.empty() ? "Color Tint" : arg.label;
                node.colorValue = arg.color;
                node.pendingPosition = arg.position;
                node.hasPendingPosition = true;

                const TextureGraphID outPinId = _state.nextId++;
                node.pins.push_back({ outPinId, node.id, TextureGraphPinType::ColorOutput, TexturePinDataType::Color, false });
                _state.nodes.push_back(std::move(node));

                if (arg.autoConnectPinId != 0) {
                    HandleCreateLink({ outPinId, arg.autoConnectPinId });
                }
            }
            else if constexpr (std::is_same_v<T, TexGraphCreateScalarNodeIntent>) {
                if (!_state.isTextureSelected) return;
                TextureGraphNodeData node{};
                node.id = _state.nextId++;
                node.type = TextureGraphNodeType::Scalar;
                node.name = arg.label.empty() ? "Scalar" : arg.label;
                node.scalarValue = arg.value;
                node.scalarMin = arg.minVal;
                node.scalarMax = arg.maxVal;
                node.pendingPosition = arg.position;
                node.hasPendingPosition = true;

                const TextureGraphID outPinId = _state.nextId++;
                node.pins.push_back({ outPinId, node.id, TextureGraphPinType::ScalarOutput, TexturePinDataType::Scalar, false });
                _state.nodes.push_back(std::move(node));

                if (arg.autoConnectPinId != 0) {
                    HandleCreateLink({ outPinId, arg.autoConnectPinId });
                }
            }
            else if constexpr (std::is_same_v<T, TexGraphCreateSamplerNodeIntent>) {
                if (!_state.isTextureSelected) return;
                TextureGraphNodeData node{};
                node.id = _state.nextId++;
                node.type = TextureGraphNodeType::Sampler;
                node.pendingPosition = arg.position;
                node.hasPendingPosition = true;

                uint32_t initSamplerId = arg.samplerId;
                if (initSamplerId == INVALID_SAMPLER_ID && !_state.availableSamplers.empty()) {
                    initSamplerId = _state.availableSamplers.front().id;
                }
                PopulateSamplerNode(node, initSamplerId);

                const TextureGraphID outPinId = _state.nextId++;
                node.pins.push_back({ outPinId, node.id, TextureGraphPinType::SamplerOutput, TexturePinDataType::Sampler, false });
                _state.nodes.push_back(std::move(node));

                if (arg.autoConnectPinId != 0) {
                    HandleCreateLink({ outPinId, arg.autoConnectPinId });
                }
            }
            else if constexpr (std::is_same_v<T, TexGraphDeleteNodeIntent>) {
                HandleDeleteNode(arg.nodeId);
            }
            else if constexpr (std::is_same_v<T, TexGraphSetTextureAssetIntent>) {
                TextureGraphNodeData* node = FindNodeMut(arg.nodeId);
                if (!node || node->type != TextureGraphNodeType::TextureSource) return;
                PopulateTextureNode(*node, arg.textureId);
                EvaluateOutputNode();
            }
            else if constexpr (std::is_same_v<T, TexGraphSetColorValueIntent>) {
                TextureGraphNodeData* node = FindNodeMut(arg.nodeId);
                if (!node || node->type != TextureGraphNodeType::ColorTint) return;
                node->colorValue = arg.color;
                EvaluateOutputNode();
            }
            else if constexpr (std::is_same_v<T, TexGraphSetScalarValueIntent>) {
                TextureGraphNodeData* node = FindNodeMut(arg.nodeId);
                if (!node || node->type != TextureGraphNodeType::Scalar) return;
                node->scalarValue = arg.value;
                EvaluateOutputNode();
            }
            else if constexpr (std::is_same_v<T, TexGraphSetSamplerIntent>) {
                TextureGraphNodeData* node = FindNodeMut(arg.nodeId);
                if (!node || node->type != TextureGraphNodeType::Sampler) return;
                PopulateSamplerNode(*node, arg.samplerId);
                EvaluateOutputNode();
            }
            else if constexpr (std::is_same_v<T, TexGraphSetChannelMaskIntent>) {
                _state.output.channelMask = arg.mask;
            }
            else if constexpr (std::is_same_v<T, TexGraphAutoLayoutIntent>) {
                ApplyAutoLayout();
            }
            else if constexpr (std::is_same_v<T, TexGraphRefreshIntent>) {
                if (_state.isTextureSelected) {
                    RebuildGraphForSelectedTexture(_state.selectedTextureId);
                }
            }
            else if constexpr (std::is_same_v<T, TexGraphClearPendingPositionsIntent>) {
                for (auto& node : _state.nodes) {
                    node.hasPendingPosition = false;
                }
            }
        }, intent);
    }

    bool TextureGraphViewModel::CanCreateLink(TextureGraphID pinAId, TextureGraphID pinBId) const {
        if (pinAId == pinBId) return false;
        const TextureGraphPinData* a = FindPin(pinAId);
        const TextureGraphPinData* b = FindPin(pinBId);
        if (!a || !b) return false;
        if (a->parentNodeId == b->parentNodeId) return false;
        if (a->isInput == b->isInput) return false;
        return a->dataType == b->dataType;
    }

    bool TextureGraphViewModel::IsPinConnected(TextureGraphID pinId) const {
        for (const auto& link : _state.links) {
            if (link.startPinId == pinId || link.endPinId == pinId) {
                return true;
            }
        }
        return false;
    }

    const TextureGraphPinData* TextureGraphViewModel::FindPin(TextureGraphID pinId) const {
        for (const auto& node : _state.nodes) {
            for (const auto& pin : node.pins) {
                if (pin.id == pinId) return &pin;
            }
        }
        return nullptr;
    }

    const TextureGraphNodeData* TextureGraphViewModel::FindNode(TextureGraphID nodeId) const {
        for (const auto& node : _state.nodes) {
            if (node.id == nodeId) return &node;
        }
        return nullptr;
    }

    void TextureGraphViewModel::RefreshCatalogsIfNeeded() {
        if (!_textureApi) return;
        const uint64_t currentVer = _textureApi->GetVersion();
        if (currentVer == _lastEngineVersion && !_state.availableTextures.empty()) return;
        _lastEngineVersion = currentVer;

        _state.availableTextures.clear();
        const auto allTex = _textureApi->GetAllTextures();
        _state.availableTextures.reserve(allTex.size());
        for (const auto& t : allTex) {
            _state.availableTextures.push_back({ t.id, t.name, t.handle, t.width, t.height });
        }

        _state.availableSamplers.clear();
        const auto allSamplers = _textureApi->GetAllSamplers();
        _state.availableSamplers.reserve(allSamplers.size());
        for (const auto& s : allSamplers) {
            _state.availableSamplers.push_back({ s.id, s.name });
        }
    }

    void TextureGraphViewModel::RebuildGraphForSelectedTexture(uint32_t textureId) {
        _state.nodes.clear();
        _state.links.clear();
        _state.nextId = 1;
        _state.output = TextureOutputEvaluation{};

        if (textureId == INVALID_TEXTURE_ID || !_textureApi) {
            _state.isTextureSelected = false;
            _state.selectedTextureId = INVALID_TEXTURE_ID;
            _state.selectedTextureName.clear();
            return;
        }

        TextureMetadata meta{};
        if (!_textureApi->GetTextureMetadata(textureId, meta)) {
            _state.isTextureSelected = false;
            _state.selectedTextureId = INVALID_TEXTURE_ID;
            return;
        }

        _state.isTextureSelected = true;
        _state.selectedTextureId = textureId;
        _state.selectedTextureName = meta.name;

        // 1. Build Master Texture Output node from data-driven pin registry
        TextureGraphNodeData outputNode{};
        outputNode.id = _state.nextId++;
        outputNode.type = TextureGraphNodeType::Output;
        outputNode.engineResourceId = textureId;
        outputNode.name = meta.name;

        TextureGraphID sourceInputPinId = 0;
        TextureGraphID samplerInputPinId = 0;

        for (const auto& spec : TexturePinRegistry::GetOutputInputSpecs()) {
            const TextureGraphID pinId = _state.nextId++;
            outputNode.pins.push_back({ pinId, outputNode.id, spec.pinType, spec.dataType, true });
            if (spec.pinType == TextureGraphPinType::SourceTexture) sourceInputPinId = pinId;
            else if (spec.pinType == TextureGraphPinType::SamplerInput) samplerInputPinId = pinId;
        }

        // 2. Spawn Texture Source node wired to Output::Source
        {
            TextureGraphNodeData srcNode{};
            srcNode.id = _state.nextId++;
            srcNode.type = TextureGraphNodeType::TextureSource;
            PopulateTextureNode(srcNode, textureId);

            const TextureGraphID outPinId = _state.nextId++;
            srcNode.pins.push_back({ outPinId, srcNode.id, TextureGraphPinType::TextureOutput, TexturePinDataType::Texture, false });
            _state.nodes.push_back(std::move(srcNode));
            if (sourceInputPinId != 0) {
                _state.links.push_back({ _state.nextId++, outPinId, sourceInputPinId, TexturePinDataType::Texture });
            }
        }

        // 3. Spawn Sampler node wired to Output::Sampler if samplers are registered
        if (samplerInputPinId != 0 && !_state.availableSamplers.empty()) {
            TextureGraphNodeData samplerNode{};
            samplerNode.id = _state.nextId++;
            samplerNode.type = TextureGraphNodeType::Sampler;
            PopulateSamplerNode(samplerNode, _state.availableSamplers.front().id);

            const TextureGraphID outPinId = _state.nextId++;
            samplerNode.pins.push_back({ outPinId, samplerNode.id, TextureGraphPinType::SamplerOutput, TexturePinDataType::Sampler, false });
            _state.nodes.push_back(std::move(samplerNode));
            _state.links.push_back({ _state.nextId++, outPinId, samplerInputPinId, TexturePinDataType::Sampler });
        }

        _state.nodes.push_back(std::move(outputNode));
        EvaluateOutputNode();
        ApplyAutoLayout();
    }

    void TextureGraphViewModel::EvaluateOutputNode() {
        const TextureChannelMask prevMask = _state.output.channelMask;
        _state.output = TextureOutputEvaluation{};
        _state.output.channelMask = prevMask;

        for (const auto& link : _state.links) {
            const TextureGraphPinData* startPin = FindPin(link.startPinId);
            const TextureGraphPinData* endPin = FindPin(link.endPinId);
            if (!startPin || !endPin) continue;

            const TextureGraphNodeData* srcNode = FindNode(startPin->parentNodeId);
            if (!srcNode) continue;

            switch (endPin->type) {
                case TextureGraphPinType::SourceTexture:
                    if (srcNode->type == TextureGraphNodeType::TextureSource) {
                        _state.output.sourceTextureId = srcNode->engineResourceId;
                        _state.output.previewHandle = srcNode->textureHandle;
                        _state.output.width = srcNode->width;
                        _state.output.height = srcNode->height;
                    }
                    break;
                case TextureGraphPinType::TintColor:
                    if (srcNode->type == TextureGraphNodeType::ColorTint) {
                        _state.output.tintColor = srcNode->colorValue;
                    }
                    break;
                case TextureGraphPinType::Exposure:
                    if (srcNode->type == TextureGraphNodeType::Scalar) {
                        _state.output.exposure = std::clamp(srcNode->scalarValue, 0.0f, 4.0f);
                    }
                    break;
                case TextureGraphPinType::UvScale:
                    if (srcNode->type == TextureGraphNodeType::Scalar) {
                        _state.output.uvScale = std::clamp(srcNode->scalarValue, 0.25f, 8.0f);
                    }
                    break;
                case TextureGraphPinType::SamplerInput:
                    if (srcNode->type == TextureGraphNodeType::Sampler) {
                        _state.output.samplerId = srcNode->samplerId;
                        _state.output.samplerName = srcNode->samplerName;
                    }
                    break;
                default:
                    break;
            }
        }
    }

    void TextureGraphViewModel::ApplyAutoLayout() {
        constexpr float kStartX = 40.0f;
        constexpr float kStartY = 24.0f;
        constexpr float kTexturePitchY = 276.0f;
        constexpr float kColorPitchY = 160.0f;
        constexpr float kScalarPitchY = 132.0f;
        constexpr float kSamplerPitchY = 128.0f;

        int texCount = 0;
        int paramCount = 0;
        for (const auto& node : _state.nodes) {
            if (node.type == TextureGraphNodeType::TextureSource) ++texCount;
            else if (node.type != TextureGraphNodeType::Output) ++paramCount;
        }

        const float paramX = (texCount > 0) ? 310.0f : kStartX;
        float outputX = kStartX;
        if (texCount > 0 && paramCount > 0) outputX = 590.0f;
        else if (texCount > 0 || paramCount > 0) outputX = 330.0f;

        float texY = kStartY;
        float paramY = kStartY;

        for (auto& node : _state.nodes) {
            if (node.type == TextureGraphNodeType::TextureSource) {
                node.pendingPosition = glm::vec2(kStartX, texY);
                node.hasPendingPosition = true;
                texY += kTexturePitchY;
            } else if (node.type == TextureGraphNodeType::Output) {
                node.pendingPosition = glm::vec2(outputX, kStartY);
                node.hasPendingPosition = true;
            } else {
                node.pendingPosition = glm::vec2(paramX, paramY);
                node.hasPendingPosition = true;
                if (node.type == TextureGraphNodeType::ColorTint) paramY += kColorPitchY;
                else if (node.type == TextureGraphNodeType::Scalar) paramY += kScalarPitchY;
                else paramY += kSamplerPitchY;
            }
        }

        _state.layoutRevision++;
    }

    void TextureGraphViewModel::HandleCreateLink(const TexGraphCreateLinkIntent& intent) {
        if (!CanCreateLink(intent.startPinId, intent.endPinId)) return;

        const TextureGraphPinData* pinA = FindPin(intent.startPinId);
        const TextureGraphPinData* pinB = FindPin(intent.endPinId);
        if (!pinA || !pinB) return;

        const TextureGraphPinData* outPin = pinA->isInput ? pinB : pinA;
        const TextureGraphPinData* inPin  = pinA->isInput ? pinA : pinB;

        // Replace existing link on single-input pin
        std::erase_if(_state.links, [&](const TextureGraphLinkData& l) {
            return l.endPinId == inPin->id;
        });

        _state.links.push_back({ _state.nextId++, outPin->id, inPin->id, inPin->dataType });

        if (TextureGraphNodeData* srcNode = FindNodeMut(outPin->parentNodeId)) {
            if (srcNode->type == TextureGraphNodeType::Scalar) {
                if (const TexturePinSpec* spec = TexturePinRegistry::FindSpec(inPin->type)) {
                    srcNode->scalarMin = spec->minValue;
                    srcNode->scalarMax = spec->maxValue;
                    srcNode->scalarValue = std::clamp(srcNode->scalarValue, srcNode->scalarMin, srcNode->scalarMax);
                    if (srcNode->name == "Scalar") {
                        srcNode->name = spec->displayName;
                    }
                }
            }
        }

        EvaluateOutputNode();
    }

    void TextureGraphViewModel::HandleDeleteLink(const TexGraphDeleteLinkIntent& intent) {
        auto it = std::find_if(_state.links.begin(), _state.links.end(), [&](const TextureGraphLinkData& l) {
            return l.id == intent.linkId;
        });
        if (it == _state.links.end()) return;
        _state.links.erase(it);
        EvaluateOutputNode();
    }

    void TextureGraphViewModel::HandleBreakPinLinks(TextureGraphID pinId) {
        const size_t before = _state.links.size();
        std::erase_if(_state.links, [&](const TextureGraphLinkData& l) {
            return l.startPinId == pinId || l.endPinId == pinId;
        });
        if (_state.links.size() != before) {
            EvaluateOutputNode();
        }
    }

    void TextureGraphViewModel::HandleDeleteNode(TextureGraphID nodeId) {
        const TextureGraphNodeData* node = FindNode(nodeId);
        if (!node || node->type == TextureGraphNodeType::Output) return;

        std::vector<TextureGraphID> pinIds;
        pinIds.reserve(node->pins.size());
        for (const auto& p : node->pins) pinIds.push_back(p.id);
        for (TextureGraphID pid : pinIds) {
            HandleBreakPinLinks(pid);
        }

        std::erase_if(_state.nodes, [&](const TextureGraphNodeData& n) {
            return n.id == nodeId;
        });
        EvaluateOutputNode();
    }

    void TextureGraphViewModel::PopulateTextureNode(TextureGraphNodeData& node, uint32_t textureId) const {
        node.engineResourceId = textureId;
        if (const auto* opt = FindTextureOption(textureId)) {
            node.name = opt->name;
            node.textureHandle = opt->handle;
            node.width = opt->width;
            node.height = opt->height;
        } else if (textureId != INVALID_TEXTURE_ID && _textureApi) {
            TextureMetadata meta{};
            if (_textureApi->GetTextureMetadata(textureId, meta)) {
                node.name = meta.name;
                node.width = meta.width;
                node.height = meta.height;
            } else {
                node.name = "Texture #" + std::to_string(textureId);
                node.width = 0;
                node.height = 0;
            }
            node.textureHandle = _textureApi->GetTextureHandle(textureId);
        } else {
            node.name.clear();
            node.textureHandle = InvalidTextureHandle;
            node.width = 0;
            node.height = 0;
        }
    }

    void TextureGraphViewModel::PopulateSamplerNode(TextureGraphNodeData& node, uint32_t samplerId) const {
        node.samplerId = samplerId;
        if (const auto* opt = FindSamplerOption(samplerId)) {
            node.samplerName = opt->name;
            node.name = "Sampler";
        } else {
            node.samplerName = "Default Sampler";
            node.name = "Sampler";
        }
    }

    TextureGraphNodeData* TextureGraphViewModel::FindNodeMut(TextureGraphID nodeId) {
        for (auto& node : _state.nodes) {
            if (node.id == nodeId) return &node;
        }
        return nullptr;
    }

    const TexGraphTextureOption* TextureGraphViewModel::FindTextureOption(uint32_t textureId) const {
        if (textureId == INVALID_TEXTURE_ID) return nullptr;
        for (const auto& opt : _state.availableTextures) {
            if (opt.id == textureId) return &opt;
        }
        return nullptr;
    }

    const TexGraphSamplerOption* TextureGraphViewModel::FindSamplerOption(uint32_t samplerId) const {
        if (samplerId == INVALID_SAMPLER_ID) return nullptr;
        for (const auto& opt : _state.availableSamplers) {
            if (opt.id == samplerId) return &opt;
        }
        return nullptr;
    }
}
