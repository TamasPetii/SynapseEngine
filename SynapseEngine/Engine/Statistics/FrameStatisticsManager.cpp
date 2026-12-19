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

#include "FrameStatisticsManager.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/DrawData/SceneDrawData.h"
#include "Engine/Scene/Settings/SceneSettings.h"
#include "Engine/Vk/Buffer/BufferUtils.h"
#include "Engine/Component/Light/Direction/DirectionLightComponent.h"
#include "Engine/Component/Light/Point/PointLightComponent.h"
#include "Engine/Component/Light/Spot/SpotLightComponent.h"
#include <algorithm>
#include <cstddef>

namespace Syn {

    FrameStatisticsManager::FrameStatisticsManager(uint32_t framesInFlight) {
        _cpuStatsPerFrame.resize(framesInFlight);
        _gpuStatsPerFrame.resize(framesInFlight);
        _hasRecordedFrame.assign(framesInFlight, false);

        RenderBufferConfig readbackConfig{};
        readbackConfig.debugName = "StatsReadbackBuffer";
        readbackConfig.strategy = BufferStrategy::MappedOnly;
        readbackConfig.frames = framesInFlight;
        readbackConfig.elementSize = sizeof(GpuCullingReadback);
        readbackConfig.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
        readbackConfig.upWindow = 1;
        readbackConfig.downWindow = 1;
        _readbackBuffer.Initialize(readbackConfig);
        _readbackBuffer.UpdateCapacityAll(1);

#ifndef SYN_DIST
        RenderBufferConfig gpuStatsConfig{};
        gpuStatsConfig.debugName = "GpuFrameStatsBuffer";
        gpuStatsConfig.strategy = BufferStrategy::GpuOnly;
        gpuStatsConfig.frames = framesInFlight;
        gpuStatsConfig.elementSize = sizeof(GpuFrameStats);
        gpuStatsConfig.usage =
            VK_BUFFER_USAGE_STORAGE_BUFFER_BIT |
            VK_BUFFER_USAGE_TRANSFER_SRC_BIT |
            VK_BUFFER_USAGE_TRANSFER_DST_BIT |
            VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
        gpuStatsConfig.upWindow = 1;
        gpuStatsConfig.downWindow = 1;
        _gpuStatsBuffer.Initialize(gpuStatsConfig);
        _gpuStatsBuffer.UpdateCapacityAll(1);
#endif
    }

    VkDeviceAddress FrameStatisticsManager::GetGpuStatsBufferAddress(uint32_t frameIndex) const {
#ifndef SYN_DIST
        return _gpuStatsBuffer.GetAddress(frameIndex);
#else
        (void)frameIndex;
        return 0;
#endif
    }

    void FrameStatisticsManager::BeginFrame(VkCommandBuffer cmd, uint32_t frameIndex) {
#ifndef SYN_DIST
        VkBuffer statsBuf = _gpuStatsBuffer.GetHandle(frameIndex);
        if (statsBuf == VK_NULL_HANDLE) return;

        Vk::BufferFillInfo fillInfo{};
        fillInfo.buffer = statsBuf;
        fillInfo.offset = 0;
        fillInfo.size = sizeof(GpuFrameStats);
        fillInfo.data = 0;
        Vk::BufferUtils::FillBuffer(cmd, fillInfo);

        Vk::BufferBarrierInfo clearBarrier{};
        clearBarrier.buffer = statsBuf;
        clearBarrier.offset = 0;
        clearBarrier.size = sizeof(GpuFrameStats);
        clearBarrier.srcStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
        clearBarrier.srcAccess = VK_ACCESS_2_TRANSFER_WRITE_BIT;
        clearBarrier.dstStage =
            VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT |
            VK_PIPELINE_STAGE_2_TASK_SHADER_BIT_EXT |
            VK_PIPELINE_STAGE_2_MESH_SHADER_BIT_EXT;
        clearBarrier.dstAccess = VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
        Vk::BufferUtils::InsertBarrier(cmd, clearBarrier);
#else
        (void)cmd;
        (void)frameIndex;
#endif
    }

