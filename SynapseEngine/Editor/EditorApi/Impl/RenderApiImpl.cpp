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

#include "RenderApiImpl.h"
#include "../EditorApiUtils.h"
#include "Engine/Render/RenderManager.h"
#include "Engine/Image/ImageManager.h"
#include "Engine/Image/SamplerNames.h"
#include "Engine/ServiceLocator.h"
#include "Engine/Component/Core/CameraComponent.h"
#include "Engine/Component/Rendering/ModelComponent.h"
#include "Engine/Vk/Image/ImageUtils.h"
#include "Engine/Vk/Rendering/GpuUploader.h"
#include "Engine/Manager/PreviewManager.h"
#include <algorithm>
#include <format>

namespace Syn {
    TextureHandle RenderApiImpl::GetViewportTexture(const std::string& groupName, const std::string& targetName, const std::string& viewName) {
        auto renderManager = _engine->GetRenderManager();
        if (!renderManager || renderManager->IsResizePending()) return InvalidTextureHandle;

        uint64_t currentGen = renderManager->GetResourceGeneration();
        if (_cachedResourceGeneration != currentGen) {
            for (auto& pair : _viewportTextures) {
                _textureManager->MarkForDeletion(pair.second);
            }
            _viewportTextures.clear();
            _cachedResourceGeneration = currentGen;
        }

        auto frameCtx = ServiceLocator::Get<FrameContext>();
        uint32_t currentFrame = frameCtx ? frameCtx->currentFrameIndex : 0;
        std::string cacheKey = std::format("{}_{}_{}_{}", groupName, targetName, viewName, currentFrame);

        if (_viewportTextures.find(cacheKey) == _viewportTextures.end()) {
            VkImageView targetView = VK_NULL_HANDLE;
            VkSampler targetSampler = ServiceLocator::Get<ImageManager>()->GetSampler(SamplerNames::NearestClampEdge)->Handle();

            if (auto activeScene = _sceneManager->GetActiveScene(); activeScene && activeScene->GetSceneDrawData()) {
                auto drawData = activeScene->GetSceneDrawData();

                if (targetName == RenderTargetNames::PreviewAtlas) {
                    targetView = ServiceLocator::Get<PreviewManager>()->GetAtlasImage()->GetView(viewName);
                }
                else if (targetName == RenderTargetNames::DirectionLightShadowAtlas) {
                    targetView = drawData->DirectionLightShadow.shadowAtlas[currentFrame]->GetView(viewName);
                }
                else if (targetName == RenderTargetNames::DirectionLightStaticShadowAtlas) {
                    targetView = drawData->DirectionLightShadow.staticShadowAtlas[currentFrame]->GetView(viewName);
                }
                else if (targetName == RenderTargetNames::DirectionLightShadowColorAtlas) {
                    targetView = drawData->DirectionLightShadow.shadowColorAtlas[currentFrame]->GetView(viewName);
                }
                else if (targetName == RenderTargetNames::DirectionLightStaticShadowColorAtlas) {
                    targetView = drawData->DirectionLightShadow.staticShadowColorAtlas[currentFrame]->GetView(viewName);
                }
                else if (targetName == RenderTargetNames::DirectionLightShadowDepthPyramid) {
                    targetView = drawData->DirectionLightShadow.shadowDepthPyramid[currentFrame]->GetView(viewName);
                }
                else if (targetName == RenderTargetNames::SpotLightShadowColorAtlas) {
                    targetView = drawData->SpotLightShadow.shadowColorAtlas[currentFrame]->GetView(viewName);
                }
                else if (targetName == RenderTargetNames::SpotLightShadowDepthPyramid) {
                    targetView = drawData->SpotLightShadow.shadowDepthPyramid[currentFrame]->GetView(viewName);
                }
                else if (targetName == RenderTargetNames::PointLightShadowColorAtlas) {
                    targetView = drawData->PointLightShadow.shadowColorAtlas[currentFrame]->GetView(viewName);
                }
                else if (targetName == RenderTargetNames::PointLightShadowDepthPyramid) {
                    targetView = drawData->PointLightShadow.shadowDepthPyramid[currentFrame]->GetView(viewName);
                }
            }

            if (targetView == VK_NULL_HANDLE) {
                auto rtManager = renderManager->GetRenderTargetManager();
                if (auto group = rtManager->GetGroup(groupName, currentFrame)) {
                    if (auto image = group->GetImage(targetName)) {
                        targetView = image->GetView(viewName);
                    }
                }
            }

            if (targetView != VK_NULL_HANDLE) {
                TextureHandle handle = _textureManager->RegisterTexture(targetView, targetSampler);
                _viewportTextures[cacheKey] = handle;
            }
            else {
                return InvalidTextureHandle;
            }
        }

        return _textureManager->GetImGuiTextureID(_viewportTextures[cacheKey]);
    }

