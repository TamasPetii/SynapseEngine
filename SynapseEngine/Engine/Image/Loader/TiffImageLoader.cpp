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

#include "TiffImageLoader.h"
#include <tiffio.h>
#include <algorithm>
#include <cstring>
#include "Engine/Logger/SynLog.h"

namespace Syn
{
    namespace
    {
        struct MemoryStream
        {
            const std::vector<uint8_t>* data = nullptr;
            toff_t position = 0;
        };

        tmsize_t MemoryRead(thandle_t handle, void* buffer, tmsize_t size)
        {
            auto* stream = static_cast<MemoryStream*>(handle);
            const toff_t available = stream->data->size() - std::min<toff_t>(stream->position, stream->data->size());
            const toff_t count = std::min<toff_t>(static_cast<toff_t>(size), available);
            std::memcpy(buffer, stream->data->data() + stream->position, static_cast<size_t>(count));
            stream->position += count;
            return static_cast<tmsize_t>(count);
        }

        tmsize_t MemoryWrite(thandle_t, void*, tmsize_t)
        {
            return 0;
        }

        toff_t MemorySeek(thandle_t handle, toff_t offset, int whence)
        {
            auto* stream = static_cast<MemoryStream*>(handle);
            switch (whence) {
            case SEEK_SET: stream->position = offset; break;
            case SEEK_CUR: stream->position += offset; break;
            case SEEK_END: stream->position = stream->data->size() + offset; break;
            default: return static_cast<toff_t>(-1);
            }
            return stream->position;
        }

        int MemoryClose(thandle_t)
        {
            return 0;
        }

        toff_t MemorySize(thandle_t handle)
        {
            return static_cast<MemoryStream*>(handle)->data->size();
        }

        int MemoryMap(thandle_t, void**, toff_t*)
        {
            return 0;
        }

        void MemoryUnmap(thandle_t, void*, toff_t)
        {
        }
    }

    std::optional<RawImage> TiffImageLoader::LoadFile(const std::filesystem::path& path) {
#ifdef _WIN32
        TIFF* tif = TIFFOpenW(path.wstring().c_str(), "r");
#else
        TIFF* tif = TIFFOpen(path.string().c_str(), "r");
#endif
        if (!tif) {
            Error("Failed to open TIFF image: {}", path.string());
            return std::nullopt;
        }

        auto result = ProcessData(tif, path.string());
        TIFFClose(tif);
        return result;
    }

    std::optional<RawImage> TiffImageLoader::LoadMemory(const std::vector<uint8_t>& data) {
        MemoryStream stream{ &data, 0 };
        TIFF* tif = TIFFClientOpen("MemoryBuffer", "r", &stream,
            MemoryRead, MemoryWrite, MemorySeek, MemoryClose, MemorySize, MemoryMap, MemoryUnmap);

        if (!tif) {
            Error("TiffImageLoader failed to open TIFF image from memory");
            return std::nullopt;
        }

        auto result = ProcessData(tif, "MemoryBuffer");
        TIFFClose(tif);
        return result;
    }

    std::optional<RawImage> TiffImageLoader::ProcessData(TIFF* tif, const std::string& debugName)
    {
        char message[1024] = {};
        if (!TIFFRGBAImageOK(tif, message)) {
            Error("Unsupported TIFF layout in {}: {}", debugName, message);
            return std::nullopt;
        }

        uint32_t width = 0, height = 0;
        TIFFGetField(tif, TIFFTAG_IMAGEWIDTH, &width);
        TIFFGetField(tif, TIFFTAG_IMAGELENGTH, &height);
        if (width == 0 || height == 0) {
            Error("TIFF image has invalid size: {}", debugName);
            return std::nullopt;
        }

        RawImage rawImage{};
        rawImage.width = width;
        rawImage.height = height;
        rawImage.depth = 1;
        rawImage.mipLevels = 1;
        rawImage.isCompressed = false;
        rawImage.format = VK_FORMAT_R8G8B8A8_UNORM;
        rawImage.pixels.resize(static_cast<size_t>(width) * height * 4);

        auto* raster = reinterpret_cast<uint32_t*>(rawImage.pixels.data());
        if (!TIFFReadRGBAImageOriented(tif, width, height, raster, ORIENTATION_TOPLEFT, 0)) {
            Error("Failed to decode TIFF image: {}", debugName);
            return std::nullopt;
        }

        return rawImage;
    }

    std::vector<std::string> TiffImageLoader::GetSupportedExtensions() const
    {
        return { ".tif", ".tiff" };
    }
}
