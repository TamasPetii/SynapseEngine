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
#include "../VkCommon.h"

namespace Syn::Vk {
    class Shader;

    struct RasterState {
        VkPrimitiveTopology topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        VkCullModeFlags cullMode = VK_CULL_MODE_BACK_BIT;
        VkFrontFace frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
        VkPolygonMode polygonMode = VK_POLYGON_MODE_FILL;
        float lineWidth = 1.0f;

        VkSampleCountFlagBits samples = VK_SAMPLE_COUNT_1_BIT;
        bool primitiveRestartEnable = false;
        bool alphaToCoverageEnable = false;
    };

    struct DepthState {
        bool testEnable = true;
        bool writeEnable = true;
        VkCompareOp compareOp = VK_COMPARE_OP_LESS;
    };

    struct BlendState {
        bool enable = false;
        VkBlendFactor srcColorFactor = VK_BLEND_FACTOR_SRC_ALPHA;
        VkBlendFactor dstColorFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        VkBlendOp colorBlendOp = VK_BLEND_OP_ADD;
        VkBlendFactor srcAlphaFactor = VK_BLEND_FACTOR_ONE;
        VkBlendFactor dstAlphaFactor = VK_BLEND_FACTOR_ZERO;
        VkBlendOp alphaBlendOp = VK_BLEND_OP_ADD;
    };

    struct GraphicsPipelineConfig {
        RasterState raster;
        DepthState depth;
        std::vector<BlendState> blendStates;
        uint32_t colorAttachmentCount = 1;
        std::optional<VkExtent2D> renderArea = std::nullopt;
    };

    struct AttachmentConfig {
        VkImageView imageView;
        VkImageLayout layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        std::optional<VkClearValue> clearValue = std::nullopt;
        VkAttachmentLoadOp loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        VkAttachmentStoreOp storeOp = VK_ATTACHMENT_STORE_OP_STORE;

        VkImageView resolveImageView = VK_NULL_HANDLE;
        VkImageLayout resolveImageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        VkResolveModeFlagBits resolveMode = VK_RESOLVE_MODE_NONE;
    };

    struct RenderingInfoConfig {
        VkExtent2D renderArea;
        std::span<const VkRenderingAttachmentInfo> colorAttachments;
        const VkRenderingAttachmentInfo* depthAttachment = nullptr;
        const VkRenderingAttachmentInfo* stencilAttachment = nullptr;
        uint32_t layerCount = 1;
    };

    class SYN_API RenderUtils {
    public:
        static VkRenderingAttachmentInfo CreateAttachment(const AttachmentConfig& config);
        static void BeginRendering(VkCommandBuffer cmd, const RenderingInfoConfig& config);
        static void EndRendering(VkCommandBuffer cmd);
        static void SetGraphicsState(VkCommandBuffer cmd, const GraphicsPipelineConfig& config);

        // Flips depth compare operators between Standard-Z and Reverse-Z (EQUAL/ALWAYS remain unchanged).
        static constexpr VkCompareOp FlipDepthCompareOp(VkCompareOp op) {
            switch (op) {
            case VK_COMPARE_OP_LESS:             return VK_COMPARE_OP_GREATER;
            case VK_COMPARE_OP_LESS_OR_EQUAL:    return VK_COMPARE_OP_GREATER_OR_EQUAL;
            case VK_COMPARE_OP_GREATER:          return VK_COMPARE_OP_LESS;
            case VK_COMPARE_OP_GREATER_OR_EQUAL: return VK_COMPARE_OP_LESS_OR_EQUAL;
            default:                             return op;
            }
        }
    };
}