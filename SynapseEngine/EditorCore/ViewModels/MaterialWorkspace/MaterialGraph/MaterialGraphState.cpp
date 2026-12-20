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

#include "MaterialGraphState.h"
#include "EditorCore/Api/ITextureApi.h"
#include <array>

namespace Syn::MaterialPinRegistry {

    namespace {
        constexpr std::array<MaterialPinSpec, 24> kMaterialInputSpecs = {{
            // Texture Map Inputs
            { GraphPinType::Albedo,             GraphPinDataType::Texture, "Albedo",             0.0f, 1.0f,  false, &Material::albedoTexture,             nullptr },
            { GraphPinType::Normal,             GraphPinDataType::Texture, "Normal",             0.0f, 1.0f,  true,  &Material::normalTexture,             nullptr },
            { GraphPinType::MetallicRoughness,  GraphPinDataType::Texture, "Metallic Roughness", 0.0f, 1.0f,  false, &Material::metallicRoughnessTexture,  nullptr },
            { GraphPinType::Metalness,          GraphPinDataType::Texture, "Metalness",          0.0f, 1.0f,  false, &Material::metalnessTexture,          nullptr },
            { GraphPinType::Roughness,          GraphPinDataType::Texture, "Roughness",          0.0f, 1.0f,  false, &Material::roughnessTexture,          nullptr },
            { GraphPinType::AmbientOcclusion,   GraphPinDataType::Texture, "Ambient Occlusion",  0.0f, 1.0f,  false, &Material::ambientOcclusionTexture,   nullptr },
            { GraphPinType::Emissive,           GraphPinDataType::Texture, "Emissive",           0.0f, 1.0f,  false, &Material::emissiveTexture,           nullptr },
            { GraphPinType::Opacity,            GraphPinDataType::Texture, "Opacity",            0.0f, 1.0f,  false, &Material::opacityTexture,            nullptr },
            { GraphPinType::Clearcoat,          GraphPinDataType::Texture, "Clearcoat",          0.0f, 1.0f,  false, &Material::clearcoatTexture,          nullptr },
            { GraphPinType::ClearcoatRoughness, GraphPinDataType::Texture, "CC Roughness",       0.0f, 1.0f,  false, &Material::clearcoatRoughnessTexture, nullptr },
            { GraphPinType::ClearcoatNormal,    GraphPinDataType::Texture, "CC Normal",          0.0f, 1.0f,  true,  &Material::clearcoatNormalTexture,    nullptr },
            { GraphPinType::Specular,           GraphPinDataType::Texture, "Specular",           0.0f, 1.0f,  false, &Material::specularTexture,           nullptr },
            { GraphPinType::SpecularColor,      GraphPinDataType::Texture, "Specular Color",     0.0f, 1.0f,  false, &Material::specularColorTexture,      nullptr },

            // Color Parameter Inputs
            { GraphPinType::BaseColor,          GraphPinDataType::Color,   "Base Color",         0.0f, 1.0f,  false, nullptr, nullptr },
            { GraphPinType::EmissiveColor,      GraphPinDataType::Color,   "Emissive Color",     0.0f, 1.0f,  false, nullptr, nullptr },
            { GraphPinType::SpecularColorValue, GraphPinDataType::Color,   "Specular Color",     0.0f, 1.0f,  false, nullptr, nullptr },

            // Scalar Parameter Inputs
            { GraphPinType::MetalnessValue,          GraphPinDataType::Scalar, "Metalness",         0.0f, 1.0f,  false, nullptr, &Material::metalness },
            { GraphPinType::RoughnessValue,          GraphPinDataType::Scalar, "Roughness",         0.0f, 1.0f,  false, nullptr, &Material::roughness },
            { GraphPinType::AoStrength,              GraphPinDataType::Scalar, "AO Strength",       0.0f, 1.0f,  false, nullptr, &Material::aoStrength },
            { GraphPinType::EmissiveIntensity,       GraphPinDataType::Scalar, "Emissive Intensity",0.0f, 20.0f, false, nullptr, &Material::emissiveIntensity },
            { GraphPinType::ClearcoatValue,          GraphPinDataType::Scalar, "Clearcoat",         0.0f, 1.0f,  false, nullptr, &Material::clearcoatFactor },
            { GraphPinType::ClearcoatRoughnessValue, GraphPinDataType::Scalar, "CC Roughness",      0.0f, 1.0f,  false, nullptr, &Material::clearcoatRoughness },
            { GraphPinType::SpecularFactor,          GraphPinDataType::Scalar, "Specular Factor",   0.0f, 1.0f,  false, nullptr, &Material::specularFactor },
            { GraphPinType::IorValue,                GraphPinDataType::Scalar, "IOR",               1.0f, 3.0f,  false, nullptr, &Material::ior }
        }};
    }

