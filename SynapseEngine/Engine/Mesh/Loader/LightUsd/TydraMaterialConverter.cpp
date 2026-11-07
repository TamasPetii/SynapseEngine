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

#include "TydraMaterialConverter.h"
#include "TydraToRawConverter.h"
#include "Engine/Logger/SynLog.h"
#include "Engine/Image/SamplerNames.h"

#include <algorithm>
#include <bit>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <string>
#include <utility>

namespace Syn
{
    namespace
    {
        using TydraUVTexture = lightusd::tydra::UVTexture;

        constexpr float Epsilon = 1.0e-6f;

        uint32_t CanonicalFloatBits(float v) noexcept
        {
            return v == 0.0f ? 0u : std::bit_cast<uint32_t>(v);
        }

        std::string MapWrapMode(TydraUVTexture::WrapMode mode)
        {
            if (mode == TydraUVTexture::WrapMode::CLAMP_TO_EDGE || mode == TydraUVTexture::WrapMode::CLAMP_TO_BORDER) {
                return SamplerWrapModeNames::ClampEdge;
            }
            return SamplerWrapModeNames::Repeat;
        }

        std::string FormatHint(const std::string& assetIdentifier)
        {
            std::string ext = std::filesystem::path(assetIdentifier).extension().string();
            std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            if (!ext.empty() && ext.front() == '.') {
                ext.erase(ext.begin());
            }
            return ext == "jpeg" ? "jpg" : ext;
        }

        glm::vec3 ToVec3(const std::array<float, 3>& v)
        {
            return glm::vec3(v[0], v[1], v[2]);
        }
    }

    size_t TydraMaterialConverter::ColorKeyHash::operator()(const ColorKey& key) const noexcept
    {
        size_t seed = 0;
        for (uint32_t v : key) {
            seed ^= static_cast<size_t>(v) + 0x9e3779b97f4a7c15ULL + (seed << 6) + (seed >> 2);
        }
        return seed;
    }

    TydraMaterialConverter::TydraMaterialConverter(const lightusd::tydra::RenderScene& scene, std::vector<MaterialInfo>& outMaterials)
        : m_scene(scene)
        , m_materials(outMaterials)
        , m_namePrefix(std::filesystem::path(scene.usd_filename).filename().string() + ":")
    {}

    void TydraMaterialConverter::Convert()
    {
        m_materials.reserve(m_scene.materials.size() + 1);
        m_sceneToRaw.resize(m_scene.materials.size());

        size_t withoutShader = 0;
        for (size_t i = 0; i < m_scene.materials.size(); ++i) {
            const auto& src = m_scene.materials[i];
            if (!src.openPBRShader.has_value() && !src.surfaceShader.has_value()) {
                ++withoutShader;
            }
            m_sceneToRaw[i] = Push(ConvertMaterial(src, i), false);
        }

        // Typical for NVIDIA assets: MDL-only materials (OmniPBR) that Tydra cannot read.
        if (withoutShader > 0) {
            Warning("LightUSD: {} of {} materials have no UsdPreviewSurface/OpenPBR shader (MDL-only?), defaults used.",
                withoutShader, m_scene.materials.size());
        }
    }

    bool TydraMaterialConverter::HasSceneMaterial(int tydraMaterialId) const noexcept
    {
        return IsValidIndex(tydraMaterialId, m_sceneToRaw);
    }

    uint32_t TydraMaterialConverter::Resolve(int tydraMaterialId)
    {
        return HasSceneMaterial(tydraMaterialId) ? m_sceneToRaw[static_cast<size_t>(tydraMaterialId)] : GetDefault();
    }

    uint32_t TydraMaterialConverter::GetDefault()
    {
        if (!m_defaultIndex) {
            MaterialInfo mat{};
            mat.name = "USD_DefaultMaterial";
            m_defaultIndex = Push(std::move(mat), true);
        }
        return *m_defaultIndex;
    }

    uint32_t TydraMaterialConverter::GetOrCreateDisplay(const glm::vec4& color)
    {
        const ColorKey key{ CanonicalFloatBits(color.r), CanonicalFloatBits(color.g), CanonicalFloatBits(color.b), CanonicalFloatBits(color.a) };
        if (auto it = m_displayCache.find(key); it != m_displayCache.end()) {
            return it->second;
        }

        MaterialInfo mat = m_materials[GetDefault()];
        mat.name = "USD_DisplayColor_" + std::to_string(m_displayCache.size());
        mat.color = color;
        mat.isTransparent = color.a < 0.999f;

        const uint32_t index = Push(std::move(mat), true);
        m_displayCache.emplace(key, index);
        return index;
    }

