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

#include "CubemapMipmapBaker.h"
#include "Engine/ServiceLocator.h"
#include "Engine/Shader/ShaderManager.h"
#include "Engine/Vk/Descriptor/PushDescriptorWriter.h"
#include "Engine/Image/ImageManager.h"
#include "Engine/Image/SamplerNames.h"
#include "Engine/Vk/Image/ImageViewNames.h"
#include "Engine/Vk/Image/ImageUtils.h"
#include "Engine/Render/ShaderNames.h"
#include "Engine/Render/ComputeGroupSize.h"
#include <algorithm>

namespace Syn {
    void CubemapMipmapBaker::Initialize() {
        auto shaderManager = ServiceLocator::Get<ShaderManager>();
        _shaderProgramId = shaderManager->LoadProgramSync("CubemapDownsample", {
            ShaderNames::CubemapDownsample
        });
    }

    void CubemapMipmapBaker::Bake(const EnvironmentBakeContext& context) {
        if (!_shaderProgram && _shaderProgramId != UINT32_MAX) {
            _shaderProgram = ServiceLocator::Get<ShaderManager>()->GetResource(_shaderProgramId).get();
        }
        if (!_shaderProgram) return;

        auto* baseImg = context.baseCubemap->image.get();
        uint32_t mipLevels = baseImg->GetConfig().mipLevels;
        if (mipLevels <= 1u) return;

        _shaderProgram->Bind(context.cmd);
        auto sampler = ServiceLocator::Get<ImageManager>()->GetSampler(SamplerNames::LinearClampEdge);

        for (uint32_t mip = 1; mip < mipLevels; ++mip) {
            std::string srcMipView = std::string(Vk::ImageViewNames::Default) + std::string(Vk::ImageViewNames::Mip) + std::to_string(mip - 1);
            std::string dstMipView = std::string(Vk::ImageViewNames::Default) + std::string(Vk::ImageViewNames::Mip) + std::to_string(mip);

            Vk::PushDescriptorWriter pushWriter;
            pushWriter.AddCombinedImageSampler(
                0,
                baseImg->GetView(srcMipView),
                sampler->Handle(),
                VK_IMAGE_LAYOUT_GENERAL
            );
            pushWriter.AddStorageImage(
                1,
                baseImg->GetView(dstMipView),
                VK_IMAGE_LAYOUT_GENERAL
            );
            pushWriter.Push(context.cmd, _shaderProgram->GetLayout(), 2, VK_PIPELINE_BIND_POINT_COMPUTE);

            uint32_t mipWidth = std::max(1u, baseImg->GetConfig().width >> mip);
            uint32_t groupCount = ComputeGroupSize::CalculateDispatchCount(mipWidth, ComputeGroupSize::Image16D);
            vkCmdDispatch(context.cmd, groupCount, groupCount, 6);

            Vk::ImageBarrierInfo barrier{};
            barrier.image = baseImg->Handle();
            barrier.srcStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
            barrier.srcAccess = VK_ACCESS_2_SHADER_WRITE_BIT;
            barrier.dstStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
            barrier.dstAccess = VK_ACCESS_2_SHADER_READ_BIT;
            barrier.oldLayout = VK_IMAGE_LAYOUT_GENERAL;
            barrier.newLayout = VK_IMAGE_LAYOUT_GENERAL;
            barrier.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            barrier.baseMipLevel = mip;
            barrier.levelCount = 1;
            barrier.baseArrayLayer = 0;
            barrier.layerCount = 6;
            Vk::ImageUtils::InsertBarrier(context.cmd, barrier);
        }
    }
}
