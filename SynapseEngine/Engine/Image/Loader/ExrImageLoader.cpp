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

#include "ExrImageLoader.h"
#include <tinyexr.h>
#include <cstdlib>
#include <cstring>
#include "Engine/Logger/SynLog.h"

namespace Syn
{
    std::optional<RawImage> ExrImageLoader::LoadFile(const std::filesystem::path& path) {
        float* rgba = nullptr;
        int width = 0, height = 0;
        const char* err = nullptr;

        if (LoadEXR(&rgba, &width, &height, path.string().c_str(), &err) != TINYEXR_SUCCESS) {
            Error("Failed to load EXR image: {} - {}", path.string(), err ? err : "unknown error");
            FreeEXRErrorMessage(err);
            return std::nullopt;
        }

        return ProcessData(rgba, width, height);
    }

    std::optional<RawImage> ExrImageLoader::LoadMemory(const std::vector<uint8_t>& data) {
        float* rgba = nullptr;
        int width = 0, height = 0;
        const char* err = nullptr;

        if (LoadEXRFromMemory(&rgba, &width, &height, data.data(), data.size(), &err) != TINYEXR_SUCCESS) {
            Error("ExrImageLoader failed to load EXR image from memory - {}", err ? err : "unknown error");
            FreeEXRErrorMessage(err);
            return std::nullopt;
        }

        return ProcessData(rgba, width, height);
    }

    std::optional<RawImage> ExrImageLoader::ProcessData(float* rgba, int width, int height) {
        RawImage rawImage{};
        rawImage.width = static_cast<uint32_t>(width);
        rawImage.height = static_cast<uint32_t>(height);
        rawImage.depth = 1;
        rawImage.mipLevels = 1;
        rawImage.isCompressed = false;
        rawImage.format = VK_FORMAT_R32G32B32A32_SFLOAT;

        size_t imageSizeInBytes = static_cast<size_t>(width) * static_cast<size_t>(height) * 4 * sizeof(float);
        rawImage.pixels.resize(imageSizeInBytes);
        std::memcpy(rawImage.pixels.data(), rgba, imageSizeInBytes);

        std::free(rgba);
        return rawImage;
    }

    std::vector<std::string> ExrImageLoader::GetSupportedExtensions() const
    {
        return { ".exr" };
    }
}
