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

#include "ImageUtils.h"
#include "Engine/ServiceLocator.h"
#include "Engine/Vk/Context.h"

namespace Syn::Vk {

    void ImageUtils::InferSrcState(VkImageLayout layout, VkPipelineStageFlags2& outStage, VkAccessFlags2& outAccess) {
        switch (layout) 
        {
        case VK_IMAGE_LAYOUT_UNDEFINED:
            outStage = VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT;
            outAccess = 0;
            break;
        case VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL:
            outStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
            outAccess = VK_ACCESS_2_TRANSFER_WRITE_BIT;
            break;
        case VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL:
            outStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
            outAccess = VK_ACCESS_2_TRANSFER_READ_BIT;
            break;
        case VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL:
            outStage = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
            outAccess = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
            break;
		case VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL:
        case VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL:
            outStage = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
            outAccess = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
            break;
        case VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL:
            outStage = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
            outAccess = VK_ACCESS_2_SHADER_READ_BIT;
            break;
        case VK_IMAGE_LAYOUT_PRESENT_SRC_KHR:
            outStage = VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT;
            outAccess = 0;
            break;
        default:
            outStage = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
            outAccess = VK_ACCESS_2_MEMORY_WRITE_BIT | VK_ACCESS_2_MEMORY_READ_BIT;
            break;
        }
    }

    void ImageUtils::InsertBarrier(VkCommandBuffer cmd, const ImageBarrierInfo& info) {
        VkImageMemoryBarrier2 barrier{ VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 };
        barrier.srcStageMask = info.srcStage;
        barrier.srcAccessMask = info.srcAccess;
        barrier.dstStageMask = info.dstStage;
        barrier.dstAccessMask = info.dstAccess;
        barrier.oldLayout = info.oldLayout;
        barrier.newLayout = info.newLayout;
        barrier.srcQueueFamilyIndex = info.srcQueueFamilyIndex;
        barrier.dstQueueFamilyIndex = info.dstQueueFamilyIndex;
        barrier.image = info.image;
        barrier.subresourceRange.aspectMask = info.aspectMask;
        barrier.subresourceRange.baseMipLevel = info.baseMipLevel;
        barrier.subresourceRange.levelCount = info.levelCount;
        barrier.subresourceRange.baseArrayLayer = info.baseArrayLayer;
        barrier.subresourceRange.layerCount = info.layerCount;

        VkDependencyInfo depInfo{ VK_STRUCTURE_TYPE_DEPENDENCY_INFO };
        depInfo.imageMemoryBarrierCount = 1;
        depInfo.pImageMemoryBarriers = &barrier;

        vkCmdPipelineBarrier2(cmd, &depInfo);
    }

    void ImageUtils::InsertBatchedBarriers(VkCommandBuffer cmd, std::span<const ImageBarrierInfo> barriers) {
        if (barriers.empty()) return;

        std::vector<VkImageMemoryBarrier2> vkBarriers;
        vkBarriers.reserve(barriers.size());

        for (const auto& info : barriers) {
            VkImageMemoryBarrier2 barrier{ VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 };
            barrier.srcStageMask = info.srcStage;
            barrier.srcAccessMask = info.srcAccess;
            barrier.dstStageMask = info.dstStage;
            barrier.dstAccessMask = info.dstAccess;
            barrier.oldLayout = info.oldLayout;
            barrier.newLayout = info.newLayout;
            barrier.srcQueueFamilyIndex = info.srcQueueFamilyIndex;
            barrier.dstQueueFamilyIndex = info.dstQueueFamilyIndex;
            barrier.image = info.image;
            barrier.subresourceRange.aspectMask = info.aspectMask;
            barrier.subresourceRange.baseMipLevel = info.baseMipLevel;
            barrier.subresourceRange.levelCount = info.levelCount;
            barrier.subresourceRange.baseArrayLayer = info.baseArrayLayer;
            barrier.subresourceRange.layerCount = info.layerCount;

            vkBarriers.push_back(barrier);
        }

        VkDependencyInfo depInfo{ VK_STRUCTURE_TYPE_DEPENDENCY_INFO };
        depInfo.imageMemoryBarrierCount = static_cast<uint32_t>(vkBarriers.size());
        depInfo.pImageMemoryBarriers = vkBarriers.data();

        vkCmdPipelineBarrier2(cmd, &depInfo);
    }

