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

#include "BloomDownsamplePass.h"
#include "Engine/ServiceLocator.h"
#include "Engine/Shader/ShaderManager.h"
#include "Engine/Render/RenderNames.h"
#include "Engine/Vk/Image/ImageViewNames.h"
#include "Engine/Vk/Image/ImageUtils.h"
#include "Engine/Vk/Descriptor/PushDescriptorWriter.h"
#include "Engine/Render/ComputeGroupSize.h"
#include "Engine/Image/SamplerNames.h"
#include "Engine/Image/ImageManager.h"
#include <glm/glm.hpp>
#include <algorithm>
#include "Engine/Vk/Rendering/PushConstant.h"

namespace Syn {

    #include "Engine/Shaders/Includes/PushConstants/BloomDownSamplePC.glsl"

    bool BloomDownsamplePass::ShouldExecute(const RenderContext& context) const
    {
        return context.scene->GetSettings()->postProcess.enableBloom
            && !context.scene->GetSettings()->debug.enableDebugVisibility;;
    }

    void BloomDownsamplePass::Initialize() {
        auto shaderManager = ServiceLocator::Get<ShaderManager>();
        _shaderProgramId = shaderManager->LoadProgramAsync("BloomDownsampleProgram", {
            ShaderNames::BloomDownsample
            });
    }

    void BloomDownsamplePass::PrepareFrame(const RenderContext& context) {
        auto rtGroup = context.renderTargetManager->GetGroup(RenderTargetGroupNames::Main, context.frameIndex);
        auto bloom = rtGroup->GetImage(RenderTargetNames::Bloom);

        _imageTransitions.push_back({
            bloom,
            VK_IMAGE_LAYOUT_GENERAL,
            VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
            VK_ACCESS_SHADER_WRITE_BIT | VK_ACCESS_SHADER_READ_BIT,
            false
            });
    }

    void BloomDownsamplePass::Dispatch(const RenderContext& context) {
        auto imageManager = ServiceLocator::Get<ImageManager>();
        auto sampler = imageManager->GetSampler(SamplerNames::LinearClampEdge);

        auto rtGroup = context.renderTargetManager->GetGroup(RenderTargetGroupNames::Main, context.frameIndex);
        auto bloom = rtGroup->GetImage(RenderTargetNames::Bloom);

        uint32_t mipLevels = bloom->GetConfig().mipLevels;
        if (mipLevels <= 1u) return;

        uint32_t maxMip = std::min(
            mipLevels - 1u,
            static_cast<uint32_t>(std::max(1, context.scene->GetSettings()->postProcess.bloomMaxMipLevels))
        );

        uint32_t baseWidth = rtGroup->GetWidth();
        uint32_t baseHeight = rtGroup->GetHeight();

        Vk::PushDescriptorWriter pushWriter;

        for (uint32_t i = 1; i <= maxMip; ++i) {
            uint32_t inW = std::max(1u, baseWidth >> (i - 1u));
            uint32_t inH = std::max(1u, baseHeight >> (i - 1u));
            uint32_t outW = std::max(1u, baseWidth >> i);
            uint32_t outH = std::max(1u, baseHeight >> i);

            std::string parentMipName =
                std::string(Vk::ImageViewNames::Default) +
                std::string(Vk::ImageViewNames::Mip) +
                std::to_string(i - 1);

            std::string currentMipName =
                std::string(Vk::ImageViewNames::Default) +
                std::string(Vk::ImageViewNames::Mip) +
                std::to_string(i);

            pushWriter.AddCombinedImageSampler(
                0,
                bloom->GetView(parentMipName),
                sampler->Handle(),
                VK_IMAGE_LAYOUT_GENERAL
            );

            pushWriter.AddStorageImage(
                1,
                bloom->GetView(currentMipName),
                VK_IMAGE_LAYOUT_GENERAL
            );

            pushWriter.Push(context.cmd, _shaderProgram->GetLayout(), 2, VK_PIPELINE_BIND_POINT_COMPUTE);

            Vk::PushConstant<BloomDownSamplePC> pc{};
            pc->texelSize = 1.0f / glm::vec2(static_cast<float>(inW), static_cast<float>(inH));
            pc->isFirstMip = (i == 1u) ? 1u : 0u;
            pc.Push(context.cmd, _shaderProgram->GetLayout());

            uint32_t groupCountX = ComputeGroupSize::CalculateDispatchCount(outW, ComputeGroupSize::Image8D);
            uint32_t groupCountY = ComputeGroupSize::CalculateDispatchCount(outH, ComputeGroupSize::Image8D);

            vkCmdDispatch(context.cmd, groupCountX, groupCountY, 1);

            Vk::ImageBarrierInfo barrier{};
            barrier.image = bloom->Handle();
            barrier.srcStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
            barrier.srcAccess = VK_ACCESS_2_SHADER_WRITE_BIT;
            barrier.dstStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
            barrier.dstAccess = VK_ACCESS_2_SHADER_READ_BIT;
            barrier.oldLayout = VK_IMAGE_LAYOUT_GENERAL;
            barrier.newLayout = VK_IMAGE_LAYOUT_GENERAL;
            barrier.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            barrier.baseMipLevel = i;
            barrier.levelCount = 1;
            barrier.baseArrayLayer = 0;
            barrier.layerCount = 1;

            Vk::ImageUtils::InsertBarrier(context.cmd, barrier);
        }
    }
}