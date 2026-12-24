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

#include "TexturePropertiesViewModel.h"
#include <format>

namespace Syn {
    TexturePropertiesViewModel::TexturePropertiesViewModel(ITextureApi* textureApi)
        : _textureApi(textureApi)
    {}

    void TexturePropertiesViewModel::SyncWithEngine() {
        if (!_textureApi) return;

        const uint32_t selectedId = _textureApi->GetSelectedTexture();
        const uint64_t version = _textureApi->GetVersion();

        if (selectedId == _lastSelectedId && version == _lastVersion) {
            return;
        }
        _lastSelectedId = selectedId;
        _lastVersion = version;

        if (selectedId == INVALID_TEXTURE_ID) {
            _state = TexturePropertiesState{};
            return;
        }

        TextureMetadata meta{};
        if (_textureApi->GetTextureMetadata(selectedId, meta)) {
            _state.hasSelection = true;
            _state.metadata = std::move(meta);
            _state.previewHandle = _textureApi->GetTextureHandle(selectedId);
            _state.formatName = DecodeVkFormatName(_state.metadata.format);
            _state.colorSpace = IsSrgbFormat(_state.metadata.format) ? "sRGB" : "Linear";
            _state.imageTypeName = DecodeImageTypeName(_state.metadata.imageType);
        } else {
            _state = TexturePropertiesState{};
        }
    }

    void TexturePropertiesViewModel::Dispatch(const TexturePropertiesIntent&) {}

    std::string TexturePropertiesViewModel::DecodeVkFormatName(uint32_t vkFormat) {
        switch (static_cast<VkFormat>(vkFormat)) {
            case VK_FORMAT_UNDEFINED:                return "UNDEFINED";
            case VK_FORMAT_R8_UNORM:                 return "R8_UNORM";
            case VK_FORMAT_R8_SRGB:                  return "R8_SRGB";
            case VK_FORMAT_R8G8_UNORM:               return "R8G8_UNORM";
            case VK_FORMAT_R8G8_SRGB:                return "R8G8_SRGB";
            case VK_FORMAT_R8G8B8_UNORM:             return "R8G8B8_UNORM";
            case VK_FORMAT_R8G8B8_SRGB:              return "R8G8B8_SRGB";
            case VK_FORMAT_R8G8B8A8_UNORM:           return "R8G8B8A8_UNORM";
            case VK_FORMAT_R8G8B8A8_SRGB:            return "R8G8B8A8_SRGB";
            case VK_FORMAT_B8G8R8A8_UNORM:           return "B8G8R8A8_UNORM";
            case VK_FORMAT_B8G8R8A8_SRGB:            return "B8G8R8A8_SRGB";
            case VK_FORMAT_R16_SFLOAT:               return "R16_SFLOAT";
            case VK_FORMAT_R16G16_SFLOAT:            return "R16G16_SFLOAT";
            case VK_FORMAT_R16G16B16A16_UNORM:       return "R16G16B16A16_UNORM";
            case VK_FORMAT_R16G16B16A16_SFLOAT:      return "R16G16B16A16_SFLOAT";
            case VK_FORMAT_R32_SFLOAT:               return "R32_SFLOAT";
            case VK_FORMAT_R32G32_SFLOAT:            return "R32G32_SFLOAT";
            case VK_FORMAT_R32G32B32_SFLOAT:         return "R32G32B32_SFLOAT";
            case VK_FORMAT_R32G32B32A32_SFLOAT:      return "R32G32B32A32_SFLOAT";
            case VK_FORMAT_B10G11R11_UFLOAT_PACK32:  return "B10G11R11_UFLOAT";
            case VK_FORMAT_E5B9G9R9_UFLOAT_PACK32:   return "E5B9G9R9_UFLOAT";
            case VK_FORMAT_BC1_RGB_UNORM_BLOCK:      return "BC1_RGB_UNORM";
            case VK_FORMAT_BC1_RGB_SRGB_BLOCK:       return "BC1_RGB_SRGB";
            case VK_FORMAT_BC1_RGBA_UNORM_BLOCK:     return "BC1_RGBA_UNORM";
            case VK_FORMAT_BC1_RGBA_SRGB_BLOCK:      return "BC1_RGBA_SRGB";
            case VK_FORMAT_BC2_UNORM_BLOCK:          return "BC2_UNORM";
            case VK_FORMAT_BC2_SRGB_BLOCK:           return "BC2_SRGB";
            case VK_FORMAT_BC3_UNORM_BLOCK:          return "BC3_UNORM";
            case VK_FORMAT_BC3_SRGB_BLOCK:           return "BC3_SRGB";
            case VK_FORMAT_BC4_UNORM_BLOCK:          return "BC4_UNORM";
            case VK_FORMAT_BC4_SNORM_BLOCK:          return "BC4_SNORM";
            case VK_FORMAT_BC5_UNORM_BLOCK:          return "BC5_UNORM";
            case VK_FORMAT_BC5_SNORM_BLOCK:          return "BC5_SNORM";
            case VK_FORMAT_BC6H_UFLOAT_BLOCK:        return "BC6H_UFLOAT";
            case VK_FORMAT_BC6H_SFLOAT_BLOCK:        return "BC6H_SFLOAT";
            case VK_FORMAT_BC7_UNORM_BLOCK:          return "BC7_UNORM";
            case VK_FORMAT_BC7_SRGB_BLOCK:           return "BC7_SRGB";
            case VK_FORMAT_ASTC_4x4_UNORM_BLOCK:     return "ASTC_4x4_UNORM";
            case VK_FORMAT_ASTC_4x4_SRGB_BLOCK:      return "ASTC_4x4_SRGB";
            default:                                 return std::format("VkFormat({})", vkFormat);
        }
    }

    bool TexturePropertiesViewModel::IsSrgbFormat(uint32_t vkFormat) {
        switch (static_cast<VkFormat>(vkFormat)) {
            case VK_FORMAT_R8_SRGB:
            case VK_FORMAT_R8G8_SRGB:
            case VK_FORMAT_R8G8B8_SRGB:
            case VK_FORMAT_R8G8B8A8_SRGB:
            case VK_FORMAT_B8G8R8A8_SRGB:
            case VK_FORMAT_BC1_RGB_SRGB_BLOCK:
            case VK_FORMAT_BC1_RGBA_SRGB_BLOCK:
            case VK_FORMAT_BC2_SRGB_BLOCK:
            case VK_FORMAT_BC3_SRGB_BLOCK:
            case VK_FORMAT_BC7_SRGB_BLOCK:
            case VK_FORMAT_ASTC_4x4_SRGB_BLOCK:
                return true;
            default:
                return false;
        }
    }

    const char* TexturePropertiesViewModel::DecodeImageTypeName(uint32_t vkImageType) {
        switch (static_cast<VkImageType>(vkImageType)) {
            case VK_IMAGE_TYPE_1D: return "1D Texture";
            case VK_IMAGE_TYPE_2D: return "2D Texture";
            case VK_IMAGE_TYPE_3D: return "3D Volume";
            default:               return "2D Texture";
        }
    }
}