    void FrameStatisticsManager::EndFrame(VkCommandBuffer cmd, Scene* scene, uint32_t frameIndex) {
        if (!scene) return;

        VkBuffer dstBuf = _readbackBuffer.GetHandle(frameIndex);
        if (dstBuf == VK_NULL_HANDLE) return;

        auto drawData = scene->GetSceneDrawData();
        auto settings = scene->GetSettings();

        // Zero destination readback block first so skipped/null optional buffers read cleanly as 0
        Vk::BufferFillInfo clearDst{};
        clearDst.buffer = dstBuf;
        clearDst.offset = 0;
        clearDst.size = sizeof(GpuCullingReadback);
        clearDst.data = 0;
        Vk::BufferUtils::FillBuffer(cmd, clearDst);

        // Wait for all compute/task/mesh shader writes and previous transfers before copying to host readback
        Vk::GlobalBarrierInfo preCopyBarrier{};
        preCopyBarrier.srcStage =
            VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT |
            VK_PIPELINE_STAGE_2_TASK_SHADER_BIT_EXT |
            VK_PIPELINE_STAGE_2_MESH_SHADER_BIT_EXT |
            VK_PIPELINE_STAGE_2_TRANSFER_BIT;
        preCopyBarrier.srcAccess =
            VK_ACCESS_2_SHADER_WRITE_BIT |
            VK_ACCESS_2_TRANSFER_WRITE_BIT;
        preCopyBarrier.dstStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
        preCopyBarrier.dstAccess = VK_ACCESS_2_TRANSFER_READ_BIT | VK_ACCESS_2_TRANSFER_WRITE_BIT;
        Vk::BufferUtils::InsertGlobalBarrier(cmd, preCopyBarrier);

        auto copyField = [&](VkBuffer srcBuffer, VkDeviceSize srcOffset, VkDeviceSize dstOffset, VkDeviceSize size = sizeof(uint32_t)) {
            if (srcBuffer == VK_NULL_HANDLE) return;
            Vk::BufferCopyInfo copyInfo{};
            copyInfo.srcBuffer = srcBuffer;
            copyInfo.srcOffset = srcOffset;
            copyInfo.dstBuffer = dstBuf;
            copyInfo.dstOffset = dstOffset;
            copyInfo.size = size;
            Vk::BufferUtils::CopyBuffer(cmd, copyInfo);
        };

        // Light & Shadow visibility
        copyField(drawData->SpotLights.indirectBuffer.GetHandle(frameIndex), offsetof(VkDrawIndirectCommand, instanceCount), offsetof(GpuCullingReadback, spotVisibleLights));
        copyField(drawData->SpotLightShadow.visibleCountDispatchBuffer.GetHandle(frameIndex), 0, offsetof(GpuCullingReadback, spotVisibleShadowLights));
        copyField(drawData->SpotLightShadow.visibleMeshCountDispatchBuffer.GetHandle(frameIndex), 0, offsetof(GpuCullingReadback, spotVisibleShadowInstances));
        copyField(drawData->PointLights.indirectBuffer.GetHandle(frameIndex), offsetof(VkDrawIndirectCommand, instanceCount), offsetof(GpuCullingReadback, pointVisibleLights));
        copyField(drawData->PointLightShadow.visibleCountDispatchBuffer.GetHandle(frameIndex), 0, offsetof(GpuCullingReadback, pointVisibleShadowLights));
        copyField(drawData->PointLightShadow.visibleMeshCountDispatchBuffer.GetHandle(frameIndex), 0, offsetof(GpuCullingReadback, pointVisibleShadowInstances));

        // Chunk culling counts (Static BVH + Morton BVH)
        copyField(drawData->Chunks.mortonIndirectDrawBuffer.GetHandle(frameIndex), offsetof(VkDrawIndirectCommand, instanceCount), offsetof(GpuCullingReadback, mortonTotalChunks));
        copyField(drawData->Chunks.chunkIndirectDispatchBuffer.GetHandle(frameIndex), offsetof(VkDispatchIndirectCommand, x), offsetof(GpuCullingReadback, sceneStaticVisibleChunks));
        copyField(drawData->Chunks.mortonChunkVisibleIndirectDispatchBuffer.GetHandle(frameIndex), offsetof(VkDispatchIndirectCommand, x), offsetof(GpuCullingReadback, sceneMortonVisibleChunks));

        copyField(drawData->DirectionLightShadow.staticChunkDispatchBuffer.GetHandle(frameIndex), offsetof(VkDispatchIndirectCommand, x), offsetof(GpuCullingReadback, dirShadowStaticVisibleChunks));
        copyField(drawData->DirectionLightShadow.mortonChunkDispatchBuffer.GetHandle(frameIndex), offsetof(VkDispatchIndirectCommand, x), offsetof(GpuCullingReadback, dirShadowMortonVisibleChunks));

        copyField(drawData->SpotLightShadow.staticChunkDispatchBuffer.GetHandle(frameIndex), offsetof(VkDispatchIndirectCommand, x), offsetof(GpuCullingReadback, spotShadowStaticVisibleChunks));
        copyField(drawData->SpotLightShadow.mortonChunkDispatchBuffer.GetHandle(frameIndex), offsetof(VkDispatchIndirectCommand, x), offsetof(GpuCullingReadback, spotShadowMortonVisibleChunks));

        copyField(drawData->PointLightShadow.staticChunkDispatchBuffer.GetHandle(frameIndex), offsetof(VkDispatchIndirectCommand, x), offsetof(GpuCullingReadback, pointShadowStaticVisibleChunks));
        copyField(drawData->PointLightShadow.mortonChunkDispatchBuffer.GetHandle(frameIndex), offsetof(VkDispatchIndirectCommand, x), offsetof(GpuCullingReadback, pointShadowMortonVisibleChunks));

        // Forward+ active clusters
        copyField(drawData->ForwardPlus.clusterCountBuffer.GetHandle(frameIndex), 0, offsetof(GpuCullingReadback, forwardPlusOpaqueClusters));
        if (settings && ForwardPlusDrawGroup::UsesSeparatedTransparentClusters(settings->lighting.forwardPlusTechnique)) {
            copyField(drawData->ForwardPlus.transparentClusterCountBuffer.GetHandle(frameIndex), 0, offsetof(GpuCullingReadback, forwardPlusTransparentClusters));
        }

#ifndef SYN_DIST
        copyField(_gpuStatsBuffer.GetHandle(frameIndex), 0, offsetof(GpuCullingReadback, shaderCounters), sizeof(GpuFrameStats));
#endif

        Vk::BufferBarrierInfo transferToHostBarrier{};
        transferToHostBarrier.buffer = dstBuf;
        transferToHostBarrier.size = sizeof(GpuCullingReadback);
        transferToHostBarrier.srcStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
        transferToHostBarrier.srcAccess = VK_ACCESS_2_TRANSFER_WRITE_BIT;
        transferToHostBarrier.dstStage = VK_PIPELINE_STAGE_2_HOST_BIT;
        transferToHostBarrier.dstAccess = VK_ACCESS_2_HOST_READ_BIT;
        Vk::BufferUtils::InsertBarrier(cmd, transferToHostBarrier);

        _hasRecordedFrame[frameIndex] = true;
    }

