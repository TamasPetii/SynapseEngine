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

#include "AudioListenerBillboardPass.h"
#include "Engine/ServiceLocator.h"
#include "Engine/Shader/ShaderManager.h"
#include "Engine/Manager/ComponentBufferManager.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/BufferNames.h"
#include "Engine/Render/RenderNames.h"
#include "Engine/Vk/Image/ImageViewNames.h"
#include "Engine/Image/ImageManager.h"
#include "Engine/Image/SamplerNames.h"
#include "Engine/Vk/Descriptor/PushDescriptorWriter.h"
#include "Engine/Component/Audio/AudioListenerComponent.h"
#include "Engine/Vk/Rendering/PushConstant.h"
#include "Engine/Utils/PathUtils.h"

namespace Syn {

#include "Engine/Shaders/Includes/PushConstants/BillboardPC.glsl"

    bool AudioListenerBillboardPass::ShouldExecute(const RenderContext& context) const {
        auto pool = context.scene->GetRegistry()->GetPool<AudioListenerComponent>();

        if (!pool || pool->Size() == 0)
            return false;

        return context.scene->GetSettings()->debug.enableBillboardAudioListeners;
    }

    void AudioListenerBillboardPass::Initialize()
    {
        InitializeBillboard("AudioListenerBillboardProgram", "Assets/Engine/Icons/AudioListenerIcon.png");
    }

    void AudioListenerBillboardPass::PrepareFrame(const RenderContext& context) {
        PrepareBillboardFrame(context);
    }

    void AudioListenerBillboardPass::PushConstants(const RenderContext& context) {
        auto scene = context.scene;
        auto compManager = scene->GetComponentBufferManager();
        uint32_t fIdx = context.frameIndex;

        Vk::PushConstant<BillboardPC> pc;
        pc->frameGlobalContextBufferAddr = scene->GetSceneDrawData()->frameContextBuffer.GetAddress(fIdx);
        pc->visibleEntitiesAddr = compManager->GetBufferAddr(BufferNames::AudioListenerVisibleData, fIdx);
        pc->baseScale = 1.0f;
        pc.Push(context.cmd, _shaderProgram->GetLayout());
    }

    void AudioListenerBillboardPass::Draw(const RenderContext& context) {
        auto registry = context.scene->GetRegistry();
        auto pool = registry->GetPool<AudioListenerComponent>();

        if (!pool || pool->Size() == 0) return;

        uint32_t listenerCount = static_cast<uint32_t>(pool->Size());
        vkCmdDraw(context.cmd, 6, listenerCount, 0, 0);
    }
}