    std::span<const MaterialPinSpec> GetMaterialInputSpecs() {
        return kMaterialInputSpecs;
    }

    const MaterialPinSpec* FindSpec(GraphPinType type) {
        for (const auto& spec : kMaterialInputSpecs) {
            if (spec.pinType == type) return &spec;
        }
        return nullptr;
    }

    const char* GetDisplayName(GraphPinType type) {
        if (const MaterialPinSpec* spec = FindSpec(type)) {
            return spec->displayName;
        }
        switch (type) {
            case GraphPinType::TextureOutput: return "RGBA";
            case GraphPinType::ColorOutput:   return "Color";
            case GraphPinType::ScalarOutput:  return "Value";
            default:                          return "Pin";
        }
    }

    GraphPinDataType GetDataType(GraphPinType type) {
        if (const MaterialPinSpec* spec = FindSpec(type)) {
            return spec->dataType;
        }
        if (type == GraphPinType::ColorOutput) return GraphPinDataType::Color;
        if (type == GraphPinType::ScalarOutput) return GraphPinDataType::Scalar;
        return GraphPinDataType::Texture;
    }

    bool IsTextureInput(GraphPinType type) {
        const MaterialPinSpec* spec = FindSpec(type);
        return spec && spec->dataType == GraphPinDataType::Texture;
    }

    bool IsColorInput(GraphPinType type) {
        const MaterialPinSpec* spec = FindSpec(type);
        return spec && spec->dataType == GraphPinDataType::Color;
    }

    bool IsScalarInput(GraphPinType type) {
        const MaterialPinSpec* spec = FindSpec(type);
        return spec && spec->dataType == GraphPinDataType::Scalar;
    }

    uint32_t GetTextureSlot(const Material& mat, GraphPinType type) {
        const MaterialPinSpec* spec = FindSpec(type);
        if (spec && spec->textureMember) {
            return mat.*(spec->textureMember);
        }
        return INVALID_TEXTURE_ID;
    }

    bool SetTextureSlot(Material& mat, GraphPinType type, uint32_t textureId) {
        const MaterialPinSpec* spec = FindSpec(type);
        if (spec && spec->textureMember) {
            mat.*(spec->textureMember) = textureId;
            return true;
        }
        return false;
    }

    bool HaveTextureSlotsChanged(const Material& a, const Material& b) {
        for (const auto& spec : kMaterialInputSpecs) {
            if (spec.textureMember && (a.*(spec.textureMember) != b.*(spec.textureMember))) {
                return true;
            }
        }
        return false;
    }

    glm::vec4 GetColorSlot(const Material& mat, GraphPinType type) {
        switch (type) {
            case GraphPinType::BaseColor:          return mat.color;
            case GraphPinType::EmissiveColor:      return glm::vec4(mat.emissiveColor, 1.0f);
            case GraphPinType::SpecularColorValue: return glm::vec4(mat.specularColor, 1.0f);
            default:                               return glm::vec4(1.0f);
        }
    }

    bool SetColorSlot(Material& mat, GraphPinType type, const glm::vec4& color) {
        switch (type) {
            case GraphPinType::BaseColor:          mat.color = color; return true;
            case GraphPinType::EmissiveColor:      mat.emissiveColor = glm::vec3(color); return true;
            case GraphPinType::SpecularColorValue: mat.specularColor = glm::vec3(color); return true;
            default:                               return false;
        }
    }

    float GetScalarSlot(const Material& mat, GraphPinType type) {
        const MaterialPinSpec* spec = FindSpec(type);
        if (spec && spec->scalarMember) {
            return mat.*(spec->scalarMember);
        }
        return 0.0f;
    }

    bool SetScalarSlot(Material& mat, GraphPinType type, float value) {
        const MaterialPinSpec* spec = FindSpec(type);
        if (spec && spec->scalarMember) {
            mat.*(spec->scalarMember) = value;
            return true;
        }
        return false;
    }

}