    void ImageUtils::TransitionLayout(VkCommandBuffer cmd, const LayoutTransitionInfo& info) {
        InsertBarrier(cmd, info);
    }

    void ImageUtils::BlitImage(VkCommandBuffer cmd, const ImageCopyInfo& info) {
        VkImageBlit2 blit{ VK_STRUCTURE_TYPE_IMAGE_BLIT_2 };
        blit.srcOffsets[0] = { 0, 0, 0 };
        blit.srcOffsets[1] = { (int32_t)info.srcSize.width, (int32_t)info.srcSize.height, (int32_t)info.srcSize.depth };
        blit.srcSubresource.aspectMask = info.aspectMask;
        blit.srcSubresource.mipLevel = info.srcMipLevel;
        blit.srcSubresource.baseArrayLayer = info.srcBaseLayer;
        blit.srcSubresource.layerCount = info.layerCount;

        blit.dstOffsets[0] = { 0, 0, 0 };
        blit.dstOffsets[1] = { (int32_t)info.dstSize.width, (int32_t)info.dstSize.height, (int32_t)info.dstSize.depth };
        blit.dstSubresource.aspectMask = info.aspectMask;
        blit.dstSubresource.mipLevel = info.dstMipLevel;
        blit.dstSubresource.baseArrayLayer = info.dstBaseLayer;
        blit.dstSubresource.layerCount = info.layerCount;

        VkBlitImageInfo2 blitInfo{ VK_STRUCTURE_TYPE_BLIT_IMAGE_INFO_2 };
        blitInfo.srcImage = info.srcImage;
        blitInfo.srcImageLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
        blitInfo.dstImage = info.dstImage;
        blitInfo.dstImageLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        blitInfo.filter = info.filter;
        blitInfo.regionCount = 1;
        blitInfo.pRegions = &blit;

        vkCmdBlitImage2(cmd, &blitInfo);
    }

    void ImageUtils::CopyImage(VkCommandBuffer cmd, const ImageCopyInfo& info) {
        VkImageCopy2 copyRegion{ VK_STRUCTURE_TYPE_IMAGE_COPY_2 };

        copyRegion.srcSubresource.aspectMask = info.aspectMask;
        copyRegion.srcSubresource.mipLevel = info.srcMipLevel;
        copyRegion.srcSubresource.baseArrayLayer = info.srcBaseLayer;
        copyRegion.srcSubresource.layerCount = info.layerCount;
        copyRegion.srcOffset = { 0, 0, 0 };

        copyRegion.dstSubresource.aspectMask = info.aspectMask;
        copyRegion.dstSubresource.mipLevel = info.dstMipLevel;
        copyRegion.dstSubresource.baseArrayLayer = info.dstBaseLayer;
        copyRegion.dstSubresource.layerCount = info.layerCount;
        copyRegion.dstOffset = { 0, 0, 0 };

        copyRegion.extent = info.srcSize;

        VkCopyImageInfo2 copyInfo{ VK_STRUCTURE_TYPE_COPY_IMAGE_INFO_2 };
        copyInfo.srcImage = info.srcImage;
        copyInfo.srcImageLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
        copyInfo.dstImage = info.dstImage;
        copyInfo.dstImageLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        copyInfo.regionCount = 1;
        copyInfo.pRegions = &copyRegion;

        vkCmdCopyImage2(cmd, &copyInfo);
    }

