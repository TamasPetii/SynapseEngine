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
#include "../IMeshLoader.h"

#include <tydra/render-data.hh>
#include <glm/glm.hpp>

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace Syn
{
    class TydraMaterialConverter
    {
    public:
        TydraMaterialConverter(const lightusd::tydra::RenderScene& scene, std::vector<MaterialInfo>& outMaterials);

        void Convert();

        bool HasSceneMaterial(int tydraMaterialId) const noexcept;
        uint32_t Resolve(int tydraMaterialId);
        uint32_t GetDefault();
        uint32_t GetOrCreateDisplay(const glm::vec4& color);

        bool IsFallback(uint32_t materialIndex) const noexcept;
        void MarkDoubleSided(uint32_t materialIndex);
        const MaterialInfo& Get(uint32_t materialIndex) const { return m_materials[materialIndex]; }
    private:
        using ColorKey = std::array<uint32_t, 4>;

        struct ColorKeyHash
        {
            size_t operator()(const ColorKey& key) const noexcept;
        };

        MaterialInfo ConvertMaterial(const lightusd::tydra::RenderMaterial& src, size_t sceneIndex) const;
        void ConvertOpenPBR(const lightusd::tydra::OpenPBRSurfaceShader& shader, MaterialInfo& mat) const;
        void ConvertPreviewSurface(const lightusd::tydra::PreviewSurfaceShader& shader, MaterialInfo& mat) const;
        bool FillTexture(int32_t textureId, TexturePayload& out) const;
        void ApplyUVTransform(int32_t textureId, MaterialInfo& mat) const;
        uint32_t Push(MaterialInfo&& mat, bool isFallback);

        const lightusd::tydra::RenderScene& m_scene;
        std::vector<MaterialInfo>& m_materials;
        std::vector<uint32_t> m_sceneToRaw;
        std::vector<bool> m_isFallback;
        std::optional<uint32_t> m_defaultIndex;
        std::unordered_map<ColorKey, uint32_t, ColorKeyHash> m_displayCache;
        std::string m_namePrefix;
        std::unordered_set<std::string> m_usedNames;
        std::unordered_map<std::string, uint32_t> m_nameCounters;
    };
}
