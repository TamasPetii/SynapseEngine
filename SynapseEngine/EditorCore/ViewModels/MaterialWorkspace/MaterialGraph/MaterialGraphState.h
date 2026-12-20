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
#include "Engine/Material/Material.h"

namespace Syn {

    using GraphID = uint64_t;

    enum class GraphNodeType : uint8_t {
        Material = 0,
        Texture,
        Color,
        Scalar
    };

    enum class GraphPinDataType : uint8_t {
        Texture = 0,
        Color,
        Scalar
    };

    enum class GraphPinType : uint32_t {
        // Texture input pins (values 0..12 match MaterialApiImpl)
        Albedo = 0,
        Normal = 1,
        Metalness = 2,
        Roughness = 3,
        MetallicRoughness = 4,
        Emissive = 5,
        AmbientOcclusion = 6,
        Clearcoat = 7,
        ClearcoatRoughness = 8,
        ClearcoatNormal = 9,
        Specular = 10,
        SpecularColor = 11,
        Opacity = 12,

        // Color value input pins on Master Material
        BaseColor = 20,
        EmissiveColor = 21,
        SpecularColorValue = 22,

        // Scalar value input pins on Master Material
        MetalnessValue = 30,
        RoughnessValue = 31,
        AoStrength = 32,
        EmissiveIntensity = 33,
        ClearcoatValue = 34,
        ClearcoatRoughnessValue = 35,
        SpecularFactor = 36,
        IorValue = 37,

        // Source node output pins
        TextureOutput = 99,
        ColorOutput = 100,
        ScalarOutput = 101
    };

    struct GraphTextureOption {
        uint32_t id = 0xFFFFFFFF;
        std::string name;
        TextureHandle handle = InvalidTextureHandle;
    };

    struct GraphPinData {
        GraphID id = 0;
        GraphID parentNodeId = 0;
        GraphPinType type = GraphPinType::Albedo;
        GraphPinDataType dataType = GraphPinDataType::Texture;
        bool isInput = true;
    };

    struct GraphNodeData {
        GraphID id = 0;
        GraphNodeType type = GraphNodeType::Material;
        uint32_t engineResourceId = 0xFFFFFFFF;
        std::string name;
        std::vector<GraphPinData> pins;

        TextureHandle textureHandle = InvalidTextureHandle;
        glm::vec2 uv0{ 0.0f, 0.0f };
        glm::vec2 uv1{ 1.0f, 1.0f };
        bool hasPreview = false;

        glm::vec4 colorValue{ 1.0f, 1.0f, 1.0f, 1.0f };
        float scalarValue = 0.0f;
        float scalarMin = 0.0f;
        float scalarMax = 1.0f;

        glm::vec2 pendingPosition{ 0.0f, 0.0f };
        bool hasPendingPosition = false;
    };

    struct GraphLinkData {
        GraphID id = 0;
        GraphID startPinId = 0;
        GraphID endPinId = 0;
        GraphPinDataType dataType = GraphPinDataType::Texture;
    };

    struct MaterialPinSpec {
        GraphPinType pinType = GraphPinType::Albedo;
        GraphPinDataType dataType = GraphPinDataType::Texture;
        const char* displayName = "";
        float minValue = 0.0f;
        float maxValue = 1.0f;
        bool isNormalMap = false;
        uint32_t Material::* textureMember = nullptr;
        float Material::* scalarMember = nullptr;
    };

    namespace MaterialPinRegistry {
        std::span<const MaterialPinSpec> GetMaterialInputSpecs();
        const MaterialPinSpec* FindSpec(GraphPinType type);
        const char* GetDisplayName(GraphPinType type);
        GraphPinDataType GetDataType(GraphPinType type);

        bool IsTextureInput(GraphPinType type);
        bool IsColorInput(GraphPinType type);
        bool IsScalarInput(GraphPinType type);

        uint32_t GetTextureSlot(const Material& mat, GraphPinType type);
        bool SetTextureSlot(Material& mat, GraphPinType type, uint32_t textureId);
        bool HaveTextureSlotsChanged(const Material& a, const Material& b);

        glm::vec4 GetColorSlot(const Material& mat, GraphPinType type);
        bool SetColorSlot(Material& mat, GraphPinType type, const glm::vec4& color);

        float GetScalarSlot(const Material& mat, GraphPinType type);
        bool SetScalarSlot(Material& mat, GraphPinType type, float value);
    }

    struct MaterialGraphState {
        bool isMaterialSelected = false;
        uint32_t selectedMaterialId = 0xFFFFFFFF;
        std::string selectedMaterialName;
        Material materialData;

        std::vector<GraphNodeData> nodes;
        std::vector<GraphLinkData> links;
        std::vector<GraphTextureOption> availableTextures;

        GraphID nextId = 1;
        uint64_t layoutRevision = 0;
    };
}
