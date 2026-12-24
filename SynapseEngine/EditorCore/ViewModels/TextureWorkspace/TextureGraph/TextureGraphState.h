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
#include <span>
#include <string>
#include <vector>
#include <glm/glm.hpp>
#include "EditorCore/Types/TextureHandle.h"

namespace Syn {

    using TextureGraphID = uint64_t;

    enum class TextureGraphNodeType : uint8_t {
        Output = 0,
        TextureSource,
        ColorTint,
        Scalar,
        Sampler
    };

    enum class TexturePinDataType : uint8_t {
        Texture = 0,
        Color,
        Scalar,
        Sampler
    };

    enum class TextureGraphPinType : uint32_t {
        // Master Texture Output input pins
        SourceTexture = 0,
        TintColor     = 1,
        Exposure      = 2,
        UvScale       = 3,
        SamplerInput  = 4,

        // Source node output pins
        TextureOutput = 100,
        ColorOutput   = 101,
        ScalarOutput  = 102,
        SamplerOutput = 103
    };

    enum class TextureChannelMask : uint8_t {
        RGBA = 0,
        R,
        G,
        B,
        A
    };

    struct TexturePinSpec {
        TextureGraphPinType pinType = TextureGraphPinType::SourceTexture;
        TexturePinDataType dataType = TexturePinDataType::Texture;
        const char* displayName = "";
        float defaultValue = 1.0f;
        float minValue = 0.0f;
        float maxValue = 1.0f;
    };

    namespace TexturePinRegistry {
        std::span<const TexturePinSpec> GetOutputInputSpecs();
        const TexturePinSpec* FindSpec(TextureGraphPinType type);
        const char* GetDisplayName(TextureGraphPinType type);
        TexturePinDataType GetDataType(TextureGraphPinType type);
    }

    struct TexGraphTextureOption {
        uint32_t id = 0xFFFFFFFF;
        std::string name;
        TextureHandle handle = InvalidTextureHandle;
        uint32_t width = 0;
        uint32_t height = 0;
    };

    struct TexGraphSamplerOption {
        uint32_t id = 0xFFFFFFFF;
        std::string name;
    };

    struct TextureGraphPinData {
        TextureGraphID id = 0;
        TextureGraphID parentNodeId = 0;
        TextureGraphPinType type = TextureGraphPinType::SourceTexture;
        TexturePinDataType dataType = TexturePinDataType::Texture;
        bool isInput = true;
    };

    struct TextureGraphNodeData {
        TextureGraphID id = 0;
        TextureGraphNodeType type = TextureGraphNodeType::Output;
        uint32_t engineResourceId = 0xFFFFFFFF;
        std::string name;
        std::vector<TextureGraphPinData> pins;

        TextureHandle textureHandle = InvalidTextureHandle;
        uint32_t width = 0;
        uint32_t height = 0;

        glm::vec4 colorValue{ 1.0f, 1.0f, 1.0f, 1.0f };
        float scalarValue = 1.0f;
        float scalarMin = 0.0f;
        float scalarMax = 1.0f;

        uint32_t samplerId = 0xFFFFFFFF;
        std::string samplerName;

        glm::vec2 pendingPosition{ 0.0f, 0.0f };
        bool hasPendingPosition = false;
    };

    struct TextureGraphLinkData {
        TextureGraphID id = 0;
        TextureGraphID startPinId = 0;
        TextureGraphID endPinId = 0;
        TexturePinDataType dataType = TexturePinDataType::Texture;
    };

    struct TextureOutputEvaluation {
        uint32_t sourceTextureId = 0xFFFFFFFF;
        TextureHandle previewHandle = InvalidTextureHandle;
        uint32_t width = 0;
        uint32_t height = 0;
        glm::vec4 tintColor{ 1.0f, 1.0f, 1.0f, 1.0f };
        float exposure = 1.0f;
        float uvScale = 1.0f;
        uint32_t samplerId = 0xFFFFFFFF;
        std::string samplerName;
        TextureChannelMask channelMask = TextureChannelMask::RGBA;
    };

    struct TextureGraphState {
        bool isTextureSelected = false;
        uint32_t selectedTextureId = 0xFFFFFFFF;
        std::string selectedTextureName;

        std::vector<TextureGraphNodeData> nodes;
        std::vector<TextureGraphLinkData> links;
        std::vector<TexGraphTextureOption> availableTextures;
        std::vector<TexGraphSamplerOption> availableSamplers;

        TextureOutputEvaluation output;

        TextureGraphID nextId = 1;
        uint64_t layoutRevision = 0;
    };
}
