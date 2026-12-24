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
#include <array>
#include <cstdint>
#include <string>
#include <vector>
#include "EditorCore/Types/TextureHandle.h"
#include "Engine/Material/Material.h"

namespace Syn
{
    enum class MaterialTextureSlot : uint8_t {
        Albedo = 0,
        Normal,
        Metalness,
        Roughness,
        MetallicRoughness,
        Emissive,
        AmbientOcclusion,
        Opacity,
        Clearcoat,
        ClearcoatRoughness,
        ClearcoatNormal,
        Specular,
        SpecularColor,
        Count
    };

    struct TextureOption {
        uint32_t id = 0xFFFFFFFF;
        std::string name;
        TextureHandle handle = InvalidTextureHandle;
    };

    struct SamplerOption {
        uint32_t id = 0xFFFFFFFF;
        std::string name;
    };

    struct TextureSlotDisplay {
        std::string textureName = "None";
        std::string samplerName = "Default";
        TextureHandle previewHandle = InvalidTextureHandle;
    };

    struct MaterialPropertiesState {
        bool hasSelection = false;
        uint32_t selectedMaterialId = 0xFFFFFFFF;
        std::string materialName;

        Material materialData;
        std::vector<TextureOption> availableTextures;
        std::vector<SamplerOption> availableSamplers;

        std::array<TextureSlotDisplay, static_cast<size_t>(MaterialTextureSlot::Count)> textureSlots;

        const TextureSlotDisplay& GetSlot(MaterialTextureSlot slot) const {
            return textureSlots[static_cast<size_t>(slot)];
        }
    };
}