    void ImageUtils::CopyImageToBuffer(VkCommandBuffer cmd, const ImageToBufferCopyInfo& info) {
        VkBufferImageCopy2 region{ VK_STRUCTURE_TYPE_BUFFER_IMAGE_COPY_2 };
        region.bufferOffset = info.bufferOffset;
        region.bufferRowLength = 0;
        region.bufferImageHeight = 0;

        region.imageSubresource.aspectMask = info.aspectMask;
        region.imageSubresource.mipLevel = info.srcMipLevel;
        region.imageSubresource.baseArrayLayer = info.srcBaseLayer;
        region.imageSubresource.layerCount = info.layerCount;

        region.imageOffset = info.imageOffset;
        region.imageExtent = { info.extent.width, info.extent.height, info.extent.depth };

        VkCopyImageToBufferInfo2 copyInfo{ VK_STRUCTURE_TYPE_COPY_IMAGE_TO_BUFFER_INFO_2 };
        copyInfo.srcImage = info.srcImage;
        copyInfo.srcImageLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
        copyInfo.dstBuffer = info.dstBuffer;
        copyInfo.regionCount = 1;
        copyInfo.pRegions = &region;

        vkCmdCopyImageToBuffer2(cmd, &copyInfo);
    }

    void ImageUtils::GenerateMipMaps(VkCommandBuffer cmd, VkImage image, VkFormat format, uint32_t width, uint32_t height, uint32_t mipLevels) {
        auto physicalDevice = ServiceLocator::Get<Vk::Context>()->GetPhysicalDevice();
        VkFormatProperties formatProperties;
        vkGetPhysicalDeviceFormatProperties(physicalDevice->Handle(), format, &formatProperties);

        if (!(formatProperties.optimalTilingFeatures & VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT)) {
            return;
        }

        int32_t mipWidth = width;
        int32_t mipHeight = height;

        for (uint32_t i = 1; i < mipLevels; i++) {
            ImageBarrierInfo barrier{};
            barrier.image = image;
            barrier.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            barrier.baseMipLevel = i - 1;
            barrier.levelCount = 1;
            barrier.baseArrayLayer = 0;
            barrier.layerCount = 1;

            barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
            barrier.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
            barrier.srcStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
            barrier.srcAccess = VK_ACCESS_2_TRANSFER_WRITE_BIT;
            barrier.dstStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
            barrier.dstAccess = VK_ACCESS_2_TRANSFER_READ_BIT;

            InsertBarrier(cmd, barrier);

            ImageCopyInfo copyInfo{};
            copyInfo.srcImage = image;
            copyInfo.dstImage = image;

            copyInfo.srcSize = { 
                (uint32_t)mipWidth, 
                (uint32_t)mipHeight, 1 };

            copyInfo.dstSize = {
                (uint32_t)(mipWidth > 1 ? mipWidth / 2 : 1),
                (uint32_t)(mipHeight > 1 ? mipHeight / 2 : 1),
                1
            };

            copyInfo.srcMipLevel = i - 1;
            copyInfo.dstMipLevel = i;
            copyInfo.srcBaseLayer = 0;
            copyInfo.dstBaseLayer = 0;
            copyInfo.layerCount = 1;

            BlitImage(cmd, copyInfo);

            barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
            barrier.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            barrier.srcStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
            barrier.srcAccess = VK_ACCESS_2_TRANSFER_READ_BIT;
            barrier.dstStage = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
            barrier.dstAccess = VK_ACCESS_2_SHADER_READ_BIT;

            InsertBarrier(cmd, barrier);

            if (mipWidth > 1) mipWidth /= 2;
            if (mipHeight > 1) mipHeight /= 2;
        }

        ImageBarrierInfo finalBarrier{};
        finalBarrier.image = image;
        finalBarrier.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        finalBarrier.baseMipLevel = mipLevels - 1;
        finalBarrier.levelCount = 1;
        finalBarrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        finalBarrier.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        finalBarrier.srcStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
        finalBarrier.srcAccess = VK_ACCESS_2_TRANSFER_WRITE_BIT;
        finalBarrier.dstStage = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
        finalBarrier.dstAccess = VK_ACCESS_2_SHADER_READ_BIT;

        InsertBarrier(cmd, finalBarrier);
    }

