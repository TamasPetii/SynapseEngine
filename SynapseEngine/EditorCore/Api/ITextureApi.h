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
#include <string>
#include <vector>
#include "IApi.h"
#include "Engine/Image/Data/Cpu/CpuTextureData.h"
#include "EditorCore/Types/TextureHandle.h"

namespace Syn {
    constexpr uint32_t INVALID_TEXTURE_ID = 0xFFFFFFFF;
    constexpr uint32_t INVALID_SAMPLER_ID = 0xFFFFFFFF;

    struct TextureItemData {
        uint32_t id = INVALID_TEXTURE_ID;
        std::string name;
        std::string path;
        TextureHandle handle = InvalidTextureHandle;
        uint32_t width = 0;
        uint32_t height = 0;
        uint32_t mipLevels = 1;
        uint32_t format = 0;
        uint64_t gpuMemoryBytes = 0;
        bool isCompressed = false;
    };

    struct TextureMetadata {
        uint32_t id = INVALID_TEXTURE_ID;
        std::string name;
        std::string path;
        uint32_t width = 0;
        uint32_t height = 0;
        uint32_t depth = 1;
        uint32_t mipLevels = 1;
        uint32_t arrayLayers = 1;
        uint32_t format = 0;
        uint32_t imageType = 1;
        uint32_t samples = 1;
        uint64_t gpuMemoryBytes = 0;
        bool isCompressed = false;
        bool autoCache = false;
    };

    struct SamplerItemData {
        uint32_t id;
        std::string name;
    };

    class ITextureApi : public IApi {
    public:
        virtual ~ITextureApi() = default;

        virtual std::vector<TextureItemData> GetAllTextures() = 0;
        virtual std::vector<SamplerItemData> GetAllSamplers() const = 0;

        virtual uint32_t GetSelectedTexture() const = 0;
        virtual void SetSelectedTexture(uint32_t id) = 0;
        virtual bool GetTextureData(uint32_t id, CpuTextureData& outData) const = 0;
        virtual bool GetTextureMetadata(uint32_t id, TextureMetadata& outMeta) const = 0;
        virtual uint64_t GetVersion() const = 0;
        virtual TextureHandle GetTextureHandle(uint32_t id) = 0;
    };
}