    void RenderApiImpl::ResizeRenderTargets(uint32_t width, uint32_t height) {
        auto renderManager = _engine->GetRenderManager();
        if (renderManager) {
            renderManager->OnResize(width, height);
            for (auto& pair : _viewportTextures) {
                _textureManager->MarkForDeletion(pair.second);
            }
            _viewportTextures.clear();
        }
    }

    std::pair<uint32_t, uint32_t> RenderApiImpl::GetRenderTargetSize() const {
        auto renderManager = _engine->GetRenderManager();
        if (!renderManager) return { 0u, 0u };

        auto frameCtx = ServiceLocator::Get<FrameContext>();
        if (renderManager->IsResizePending()) {
            return frameCtx
                ? std::pair<uint32_t, uint32_t>{ frameCtx->screenWidth, frameCtx->screenHeight }
                : std::pair<uint32_t, uint32_t>{ 0u, 0u };
        }

        const uint32_t currentFrame = frameCtx ? frameCtx->currentFrameIndex : 0u;
        if (auto rtManager = renderManager->GetRenderTargetManager()) {
            if (auto group = rtManager->GetGroup(RenderTargetGroupNames::Main, currentFrame)) {
                const uint32_t width = group->GetWidth();
                const uint32_t height = group->GetHeight();
                if (!frameCtx || (frameCtx->screenWidth == width && frameCtx->screenHeight == height)) {
                    return { width, height };
                }
            }
        }

        return { 0u, 0u };
    }

    glm::mat4 RenderApiImpl::GetEditorCameraView() const {
        auto scene = _sceneManager->GetActiveScene();
        if (!scene) return glm::mat4(1.0f);
        auto settings = scene->GetSettings();
        EntityID cameraEntity = (settings && settings->debug.useDebugCamera) ? scene->GetDebugCameraEntity() : scene->GetSceneCameraEntity();
        
        return EditorApiUtils::ReadComponent<CameraComponent>(_sceneManager, cameraEntity, [](const auto& c) { return c.view; }, glm::mat4(1.0f));
    }

    glm::mat4 RenderApiImpl::GetEditorCameraProjection() const {
        auto scene = _sceneManager->GetActiveScene();
        if (!scene) return glm::mat4(1.0f);
        auto settings = scene->GetSettings();
        EntityID cameraEntity = (settings && settings->debug.useDebugCamera) ? scene->GetDebugCameraEntity() : scene->GetSceneCameraEntity();
        
        return EditorApiUtils::ReadComponent<CameraComponent>(_sceneManager, cameraEntity, [](const auto& c) { return c.proj; }, glm::mat4(1.0f));
    }