    bool TydraMaterialConverter::IsFallback(uint32_t materialIndex) const noexcept
    {
        return materialIndex < m_isFallback.size() && m_isFallback[materialIndex];
    }

    void TydraMaterialConverter::MarkDoubleSided(uint32_t materialIndex)
    {
        if (materialIndex < m_materials.size()) {
            m_materials[materialIndex].doubleSided = true;
        }
    }

    uint32_t TydraMaterialConverter::Push(MaterialInfo&& mat, bool isFallback)
    {
        // The engine identifies materials by name, so it is bound to the file and kept unique.
        const std::string baseName = m_namePrefix + mat.name;
        std::string uniqueName = baseName;
        uint32_t& counter = m_nameCounters[baseName];
        while (!m_usedNames.insert(uniqueName).second) {
            uniqueName = baseName + "_" + std::to_string(++counter);
        }
        mat.name = std::move(uniqueName);

        const uint32_t index = static_cast<uint32_t>(m_materials.size());
        m_materials.push_back(std::move(mat));
        m_isFallback.push_back(isFallback);
        return index;
    }

    MaterialInfo TydraMaterialConverter::ConvertMaterial(const lightusd::tydra::RenderMaterial& src, size_t sceneIndex) const
    {
        MaterialInfo mat{};
        // The prim path is unique within the stage; short names ("material", "OmniPBR") are not.
        mat.name = !src.abs_path.empty() ? src.abs_path
            : (!src.name.empty() ? src.name : ("USD_Material_" + std::to_string(sceneIndex)));

        if (src.openPBRShader.has_value()) {
            ConvertOpenPBR(*src.openPBRShader, mat);
        }
        else if (src.surfaceShader.has_value()) {
            ConvertPreviewSurface(*src.surfaceShader, mat);
        }

        if (src.materialTag == lightusd::tydra::MaterialTag::Translucent) {
            mat.isTransparent = true;
        }
        else if (src.materialTag == lightusd::tydra::MaterialTag::Masked) {
            mat.isAlphaTested = true;
        }
        return mat;
    }

    // In USD a connected texture replaces the constant, while the engine multiplies them (glTF style),
    // so a textured input gets a neutral factor.
    void TydraMaterialConverter::ConvertOpenPBR(const lightusd::tydra::OpenPBRSurfaceShader& s, MaterialInfo& mat) const
    {
        const bool baseColor = FillTexture(s.base_color.texture_id, mat.albedo);
        const bool metalness = FillTexture(s.base_metalness.texture_id, mat.metalness);
        const bool roughness = FillTexture(s.specular_roughness.texture_id, mat.roughness);
        const bool opacity = FillTexture(s.opacity.texture_id, mat.opacity);
        const bool specular = FillTexture(s.specular_weight.texture_id, mat.specular);
        const bool specularColor = FillTexture(s.specular_color.texture_id, mat.specularColor);
        const bool coat = FillTexture(s.coat_weight.texture_id, mat.clearcoat);
        const bool coatRoughness = FillTexture(s.coat_roughness.texture_id, mat.clearcoatRoughness);
        const bool emission = FillTexture(s.emission_color.texture_id, mat.emissive);
        FillTexture(s.normal.texture_id, mat.normal);
        FillTexture(s.coat_normal.texture_id, mat.clearcoatNormal);
        ApplyUVTransform(s.base_color.texture_id, mat);

        mat.color = glm::vec4(baseColor ? glm::vec3(1.0f) : ToVec3(s.base_color.value), opacity ? 1.0f : s.opacity.value);
        mat.metallicFactor = metalness ? 1.0f : s.base_metalness.value;
        mat.roughnessFactor = roughness ? 1.0f : s.specular_roughness.value;
        mat.specularFactor = specular ? 1.0f : s.specular_weight.value;
        mat.specularColorFactor = specularColor ? glm::vec3(1.0f) : ToVec3(s.specular_color.value);
        mat.ior = s.specular_ior.value;
        mat.clearcoatFactor = coat ? 1.0f : s.coat_weight.value;
        mat.clearcoatRoughnessFactor = coatRoughness ? 1.0f : s.coat_roughness.value;
        mat.emissiveFactor = emission ? glm::vec3(1.0f) : ToVec3(s.emission_color.value);
        mat.emissiveIntensity = s.emission_luminance.value;
    }

