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

#include "TextureApiImpl.h"
#include "Engine/Image/SamplerNames.h"
#include <filesystem>

namespace Syn {

    std::vector<TextureItemData> TextureApiImpl::GetAllTextures() {
        if (!_imageManager) return {};

        std::vector<TextureItemData> result;
        auto paths = _imageManager->GetResourcePaths();

        for (uint32_t i = 0; i < paths.size(); ++i) {
            if (_imageManager->GetEntryState(i) == ResourceState::Ready) {
                TextureItemData data;
                data.id = i;
                data.path = paths[i];

                std::filesystem::path p(paths[i]);
                data.name = p.filename().string();
                data.handle = GetTextureHandle(i);

                if (auto resource = _imageManager->GetResource(i)) {
                    data.width = resource->cpuData.width;
                    data.height = resource->cpuData.height;
                    data.mipLevels = resource->cpuData.mipLevels;
                    data.format = static_cast<uint32_t>(resource->cpuData.format);
                    data.isCompressed = resource->cpuData.isCompressed;
                    if (resource->image) {
                        data.gpuMemoryBytes = static_cast<uint64_t>(resource->image->GetAllocatedSize());
                        if (data.width == 0) data.width = resource->image->GetExtent().width;
                        if (data.height == 0) data.height = resource->image->GetExtent().height;
                        if (data.format == 0) data.format = static_cast<uint32_t>(resource->image->GetFormat());
                    }
                }

                result.push_back(std::move(data));
            }
        }

        return result;
    }

    std::vector<SamplerItemData> TextureApiImpl::GetAllSamplers() const {
        if (!_imageManager) return {};

        std::vector<SamplerItemData> result;
        const auto& samplers = _imageManager->GetAvailableSamplers();

        for (const auto& [name, id] : samplers) {
            result.push_back({ id, name });
        }

        std::sort(result.begin(), result.end(), [](const SamplerItemData& a, const SamplerItemData& b) {
            return a.id < b.id;
            });

        return result;
    }

    uint32_t TextureApiImpl::GetSelectedTexture() const {
        return _selectedTexture;
    }

    void TextureApiImpl::SetSelectedTexture(uint32_t id) {
        _selectedTexture = id;
    }

    bool TextureApiImpl::GetTextureData(uint32_t id, CpuTextureData& outData) const {
        if (!_imageManager || id == INVALID_TEXTURE_ID) return false;

        auto resource = _imageManager->GetResource(id);
        if (resource) {
            outData = resource->cpuData;
            return true;
        }

        return false;
    }

    bool TextureApiImpl::GetTextureMetadata(uint32_t id, TextureMetadata& outMeta) const {
        if (!_imageManager || id == INVALID_TEXTURE_ID) return false;

        auto resource = _imageManager->GetResource(id);
        if (!resource) return false;

        const auto paths = _imageManager->GetResourcePaths();
        outMeta = TextureMetadata{};
        outMeta.id = id;
        if (id < paths.size()) {
            outMeta.path = paths[id];
            outMeta.name = std::filesystem::path(paths[id]).filename().string();
        }
        if (outMeta.name.empty()) {
            outMeta.name = "Texture #" + std::to_string(id);
        }

        outMeta.width = resource->cpuData.width;
        outMeta.height = resource->cpuData.height;
        outMeta.depth = resource->cpuData.depth;
        outMeta.mipLevels = resource->cpuData.mipLevels;
        outMeta.format = static_cast<uint32_t>(resource->cpuData.format);
        outMeta.isCompressed = resource->cpuData.isCompressed;
        outMeta.autoCache = resource->cpuData.autoCache;

        if (resource->image) {
            const auto& cfg = resource->image->GetConfig();
            outMeta.gpuMemoryBytes = static_cast<uint64_t>(resource->image->GetAllocatedSize());
            outMeta.arrayLayers = cfg.arrayLayers;
            outMeta.imageType = static_cast<uint32_t>(cfg.type);
            outMeta.samples = static_cast<uint32_t>(cfg.samples);
            if (outMeta.width == 0) outMeta.width = cfg.width;
            if (outMeta.height == 0) outMeta.height = cfg.height;
            if (outMeta.depth == 0) outMeta.depth = cfg.depth;
            if (outMeta.mipLevels == 0) outMeta.mipLevels = cfg.mipLevels;
            if (outMeta.format == 0) outMeta.format = static_cast<uint32_t>(cfg.format);
        }

        return true;
    }

    uint64_t TextureApiImpl::GetVersion() const {
        return _imageManager ? _imageManager->GetVersion() : 0;
    }

    TextureHandle TextureApiImpl::GetTextureHandle(uint32_t id) {
        if (!_imageManager || id == INVALID_TEXTURE_ID) {
            return InvalidTextureHandle;
        }

        if (_textureHandleCache.find(id) == _textureHandleCache.end()) {
            auto resource = _imageManager->GetResource(id);
            if (!resource || !resource->image) {
                return InvalidTextureHandle;
            }

            auto sampler = _imageManager->GetSampler(SamplerNames::LinearClampEdge);
            TextureHandle handle = _guiTextureManager->RegisterTexture(
                resource->image->GetView(),
                sampler->Handle()
            );

            _textureHandleCache[id] = handle;
        }

        return _guiTextureManager->GetImGuiTextureID(_textureHandleCache[id]);
    }
}