    std::pair<EntityID, uint32_t> RenderApiImpl::ReadEntityAndMeshIdAtPixel(uint32_t x, uint32_t y) {
        auto renderManager = _engine->GetRenderManager();
        if (!renderManager) return { NULL_ENTITY, UINT32_MAX };

        auto rtManager = renderManager->GetRenderTargetManager();
        auto frameCtx = ServiceLocator::Get<FrameContext>();
        uint32_t currentFrame = frameCtx ? frameCtx->currentFrameIndex : 0;

        auto group = rtManager->GetGroup(RenderTargetGroupNames::Main, currentFrame);
        if (!group) return { NULL_ENTITY, UINT32_MAX };

        auto entityImage = group->GetImage(RenderTargetNames::EntityIndex);
        auto visibilityImage = group->GetImage(RenderTargetNames::Visibility);
        if (!entityImage) return { NULL_ENTITY, UINT32_MAX };

        auto extent = entityImage->GetExtent();
        if (x >= extent.width || y >= extent.height) return { NULL_ENTITY, UINT32_MAX };

        // Layout: [0] = EntityID (4B, R32_UINT), [1] = pad, [2..3] = Visibility (8B, R32G32_UINT)
        Vk::BufferConfig readbackConfig{};
        readbackConfig.size = sizeof(uint32_t) * 4;
        readbackConfig.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
        readbackConfig.memoryUsage = VMA_MEMORY_USAGE_AUTO;
        readbackConfig.allocationFlags = VMA_ALLOCATION_CREATE_MAPPED_BIT | VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT;
        readbackConfig.useDeviceAddress = false;

        auto readbackBuffer = Vk::BufferFactory::Create(readbackConfig);

        Vk::GpuUploadRequest request{
            .uploadCallback = [&](VkCommandBuffer cmd, Vk::GpuUploader* gpuUploader) {
                entityImage->TransitionLayout(cmd, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
                Vk::ImageToBufferCopyInfo entityCopy{};
                entityCopy.srcImage = entityImage->Handle();
                entityCopy.dstBuffer = readbackBuffer->Handle();
                entityCopy.extent = { 1, 1, 1 };
                entityCopy.imageOffset = { static_cast<int32_t>(x), static_cast<int32_t>(y), 0 };
                entityCopy.bufferOffset = 0;
                entityCopy.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
                entityCopy.srcMipLevel = 0;
                entityCopy.srcBaseLayer = 0;
                entityCopy.layerCount = 1;
                Vk::ImageUtils::CopyImageToBuffer(cmd, entityCopy);
                entityImage->TransitionLayout(cmd, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_READ_BIT);

                if (visibilityImage) {
                    visibilityImage->TransitionLayout(cmd, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
                    Vk::ImageToBufferCopyInfo visCopy{};
                    visCopy.srcImage = visibilityImage->Handle();
                    visCopy.dstBuffer = readbackBuffer->Handle();
                    visCopy.extent = { 1, 1, 1 };
                    visCopy.imageOffset = { static_cast<int32_t>(x), static_cast<int32_t>(y), 0 };
                    visCopy.bufferOffset = sizeof(uint32_t) * 2;
                    visCopy.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
                    visCopy.srcMipLevel = 0;
                    visCopy.srcBaseLayer = 0;
                    visCopy.layerCount = 1;
                    Vk::ImageUtils::CopyImageToBuffer(cmd, visCopy);
                    visibilityImage->TransitionLayout(cmd, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_READ_BIT);
                }
            },
			.queueType = Vk::GpuQueueType::Graphics
        };

        ServiceLocator::Get<Vk::GpuUploader>()->UploadSync(std::move(request));

        EntityID selectedEntity = NULL_ENTITY;
        uint32_t selectedMesh = UINT32_MAX;

        void* mappedData = readbackBuffer->Map();
        if (mappedData) {
            uint32_t pixelData[4] = { NULL_ENTITY, 0, UINT32_MAX, 0 };
            std::memcpy(pixelData, mappedData, sizeof(uint32_t) * 4);
            readbackBuffer->Unmap();

            const uint32_t entityId = pixelData[0];
            const uint32_t drawDescriptorIdx = visibilityImage ? pixelData[2] : UINT32_MAX;

            if (entityId != NULL_ENTITY) {
                selectedEntity = entityId;
                if (drawDescriptorIdx != UINT32_MAX) {
                    const uint32_t entityModelId = EditorApiUtils::ReadComponent<ModelComponent>(
                        _sceneManager,
                        selectedEntity,
                        [](const auto& m) { return m.modelIndex; },
                        UINT32_MAX
                    );
                    if (entityModelId != UINT32_MAX) {
                        if (auto activeScene = _sceneManager->GetActiveScene(); activeScene && activeScene->GetSceneDrawData()) {
                            const auto& descriptors = activeScene->GetSceneDrawData()->Models.descriptors;
                            if (drawDescriptorIdx < descriptors.Size() && descriptors[drawDescriptorIdx].modelIndex == entityModelId) {
                                selectedMesh = descriptors[drawDescriptorIdx].meshIndex;
                            }
                        }
                    }
                }
            }
        }
        return { selectedEntity, selectedMesh };
    }

    std::pair<EntityID, uint32_t> RenderApiImpl::ReadEntityAndMeshIdAtUV(float u, float v) {
        auto renderManager = _engine->GetRenderManager();
        if (!renderManager) return { NULL_ENTITY, UINT32_MAX };

        auto rtManager = renderManager->GetRenderTargetManager();
        auto frameCtx = ServiceLocator::Get<FrameContext>();
        const uint32_t currentFrame = frameCtx ? frameCtx->currentFrameIndex : 0;

        auto group = rtManager->GetGroup(RenderTargetGroupNames::Main, currentFrame);
        if (!group) return { NULL_ENTITY, UINT32_MAX };

        auto entityImage = group->GetImage(RenderTargetNames::EntityIndex);
        if (!entityImage) return { NULL_ENTITY, UINT32_MAX };

        const auto extent = entityImage->GetExtent();
        if (extent.width == 0 || extent.height == 0) return { NULL_ENTITY, UINT32_MAX };

        const float clampedU = std::clamp(u, 0.0f, 1.0f);
        const float clampedV = std::clamp(v, 0.0f, 1.0f);
        const uint32_t x = std::min(static_cast<uint32_t>(clampedU * static_cast<float>(extent.width)), extent.width - 1);
        const uint32_t y = std::min(static_cast<uint32_t>(clampedV * static_cast<float>(extent.height)), extent.height - 1);
        return ReadEntityAndMeshIdAtPixel(x, y);
    }

    EntityID RenderApiImpl::ReadEntityIdAtPixel(uint32_t x, uint32_t y) {
        auto renderManager = _engine->GetRenderManager();
        if (!renderManager) return NULL_ENTITY;

        auto rtManager = renderManager->GetRenderTargetManager();
        auto frameCtx = ServiceLocator::Get<FrameContext>();
        const uint32_t currentFrame = frameCtx ? frameCtx->currentFrameIndex : 0;

        auto group = rtManager->GetGroup(RenderTargetGroupNames::Main, currentFrame);
        if (!group) return NULL_ENTITY;

        auto entityImage = group->GetImage(RenderTargetNames::EntityIndex);
        if (!entityImage) return NULL_ENTITY;

        const auto extent = entityImage->GetExtent();
        if (x >= extent.width || y >= extent.height) return NULL_ENTITY;

        Vk::BufferConfig readbackConfig{};
        readbackConfig.size = sizeof(uint32_t);
        readbackConfig.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
        readbackConfig.memoryUsage = VMA_MEMORY_USAGE_AUTO;
        readbackConfig.allocationFlags = VMA_ALLOCATION_CREATE_MAPPED_BIT | VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT;
        readbackConfig.useDeviceAddress = false;

        auto readbackBuffer = Vk::BufferFactory::Create(readbackConfig);

        Vk::GpuUploadRequest request{
            .uploadCallback = [&](VkCommandBuffer cmd, Vk::GpuUploader* gpuUploader) {
                entityImage->TransitionLayout(cmd, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
                Vk::ImageToBufferCopyInfo copyInfo{};
                copyInfo.srcImage = entityImage->Handle();
                copyInfo.dstBuffer = readbackBuffer->Handle();
                copyInfo.extent = { 1, 1, 1 };
                copyInfo.imageOffset = { static_cast<int32_t>(x), static_cast<int32_t>(y), 0 };
                copyInfo.bufferOffset = 0;
                copyInfo.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
                copyInfo.srcMipLevel = 0;
                copyInfo.srcBaseLayer = 0;
                copyInfo.layerCount = 1;
                Vk::ImageUtils::CopyImageToBuffer(cmd, copyInfo);
                entityImage->TransitionLayout(cmd, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_READ_BIT);
            },
            .queueType = Vk::GpuQueueType::Graphics
        };

        ServiceLocator::Get<Vk::GpuUploader>()->UploadSync(std::move(request));

        EntityID selectedEntity = NULL_ENTITY;
        if (void* mappedData = readbackBuffer->Map()) {
            std::memcpy(&selectedEntity, mappedData, sizeof(uint32_t));
            readbackBuffer->Unmap();
        }
        return selectedEntity;
    }
}