    void TydraMaterialConverter::ConvertPreviewSurface(const lightusd::tydra::PreviewSurfaceShader& s, MaterialInfo& mat) const
    {
        const bool diffuse = FillTexture(s.diffuseColor.texture_id, mat.albedo);
        const bool emissive = FillTexture(s.emissiveColor.texture_id, mat.emissive);
        const bool metallic = FillTexture(s.metallic.texture_id, mat.metalness);
        const bool roughness = FillTexture(s.roughness.texture_id, mat.roughness);
        const bool occlusion = FillTexture(s.occlusion.texture_id, mat.ambientOcclusion);
        const bool opacity = FillTexture(s.opacity.texture_id, mat.opacity);
        const bool clearcoat = FillTexture(s.clearcoat.texture_id, mat.clearcoat);
        const bool clearcoatRoughness = FillTexture(s.clearcoatRoughness.texture_id, mat.clearcoatRoughness);
        const bool specularColor = FillTexture(s.specularColor.texture_id, mat.specularColor);
        FillTexture(s.normal.texture_id, mat.normal);
        ApplyUVTransform(s.diffuseColor.texture_id, mat);

        mat.color = glm::vec4(diffuse ? glm::vec3(1.0f) : ToVec3(s.diffuseColor.value), opacity ? 1.0f : s.opacity.value);
        mat.emissiveFactor = emissive ? glm::vec3(1.0f) : ToVec3(s.emissiveColor.value);
        mat.metallicFactor = metallic ? 1.0f : s.metallic.value;
        mat.roughnessFactor = roughness ? 1.0f : s.roughness.value;
        mat.aoStrength = occlusion ? 1.0f : s.occlusion.value;
        mat.clearcoatFactor = clearcoat ? 1.0f : s.clearcoat.value;
        mat.clearcoatRoughnessFactor = clearcoatRoughness ? 1.0f : s.clearcoatRoughness.value;
        mat.specularColorFactor = specularColor ? glm::vec3(1.0f) : ToVec3(s.specularColor.value);
        mat.ior = s.ior.value;
    }

    bool TydraMaterialConverter::FillTexture(int32_t textureId, TexturePayload& out) const
    {
        if (!IsValidIndex(textureId, m_scene.textures)) {
            return false;
        }

        const TydraUVTexture& texture = m_scene.textures[static_cast<size_t>(textureId)];
        out.wrapModeU = MapWrapMode(texture.wrapS);
        out.wrapModeV = MapWrapMode(texture.wrapT);
        out.wrapModeW = SamplerWrapModeNames::Repeat;

        if (!IsValidIndex(texture.texture_image_id, m_scene.images)) {
            return false;
        }

        const auto& image = m_scene.images[static_cast<size_t>(texture.texture_image_id)];
        out.path = image.asset_identifier;

        // Only USDZ textures carry bytes (still encoded); everything else is loaded by path.
        if (IsValidIndex(image.buffer_id, m_scene.buffers)) {
            const auto& buffer = m_scene.buffers[static_cast<size_t>(image.buffer_id)];
            out.embeddedData.assign(buffer.data.begin(), buffer.data.end());
            out.isUncompressed = false;
            out.formatHint = FormatHint(image.asset_identifier);
        }
        return !out.path.empty();
    }

    void TydraMaterialConverter::ApplyUVTransform(int32_t textureId, MaterialInfo& mat) const
    {
        if (!IsValidIndex(textureId, m_scene.textures)) {
            return;
        }

        const TydraUVTexture& tex = m_scene.textures[static_cast<size_t>(textureId)];
        if (!tex.has_transform2d) {
            return;
        }

        mat.uvScale = glm::vec2(tex.tx_scale[0], tex.tx_scale[1]);
        if (std::abs(tex.tx_rotation) > Epsilon || std::abs(tex.tx_translation[0]) > Epsilon || std::abs(tex.tx_translation[1]) > Epsilon) {
            Warning("LightUSD: texture '{}' uses UV rotation/translation, which MaterialInfo does not support.", tex.prim_name);
        }
    }
}