    void FrameStatisticsManager::ResolveFrame(Scene* scene, uint32_t frameIndex, const std::vector<RenderPassStats>& gpuStats) {
        _gpuStatsPerFrame[frameIndex] = gpuStats;

        if (!scene) return;

        auto drawData = scene->GetSceneDrawData();
        auto settings = scene->GetSettings();
        auto& stats = _cpuStatsPerFrame[frameIndex];
        stats = RawCpuRenderStats{};

        GpuCullingReadback gpuReadback{};
        if (_hasRecordedFrame[frameIndex]) {
            if (auto mappedBuf = _readbackBuffer.GetMapped(frameIndex)) {
                if (void* ptr = mappedBuf->Map()) {
                    gpuReadback = *static_cast<GpuCullingReadback*>(ptr);
                    mappedBuf->Unmap();
                }
            }
        }

#ifndef SYN_DIST
        stats.gpuShaderCountersEnabled = true;
#else
        stats.gpuShaderCountersEnabled = false;
#endif

        // 1. Exact scene geometry & draw command summary (precomputed on rebuild/change in RenderSystem)
        stats.uniqueModels = drawData->Models.uniqueModelCount;
        stats.uniqueMeshes = drawData->Models.uniqueMeshCount;
        stats.totalModelEntities = drawData->Models.totalModelInstances;
        stats.totalMeshInstances = drawData->Models.totalMeshInstances;
        stats.totalMeshletInstances = drawData->Models.totalMeshletInstances;

        stats.activeTraditionalCommands = drawData->Models.activeTraditionalCount;
        stats.activeMeshletCommands = drawData->Models.activeMeshletCount;
        stats.totalAllocatedInstances = drawData->Models.totalAllocatedInstances;

        stats.maxPossibleVertices = drawData->Models.maxPossibleVertices;
        stats.maxPossibleIndices = drawData->Models.maxPossibleIndices;
        stats.maxPossibleTriangles = drawData->Models.maxPossibleTriangles;

        // 2. Lights & Shadows
        auto dirLightPool = scene->GetRegistry()->GetPool<DirectionLightComponent>();
        auto spotLightPool = scene->GetRegistry()->GetPool<SpotLightComponent>();
        auto pointLightPool = scene->GetRegistry()->GetPool<PointLightComponent>();

        stats.totalDirLights = static_cast<uint32_t>(dirLightPool ? dirLightPool->Size() : 0);
        stats.totalSpotLights = static_cast<uint32_t>(spotLightPool ? spotLightPool->Size() : 0);
        stats.totalPointLights = static_cast<uint32_t>(pointLightPool ? pointLightPool->Size() : 0);

        stats.visibleDirLights = drawData->DirectionLights.cmdTemplate.instanceCount;
        stats.visibleSpotLights = (settings->culling.spotLightCullingDevice == CullingDeviceType::GPU)
            ? gpuReadback.spotVisibleLights
            : drawData->SpotLights.cmdTemplate.instanceCount;
        stats.visiblePointLights = (settings->culling.pointLightCullingDevice == CullingDeviceType::GPU)
            ? gpuReadback.pointVisibleLights
            : drawData->PointLights.cmdTemplate.instanceCount;

        stats.shadowDirLights = drawData->DirectionLightShadow.visibleLightCount;
        stats.shadowSpotLights = (settings->culling.spotLightShadowCullingDevice == CullingDeviceType::GPU)
            ? gpuReadback.spotVisibleShadowLights
            : drawData->SpotLightShadow.visibleLightCount;
        stats.shadowPointLights = (settings->culling.pointLightShadowCullingDevice == CullingDeviceType::GPU)
            ? gpuReadback.pointVisibleShadowLights
            : drawData->PointLightShadow.visibleLightCount;

        stats.activeDirShadowCascades = stats.shadowDirLights * CASCADES_PER_LIGHT;
        stats.activeSpotShadowViews = stats.shadowSpotLights;
        stats.activePointShadowFaces = stats.shadowPointLights * POINT_SHADOW_MULTIPLIER;

        stats.maxDirVertices = stats.maxPossibleVertices * stats.activeDirShadowCascades;
        stats.maxSpotVertices = stats.maxPossibleVertices * stats.activeSpotShadowViews;
        stats.maxPointVertices = stats.maxPossibleVertices * stats.activePointShadowFaces;

        stats.maxDirTriangles = stats.maxPossibleTriangles * stats.activeDirShadowCascades;
        stats.maxSpotTriangles = stats.maxPossibleTriangles * stats.activeSpotShadowViews;
        stats.maxPointTriangles = stats.maxPossibleTriangles * stats.activePointShadowFaces;

        // 3. Chunk counts
        const uint32_t staticChunks = drawData->Chunks.chunkCounter.load(std::memory_order_relaxed);
        const uint32_t mortonChunks = gpuReadback.mortonTotalChunks;
        stats.sceneStaticChunkCount = staticChunks;
        stats.sceneMortonChunkCount = mortonChunks;

        auto fillGpuGeometryCounters = [](DomainCullingRawStats& dst, const GpuDomainCullingCounters& src) {
            dst.chunksCulledFrustum = src.chunksCulledFrustum;
            dst.chunksCulledHiz = src.chunksCulledHiz;
            dst.modelsCulledFrustum = src.modelsCulledFrustum;
            dst.modelsCulledHiz = src.modelsCulledHiz;
            dst.modelsCulledSmall = src.modelsCulledSmall;
            dst.meshesCulledFrustum = src.meshesCulledFrustum;
            dst.meshesCulledHiz = src.meshesCulledHiz;
            dst.meshesCulledSmall = src.meshesCulledSmall;
        };

        auto fillCpuGeometryCounters = [](DomainCullingRawStats& dst, const CpuDomainCullingCounters& src) {
            dst.chunksCulledFrustum = src.chunksCulledFrustum.load(std::memory_order_relaxed);
            dst.chunksCulledHiz = 0;
            dst.modelsCulledFrustum = src.modelsCulledFrustum.load(std::memory_order_relaxed);
            dst.modelsCulledHiz = 0;
            dst.modelsCulledSmall = 0;
            dst.meshesCulledFrustum = src.meshesCulledFrustum.load(std::memory_order_relaxed);
            dst.meshesCulledHiz = 0;
            dst.meshesCulledSmall = src.meshesCulledSmall.load(std::memory_order_relaxed);
        };

        auto fillGpuMeshletCounters = [](DomainCullingRawStats& dst, const GpuDomainCullingCounters& src) {
            dst.meshletsTested = src.meshletsTested;
            dst.meshletsSurviving = src.meshletsSurviving;
            dst.meshletsCulledCone = src.meshletsCulledCone;
            dst.meshletsCulledFrustum = src.meshletsCulledFrustum;
            dst.meshletsCulledHiz = src.meshletsCulledHiz;
            dst.taskWorkgroups = src.taskWorkgroups;
        };

        // 4. Main Scene Culling Funnel
        {
            auto& d = stats.sceneCulling;
            d.cullingDevice = settings->culling.geometryCullingDevice;
            d.spatialAcceleration = settings->culling.geometrySpatialAcceleration;
            if (d.cullingDevice == CullingDeviceType::CPU && d.spatialAcceleration == SpatialAccelerationType::MortonBvh) {
                d.spatialAcceleration = SpatialAccelerationType::None;
            }

            d.totalStaticChunks = staticChunks;
            d.totalMortonChunks = mortonChunks;
            d.totalModels = stats.totalModelEntities;
            d.totalMeshes = stats.totalMeshInstances;

            if (d.cullingDevice == CullingDeviceType::GPU) {
                d.visibleStaticChunks = (d.spatialAcceleration == SpatialAccelerationType::StaticBvh)
                    ? std::min(gpuReadback.sceneStaticVisibleChunks, staticChunks)
                    : 0u;
                d.visibleMortonChunks = (d.spatialAcceleration == SpatialAccelerationType::MortonBvh)
                    ? std::min(gpuReadback.sceneMortonVisibleChunks, mortonChunks)
                    : 0u;
                d.visibleModels = gpuReadback.shaderCounters.scene.visibleModels;
                d.visibleMeshes = gpuReadback.shaderCounters.scene.visibleMeshes;
                fillGpuGeometryCounters(d, gpuReadback.shaderCounters.scene);
            } else {
                const auto& cpu = drawData->CpuCullingStats.scene;
                d.visibleStaticChunks = (d.spatialAcceleration == SpatialAccelerationType::StaticBvh)
                    ? std::min(static_cast<uint32_t>(drawData->Chunks.visibleChunkCount.load(std::memory_order_relaxed)), staticChunks)
                    : 0u;
                d.visibleMortonChunks = 0u;

#ifndef SYN_DIST
                d.visibleModels = cpu.visibleModels.load(std::memory_order_relaxed);
                d.visibleMeshes = cpu.visibleMeshes.load(std::memory_order_relaxed);
                fillCpuGeometryCounters(d, cpu);
#else
                uint64_t cpuMeshes = 0;
                const size_t tradCount = std::min<size_t>(drawData->Models.activeTraditionalCount, drawData->Models.traditionalCmds.Size());
                for (size_t i = 0; i < tradCount; ++i) {
                    cpuMeshes += drawData->Models.traditionalCmds[i].instanceCount;
                }
                const size_t meshletCount = std::min<size_t>(drawData->Models.activeMeshletCount, drawData->Models.meshletCmds.Size());
                for (size_t i = 0; i < meshletCount; ++i) {
                    cpuMeshes += drawData->Models.meshletCmds[i].groupCountX;
                }
                d.visibleModels = stats.totalModelEntities;
                d.visibleMeshes = cpuMeshes;
                (void)cpu;
#endif
            }

            // Task/Mesh shaders always execute on GPU regardless of CPU/GPU culling device
            fillGpuMeshletCounters(d, gpuReadback.shaderCounters.scene);
        }

        // 5. Directional Light Shadow Culling Funnel
        {
            auto& d = stats.dirShadowCulling;
            d.cullingDevice = settings->culling.directionLightShadowCullingDevice;
            d.spatialAcceleration = settings->culling.directionLightShadowSpatialAcceleration;
            if (d.cullingDevice == CullingDeviceType::CPU && d.spatialAcceleration == SpatialAccelerationType::MortonBvh) {
                d.spatialAcceleration = SpatialAccelerationType::None;
            }

            const uint32_t cascadeViews = stats.activeDirShadowCascades;
            d.totalStaticChunks = staticChunks * cascadeViews;
            d.totalMortonChunks = mortonChunks * cascadeViews;
            d.totalModels = static_cast<uint64_t>(stats.totalModelEntities) * cascadeViews;
            d.totalMeshes = static_cast<uint64_t>(stats.totalMeshInstances) * cascadeViews;

            if (d.cullingDevice == CullingDeviceType::GPU) {
                d.visibleStaticChunks = (d.spatialAcceleration == SpatialAccelerationType::StaticBvh)
                    ? std::min(gpuReadback.dirShadowStaticVisibleChunks, d.totalStaticChunks)
                    : 0u;
                d.visibleMortonChunks = (d.spatialAcceleration == SpatialAccelerationType::MortonBvh)
                    ? std::min(gpuReadback.dirShadowMortonVisibleChunks, d.totalMortonChunks)
                    : 0u;
                d.visibleModels = gpuReadback.shaderCounters.dirShadow.visibleModels;
                d.visibleMeshes = gpuReadback.shaderCounters.dirShadow.visibleMeshes;
                fillGpuGeometryCounters(d, gpuReadback.shaderCounters.dirShadow);
            } else {
                const auto& cpu = drawData->CpuCullingStats.dirShadow;
#ifndef SYN_DIST
                d.visibleStaticChunks = (d.spatialAcceleration == SpatialAccelerationType::StaticBvh)
                    ? std::min(static_cast<uint32_t>(cpu.visibleChunks.load(std::memory_order_relaxed)), d.totalStaticChunks)
                    : 0u;
                d.visibleModels = cpu.visibleModels.load(std::memory_order_relaxed);
                d.visibleMeshes = cpu.visibleMeshes.load(std::memory_order_relaxed);
                fillCpuGeometryCounters(d, cpu);
#else
                d.visibleStaticChunks = (d.spatialAcceleration == SpatialAccelerationType::StaticBvh)
                    ? std::min(drawData->DirectionLightShadow.visibleChunkCount.load(std::memory_order_relaxed), d.totalStaticChunks)
                    : 0u;
                uint64_t cpuMeshes = 0;
                const size_t tradCount = std::min<size_t>(drawData->Models.activeTraditionalCount, drawData->DirectionLightShadow.traditionalCmds.Size());
                for (size_t i = 0; i < tradCount; ++i) {
                    cpuMeshes += drawData->DirectionLightShadow.traditionalCmds[i].instanceCount;
                }
                const size_t meshletCount = std::min<size_t>(drawData->Models.activeMeshletCount, drawData->DirectionLightShadow.meshletCmds.Size());
                for (size_t i = 0; i < meshletCount; ++i) {
                    cpuMeshes += drawData->DirectionLightShadow.meshletCmds[i].groupCountX;
                }
                d.visibleModels = static_cast<uint64_t>(stats.totalModelEntities) * cascadeViews;
                d.visibleMeshes = cpuMeshes;
                (void)cpu;
#endif
            }

            fillGpuMeshletCounters(d, gpuReadback.shaderCounters.dirShadow);
        }

        // 6. Spot Light Shadow Culling Funnel
        {
            auto& d = stats.spotShadowCulling;
            const bool spotShadowUsesCpu =
                (settings->culling.spotLightCullingDevice == CullingDeviceType::CPU &&
                 settings->culling.spotLightShadowCullingDevice == CullingDeviceType::CPU);
            d.cullingDevice = spotShadowUsesCpu ? CullingDeviceType::CPU : CullingDeviceType::GPU;
            d.spatialAcceleration = settings->culling.spotLightShadowSpatialAcceleration;
            if (spotShadowUsesCpu && d.spatialAcceleration == SpatialAccelerationType::MortonBvh) {
                d.spatialAcceleration = SpatialAccelerationType::None;
            }

            const uint32_t views = stats.activeSpotShadowViews;
            d.totalStaticChunks = staticChunks * views;
            d.totalMortonChunks = mortonChunks * views;
            d.totalModels = static_cast<uint64_t>(stats.totalModelEntities) * views;
            d.totalMeshes = static_cast<uint64_t>(stats.totalMeshInstances) * views;

            if (!spotShadowUsesCpu) {
                d.visibleStaticChunks = (d.spatialAcceleration == SpatialAccelerationType::StaticBvh)
                    ? std::min(gpuReadback.spotShadowStaticVisibleChunks, d.totalStaticChunks)
                    : 0u;
                d.visibleMortonChunks = (d.spatialAcceleration == SpatialAccelerationType::MortonBvh)
                    ? std::min(gpuReadback.spotShadowMortonVisibleChunks, d.totalMortonChunks)
                    : 0u;
                d.visibleModels = gpuReadback.shaderCounters.spotShadow.visibleModels;
                d.visibleMeshes = gpuReadback.spotVisibleShadowInstances;
                fillGpuGeometryCounters(d, gpuReadback.shaderCounters.spotShadow);
            } else {
                const auto& cpu = drawData->CpuCullingStats.spotShadow;
#ifndef SYN_DIST
                d.visibleStaticChunks = (d.spatialAcceleration == SpatialAccelerationType::StaticBvh)
                    ? std::min(static_cast<uint32_t>(cpu.visibleChunks.load(std::memory_order_relaxed)), d.totalStaticChunks)
                    : 0u;
                d.visibleModels = cpu.visibleModels.load(std::memory_order_relaxed);
                d.visibleMeshes = cpu.visibleMeshes.load(std::memory_order_relaxed);
                fillCpuGeometryCounters(d, cpu);
#else
                d.visibleStaticChunks = (d.spatialAcceleration == SpatialAccelerationType::StaticBvh)
                    ? std::min(drawData->SpotLightShadow.visibleChunkCount.load(std::memory_order_relaxed), d.totalStaticChunks)
                    : 0u;
                d.visibleModels = static_cast<uint64_t>(stats.totalModelEntities) * views;
                d.visibleMeshes = drawData->SpotLightShadow.appendedInstanceCount.load(std::memory_order_relaxed);
                (void)cpu;
#endif
            }

            fillGpuMeshletCounters(d, gpuReadback.shaderCounters.spotShadow);
        }

        // 7. Point Light Shadow Culling Funnel
        {
            auto& d = stats.pointShadowCulling;
            const bool pointShadowUsesCpu =
                (settings->culling.pointLightCullingDevice == CullingDeviceType::CPU &&
                 settings->culling.pointLightShadowCullingDevice == CullingDeviceType::CPU);
            d.cullingDevice = pointShadowUsesCpu ? CullingDeviceType::CPU : CullingDeviceType::GPU;
            d.spatialAcceleration = settings->culling.pointLightShadowSpatialAcceleration;
            if (pointShadowUsesCpu && d.spatialAcceleration == SpatialAccelerationType::MortonBvh) {
                d.spatialAcceleration = SpatialAccelerationType::None;
            }

            const uint32_t lights = stats.shadowPointLights;
            const uint32_t faces = stats.activePointShadowFaces;
            d.totalStaticChunks = staticChunks * lights;
            d.totalMortonChunks = mortonChunks * lights;
            d.totalModels = static_cast<uint64_t>(stats.totalModelEntities) * lights;
            d.totalMeshes = static_cast<uint64_t>(stats.totalMeshInstances) * faces;

            if (!pointShadowUsesCpu) {
                d.visibleStaticChunks = (d.spatialAcceleration == SpatialAccelerationType::StaticBvh)
                    ? std::min(gpuReadback.pointShadowStaticVisibleChunks, d.totalStaticChunks)
                    : 0u;
                d.visibleMortonChunks = (d.spatialAcceleration == SpatialAccelerationType::MortonBvh)
                    ? std::min(gpuReadback.pointShadowMortonVisibleChunks, d.totalMortonChunks)
                    : 0u;
                d.visibleModels = gpuReadback.shaderCounters.pointShadow.visibleModels;
                d.visibleMeshes = gpuReadback.pointVisibleShadowInstances;
                fillGpuGeometryCounters(d, gpuReadback.shaderCounters.pointShadow);
            } else {
                const auto& cpu = drawData->CpuCullingStats.pointShadow;
#ifndef SYN_DIST
                d.visibleStaticChunks = (d.spatialAcceleration == SpatialAccelerationType::StaticBvh)
                    ? std::min(static_cast<uint32_t>(cpu.visibleChunks.load(std::memory_order_relaxed)), d.totalStaticChunks)
                    : 0u;
                d.visibleModels = cpu.visibleModels.load(std::memory_order_relaxed);
                d.visibleMeshes = cpu.visibleMeshes.load(std::memory_order_relaxed);
                fillCpuGeometryCounters(d, cpu);
#else
                d.visibleStaticChunks = (d.spatialAcceleration == SpatialAccelerationType::StaticBvh)
                    ? std::min(drawData->PointLightShadow.visibleChunkCount.load(std::memory_order_relaxed), d.totalStaticChunks)
                    : 0u;
                d.visibleModels = static_cast<uint64_t>(stats.totalModelEntities) * lights;
                d.visibleMeshes = drawData->PointLightShadow.appendedInstanceCount.load(std::memory_order_relaxed);
                (void)cpu;
#endif
            }

            fillGpuMeshletCounters(d, gpuReadback.shaderCounters.pointShadow);
        }

        // 8. Forward+ Clustering
        stats.isForwardPlusPipeline = (settings->lighting.pipelineType == PipelineType::ForwardPlus);
        stats.forwardPlusOpaqueEnabled = settings->lighting.enableForwardPlusOpaqueClustering;
        stats.forwardPlusTransparentEnabled = settings->lighting.enableForwardPlusTransparentClustering;
        stats.forwardPlusSeparatedTransparent = ForwardPlusDrawGroup::UsesSeparatedTransparentClusters(settings->lighting.forwardPlusTechnique);
        stats.forwardPlusOpaqueMaxClusters = drawData->ForwardPlus.maxClusters;
        stats.forwardPlusOpaqueClusters = stats.isForwardPlusPipeline
            ? std::min(gpuReadback.forwardPlusOpaqueClusters, stats.forwardPlusOpaqueMaxClusters)
            : 0u;
        if (stats.forwardPlusSeparatedTransparent) {
            stats.forwardPlusTransparentMaxClusters = drawData->ForwardPlus.transparentMaxClusters;
            stats.forwardPlusTransparentClusters = stats.isForwardPlusPipeline
                ? std::min(gpuReadback.forwardPlusTransparentClusters, stats.forwardPlusTransparentMaxClusters)
                : 0u;
        } else {
            stats.forwardPlusTransparentMaxClusters = stats.forwardPlusOpaqueMaxClusters;
            stats.forwardPlusTransparentClusters = stats.forwardPlusOpaqueClusters;
        }
    }

    const RawCpuRenderStats& FrameStatisticsManager::GetCpuStats(uint32_t frameIndex) const {
        return _cpuStatsPerFrame[frameIndex];
    }

    const std::vector<RenderPassStats>& FrameStatisticsManager::GetGpuStats(uint32_t frameIndex) const {
        return _gpuStatsPerFrame[frameIndex];
    }
}
