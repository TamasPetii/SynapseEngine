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

#include "Ktx2ImageLoader.h"
#include <ktx.h>
#include <algorithm>
#include "Engine/Logger/SynLog.h"

namespace Syn
{
    std::optional<RawImage> Ktx2ImageLoader::LoadFile(const std::filesystem::path& path) {
        ktxTexture2* texture = nullptr;
        KTX_error_code result = ktxTexture2_CreateFromNamedFile(path.string().c_str(), KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT, &texture);

        if (result != KTX_SUCCESS) {
            Error("Failed to load KTX2 file: {} - {}", path.string(), ktxErrorString(result));
            return std::nullopt;
        }

        auto rawImage = ProcessData(texture, path.string());
        ktxTexture_Destroy(ktxTexture(texture));
        return rawImage;
    }

    std::optional<RawImage> Ktx2ImageLoader::LoadMemory(const std::vector<uint8_t>& data) {
        ktxTexture2* texture = nullptr;
        KTX_error_code result = ktxTexture2_CreateFromMemory(data.data(), data.size(), KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT, &texture);

        if (result != KTX_SUCCESS) {
            Error("Ktx2ImageLoader failed to load KTX2 from memory - {}", ktxErrorString(result));
            return std::nullopt;
        }

        auto rawImage = ProcessData(texture, "MemoryBuffer");
        ktxTexture_Destroy(ktxTexture(texture));
        return rawImage;
    }

    std::optional<RawImage> Ktx2ImageLoader::ProcessData(ktxTexture2* texture, const std::string& debugName)
    {
        ktxTexture* base = ktxTexture(texture);

        if (base->numDimensions != 2 || base->numLayers != 1 || base->numFaces != 1) {
            Error("Only 2D textures with 1 layer are supported right now: {}", debugName);
            return std::nullopt;
        }

        if (ktxTexture2_NeedsTranscoding(texture)) {
            KTX_error_code result = ktxTexture2_TranscodeBasis(texture, KTX_TTF_BC7_RGBA, 0);
            if (result != KTX_SUCCESS) {
                Error("Failed to transcode KTX2 file: {} - {}", debugName, ktxErrorString(result));
                return std::nullopt;
            }
        }

        RawImage rawImage{};
        rawImage.width = base->baseWidth;
        rawImage.height = base->baseHeight;
        rawImage.depth = 1;
        rawImage.format = static_cast<VkFormat>(texture->vkFormat);
        rawImage.mipLevels = base->numLevels;
        rawImage.isCompressed = base->isCompressed;

        if (rawImage.format == VK_FORMAT_UNDEFINED) {
            Error("Unsupported KTX2 format for file: {}", debugName);
            return std::nullopt;
        }

        const ktx_uint8_t* data = ktxTexture_GetData(base);
        rawImage.pixels.assign(data, data + ktxTexture_GetDataSize(base));

        for (uint32_t level = 0; level < base->numLevels; ++level)
        {
            ktx_size_t offset = 0;
            ktxTexture_GetImageOffset(base, level, 0, 0, &offset);

            MipLevelInfo mipInfo{};
            mipInfo.width = std::max(1u, rawImage.width >> level);
            mipInfo.height = std::max(1u, rawImage.height >> level);
            mipInfo.size = static_cast<uint32_t>(ktxTexture_GetImageSize(base, level));
            mipInfo.offset = static_cast<uint32_t>(offset);

            rawImage.mipData.push_back(mipInfo);
        }

        return rawImage;
    }

    std::vector<std::string> Ktx2ImageLoader::GetSupportedExtensions() const
    {
        return { ".ktx2" };
    }
}
