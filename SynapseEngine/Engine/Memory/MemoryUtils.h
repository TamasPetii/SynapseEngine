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
#include "MemorySnapshot.h"
#include "Engine/Vk/Image/Image.h"
#include "Engine/Utils/RenderBuffer.h"
#include "Engine/Scene/DrawData/CpuData.h"

#include <algorithm>
#include <filesystem>
#include <format>
#include <memory>
#include <string>
#include <vector>

namespace Syn::MemoryUtils
{
    template <typename T>
    inline uint64_t VecCapBytes(const std::vector<T>& v) {
        return static_cast<uint64_t>(v.capacity()) * sizeof(T);
    }

    template <typename T>
    inline uint64_t CpuDataCapBytes(const CpuData<T>& cd) {
        return VecCapBytes(cd.data);
    }

    inline std::string ShortAssetName(const std::string& path, const char* fallback) {
        if (path.empty()) return fallback;
        std::filesystem::path p(path);
        std::string name = p.filename().string();
        return name.empty() ? path : name;
    }

    inline const char* VkFormatShortName(VkFormat fmt) {
        switch (fmt) {
            case VK_FORMAT_R8_UNORM:                 return "R8_UNORM";
            case VK_FORMAT_R8G8_UNORM:               return "RG8_UNORM";
            case VK_FORMAT_R8G8B8A8_UNORM:           return "RGBA8_UNORM";
            case VK_FORMAT_R8G8B8A8_SRGB:            return "RGBA8_SRGB";
            case VK_FORMAT_B8G8R8A8_UNORM:           return "BGRA8_UNORM";
            case VK_FORMAT_B8G8R8A8_SRGB:            return "BGRA8_SRGB";
            case VK_FORMAT_A2B10G10R10_UNORM_PACK32: return "RGB10A2";
            case VK_FORMAT_B10G11R11_UFLOAT_PACK32:  return "R11G11B10F";
            case VK_FORMAT_R16_SFLOAT:               return "R16F";
            case VK_FORMAT_R16G16_SFLOAT:            return "RG16F";
            case VK_FORMAT_R16G16B16A16_SFLOAT:      return "RGBA16F";
            case VK_FORMAT_R16G16B16A16_UNORM:       return "RGBA16_UNORM";
            case VK_FORMAT_R32_SFLOAT:               return "R32F";
            case VK_FORMAT_R32G32_SFLOAT:            return "RG32F";
            case VK_FORMAT_R32G32B32A32_SFLOAT:      return "RGBA32F";
            case VK_FORMAT_R32_UINT:                 return "R32U";
            case VK_FORMAT_R32G32_UINT:              return "RG32U";
            case VK_FORMAT_R32G32B32A32_UINT:        return "RGBA32U";
            case VK_FORMAT_D16_UNORM:                return "D16";
            case VK_FORMAT_D24_UNORM_S8_UINT:        return "D24S8";
            case VK_FORMAT_D32_SFLOAT:               return "D32F";
            case VK_FORMAT_D32_SFLOAT_S8_UINT:       return "D32FS8";
            case VK_FORMAT_BC1_RGB_UNORM_BLOCK:      return "BC1_RGB";
            case VK_FORMAT_BC1_RGB_SRGB_BLOCK:       return "BC1_RGB_SRGB";
            case VK_FORMAT_BC1_RGBA_UNORM_BLOCK:     return "BC1_RGBA";
            case VK_FORMAT_BC1_RGBA_SRGB_BLOCK:      return "BC1_RGBA_SRGB";
            case VK_FORMAT_BC3_UNORM_BLOCK:          return "BC3";
            case VK_FORMAT_BC3_SRGB_BLOCK:           return "BC3_SRGB";
            case VK_FORMAT_BC4_UNORM_BLOCK:          return "BC4";
            case VK_FORMAT_BC5_UNORM_BLOCK:          return "BC5";
            case VK_FORMAT_BC6H_UFLOAT_BLOCK:        return "BC6H_UF";
            case VK_FORMAT_BC6H_SFLOAT_BLOCK:        return "BC6H_SF";
            case VK_FORMAT_BC7_UNORM_BLOCK:          return "BC7";
            case VK_FORMAT_BC7_SRGB_BLOCK:           return "BC7_SRGB";
            case VK_FORMAT_G8_B8R8_2PLANE_420_UNORM: return "NV12";
            default:                                 return "VkFormat";
        }
    }

    inline const char* BufferStrategyLabel(BufferStrategy strategy) {
        switch (strategy) {
            case BufferStrategy::MappedOnly: return "MappedOnly";
            case BufferStrategy::GpuOnly:    return "GpuOnly";
            case BufferStrategy::Hybrid:     return "Hybrid";
            default:                         return "Buffer";
        }
    }