    void ImageUtils::ClearColorImage(VkCommandBuffer cmd, const ImageClearColorInfo& info) {
        VkImageSubresourceRange range{};
        range.aspectMask = info.aspectMask;
        range.baseMipLevel = info.baseMipLevel;
        range.levelCount = info.levelCount;
        range.baseArrayLayer = info.baseArrayLayer;
        range.layerCount = info.layerCount;

        vkCmdClearColorImage(cmd, info.image, info.imageLayout, &info.clearColor, 1, &range);
    }

    uint32_t ImageUtils::CalculateMipLevels(uint32_t width, uint32_t height) {
        return static_cast<uint32_t>(std::floor(std::log2(std::max(width, height)))) + 1;
    }

    size_t ImageUtils::GetBytesPerPixel(VkFormat format) {
        switch (format) {
            case VK_FORMAT_R8_UNORM: return 1;
            case VK_FORMAT_R8G8_UNORM:
            case VK_FORMAT_R16_SFLOAT: return 2;
            case VK_FORMAT_R8G8B8_UNORM: return 3;
            case VK_FORMAT_R8G8B8A8_UNORM:
            case VK_FORMAT_B8G8R8A8_UNORM:
            case VK_FORMAT_R16G16_SFLOAT:
            case VK_FORMAT_R32_SFLOAT:
            case VK_FORMAT_R32_UINT: return 4;
            case VK_FORMAT_R16G16B16_SFLOAT: return 6;
            case VK_FORMAT_R16G16B16A16_SFLOAT:
            case VK_FORMAT_R32G32_SFLOAT:
            case VK_FORMAT_R32G32_UINT: return 8;
            case VK_FORMAT_R32G32B32_SFLOAT: return 12;
            case VK_FORMAT_R32G32B32A32_SFLOAT:
            case VK_FORMAT_R32G32B32A32_UINT: return 16;
            default: return 4;
        }
    }

    uint32_t ImageUtils::GetChannelCount(VkFormat format) {
        switch (format) {
            case VK_FORMAT_R8_UNORM:
            case VK_FORMAT_R16_SFLOAT:
            case VK_FORMAT_R32_SFLOAT:
            case VK_FORMAT_R32_UINT: return 1;

            case VK_FORMAT_R8G8_UNORM:
            case VK_FORMAT_R16G16_SFLOAT:
            case VK_FORMAT_R32G32_SFLOAT:
            case VK_FORMAT_R32G32_UINT: return 2;

            case VK_FORMAT_R8G8B8_UNORM:
            case VK_FORMAT_R16G16B16_SFLOAT:
            case VK_FORMAT_R32G32B32_SFLOAT: return 3;

            case VK_FORMAT_R8G8B8A8_UNORM:
            case VK_FORMAT_B8G8R8A8_UNORM:
            case VK_FORMAT_R16G16B16A16_SFLOAT:
            case VK_FORMAT_R32G32B32A32_SFLOAT:
            case VK_FORMAT_R32G32B32A32_UINT: return 4;
            default: return 0;
        }
    }

    bool ImageUtils::IsFloatFormat(VkFormat format) {
        switch (format) {
            case VK_FORMAT_R16_SFLOAT:
            case VK_FORMAT_R16G16_SFLOAT:
            case VK_FORMAT_R16G16B16_SFLOAT:
            case VK_FORMAT_R16G16B16A16_SFLOAT:
            case VK_FORMAT_R32_SFLOAT:
            case VK_FORMAT_R32G32_SFLOAT:
            case VK_FORMAT_R32G32B32_SFLOAT:
            case VK_FORMAT_R32G32B32A32_SFLOAT: return true;
            default: return false;
        }
    }
}