    inline std::string DescribeImage(const Vk::Image* img, uint32_t copies = 1) {
        if (!img) return "";
        const auto& cfg = img->GetConfig();
        std::string desc = std::format("{}x{} {}", cfg.width, cfg.height, VkFormatShortName(cfg.format));
        if (cfg.arrayLayers > 1) desc += std::format(" [{}L]", cfg.arrayLayers);
        if (cfg.mipLevels > 1)   desc += std::format(" {} mips", cfg.mipLevels);
        if (cfg.samples != VK_SAMPLE_COUNT_1_BIT) desc += std::format(" {}x MSAA", static_cast<uint32_t>(cfg.samples));
        if (copies > 1)          desc += std::format(" ({} frames)", copies);
        return desc;
    }

    inline void FinalizeSubGroup(MemoryBreakdownSubGroup& sg) {
        sg.totalBytes = 0;
        sg.auxBytes = 0;
        sg.itemCount = 0;
        for (const auto& e : sg.entries) {
            sg.totalBytes += e.bytes;
            sg.auxBytes += e.auxBytes;
            sg.itemCount += std::max(1u, e.count);
        }
    }

    inline void AppendSubGroup(std::vector<MemoryBreakdownGroup>& groups, const char* groupName, MemoryBreakdownSubGroup&& subGroup) {
        if (subGroup.entries.empty()) return;
        FinalizeSubGroup(subGroup);

        for (auto& g : groups) {
            if (g.name == groupName) {
                g.totalBytes += subGroup.totalBytes;
                g.auxBytes += subGroup.auxBytes;
                g.itemCount += subGroup.itemCount;
                g.subGroups.push_back(std::move(subGroup));
                return;
            }
        }

        MemoryBreakdownGroup newGroup{};
        newGroup.name = groupName;
        newGroup.totalBytes = subGroup.totalBytes;
        newGroup.auxBytes = subGroup.auxBytes;
        newGroup.itemCount = subGroup.itemCount;
        newGroup.subGroups.push_back(std::move(subGroup));
        groups.push_back(std::move(newGroup));
    }

    inline void AddRenderBufferEntry(
        MemoryBreakdownSubGroup& sg,
        const std::string& name,
        const RenderBuffer& rb,
        MemorySnapshotSummary& summary)
    {
        const uint32_t frames = rb.GetFrameCount();
        uint64_t gpuBytes = 0;
        uint64_t mappedBytes = 0;
        uint32_t allocCount = 0;

        for (uint32_t i = 0; i < frames; ++i) {
            if (const auto* g = rb.GetGpu(i)) {
                gpuBytes += g->GetAllocatedSize();
                ++allocCount;
            }
            if (const auto* m = rb.GetMapped(i)) {
                mappedBytes += m->GetAllocatedSize();
                ++allocCount;
            }
        }

        const uint64_t totalBytes = gpuBytes + mappedBytes;
        if (totalBytes == 0) return;

        MemoryBreakdownEntry entry{};
        entry.name = name;
        entry.category = "Buffer";
        entry.bytes = totalBytes;
        entry.auxBytes = mappedBytes;
        entry.count = std::max(1u, allocCount);
        entry.detail = std::format("{} | {} B/elem | {} frame(s)",
            BufferStrategyLabel(rb.GetStrategy()),
            rb.GetElementSize(),
            frames);
        sg.entries.push_back(std::move(entry));

        summary.trackedGpuBufferBytes += totalBytes;
        summary.trackedGpuHostMappedBufferBytes += mappedBytes;
        summary.trackedGpuBufferCount += allocCount;
    }

    inline void AddImageVectorEntry(
        MemoryBreakdownSubGroup& sg,
        const std::string& name,
        const std::vector<std::unique_ptr<Vk::Image>>& images,
        MemorySnapshotSummary& summary)
    {
        uint64_t totalBytes = 0;
        uint32_t count = 0;
        const Vk::Image* sampleImg = nullptr;

        for (const auto& img : images) {
            if (!img) continue;
            totalBytes += img->GetAllocatedSize();
            ++count;
            if (!sampleImg) sampleImg = img.get();
        }

        if (count == 0 || totalBytes == 0) return;

        MemoryBreakdownEntry entry{};
        entry.name = name;
        entry.category = "Image";
        entry.bytes = totalBytes;
        entry.count = count;
        entry.detail = DescribeImage(sampleImg, count);
        sg.entries.push_back(std::move(entry));

        summary.trackedGpuImageBytes += totalBytes;
        summary.trackedGpuImageCount += count;
    }
}
