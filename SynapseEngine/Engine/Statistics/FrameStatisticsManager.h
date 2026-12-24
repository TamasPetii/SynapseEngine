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
#include "Engine/SynApi.h"
#include "Engine/Statistics/IRenderStatCollector.h"
#include "Engine/Scene/Settings/CullingSettings.h"
#include "Engine/Utils/RenderBuffer.h"
#include "Engine/Shaders/Includes/Common/GpuFrameStats.glsl"
#include <vector>
#include <cstdint>

namespace Syn
{
    class Scene;

    struct SYN_API DomainCullingRawStats {
        SpatialAccelerationType spatialAcceleration = SpatialAccelerationType::None;
        CullingDeviceType cullingDevice = CullingDeviceType::GPU;

        uint32_t totalStaticChunks = 0;
        uint32_t visibleStaticChunks = 0;
        uint32_t totalMortonChunks = 0;
        uint32_t visibleMortonChunks = 0;
        uint64_t chunksCulledFrustum = 0;
        uint64_t chunksCulledHiz = 0;

        uint64_t totalModels = 0;
        uint64_t visibleModels = 0;
        uint64_t modelsCulledFrustum = 0;
        uint64_t modelsCulledHiz = 0;
        uint64_t modelsCulledSmall = 0;

        uint64_t totalMeshes = 0;
        uint64_t visibleMeshes = 0;
        uint64_t meshesCulledFrustum = 0;
        uint64_t meshesCulledHiz = 0;
        uint64_t meshesCulledSmall = 0;

        uint64_t meshletsTested = 0;
        uint64_t meshletsSurviving = 0;
        uint64_t meshletsCulledCone = 0;
        uint64_t meshletsCulledFrustum = 0;
        uint64_t meshletsCulledHiz = 0;
        uint64_t taskWorkgroups = 0;
    };

    struct SYN_API RawCpuRenderStats {
        // Exact unpadded scene resources
        uint32_t uniqueModels = 0;
        uint32_t uniqueMeshes = 0;
        uint32_t totalModelEntities = 0;
        uint32_t totalMeshInstances = 0;
        uint32_t totalMeshletInstances = 0;

        uint32_t activeTraditionalCommands = 0;
        uint32_t activeMeshletCommands = 0;
        uint32_t totalAllocatedInstances = 0;

        uint64_t maxPossibleVertices = 0;
        uint64_t maxPossibleIndices = 0;
        uint64_t maxPossibleTriangles = 0;

        // Per-domain culling funnel (read back from GPU buffers + lightweight shader counters)
        DomainCullingRawStats sceneCulling;
        DomainCullingRawStats dirShadowCulling;
        DomainCullingRawStats pointShadowCulling;
        DomainCullingRawStats spotShadowCulling;

        // Scene-wide chunk structure counts
        uint32_t sceneStaticChunkCount = 0;
        uint32_t sceneMortonChunkCount = 0;

        // Lights & Shadows
        uint32_t totalDirLights = 0;
        uint32_t totalSpotLights = 0;
        uint32_t totalPointLights = 0;

        uint32_t visibleDirLights = 0;
        uint32_t visibleSpotLights = 0;
        uint32_t visiblePointLights = 0;

        uint32_t shadowDirLights = 0;
        uint32_t shadowSpotLights = 0;
        uint32_t shadowPointLights = 0;

        uint32_t activeDirShadowCascades = 0;
        uint32_t activeSpotShadowViews = 0;
        uint32_t activePointShadowFaces = 0;

        uint64_t maxDirVertices = 0;
        uint64_t maxSpotVertices = 0;
        uint64_t maxPointVertices = 0;

        uint64_t maxDirTriangles = 0;
        uint64_t maxSpotTriangles = 0;
        uint64_t maxPointTriangles = 0;

        // Forward+ Clustering
        bool isForwardPlusPipeline = false;
        bool forwardPlusOpaqueEnabled = false;
        bool forwardPlusTransparentEnabled = false;
        bool forwardPlusSeparatedTransparent = false;
        uint32_t forwardPlusOpaqueClusters = 0;
        uint32_t forwardPlusOpaqueMaxClusters = 0;
        uint32_t forwardPlusTransparentClusters = 0;
        uint32_t forwardPlusTransparentMaxClusters = 0;

        bool gpuShaderCountersEnabled = false;
    };

    struct SYN_API GpuCullingReadback {
        // Light & shadow visibility counts
        uint32_t spotVisibleLights = 0;
        uint32_t spotVisibleShadowLights = 0;
        uint32_t spotVisibleShadowInstances = 0;
        uint32_t pointVisibleLights = 0;
        uint32_t pointVisibleShadowLights = 0;
        uint32_t pointVisibleShadowInstances = 0;

        // Chunk culling counts
        uint32_t mortonTotalChunks = 0;
        uint32_t sceneStaticVisibleChunks = 0;
        uint32_t sceneMortonVisibleChunks = 0;
        uint32_t dirShadowStaticVisibleChunks = 0;
        uint32_t dirShadowMortonVisibleChunks = 0;
        uint32_t spotShadowStaticVisibleChunks = 0;
        uint32_t spotShadowMortonVisibleChunks = 0;
        uint32_t pointShadowStaticVisibleChunks = 0;
        uint32_t pointShadowMortonVisibleChunks = 0;

        // Forward+ cluster counts
        uint32_t forwardPlusOpaqueClusters = 0;
        uint32_t forwardPlusTransparentClusters = 0;
        uint32_t _pad0 = 0;

        // Shader atomic counters (compiled out in SYN_DIST)
        GpuFrameStats shaderCounters{};
    };

    class SYN_API FrameStatisticsManager {
    public:
        explicit FrameStatisticsManager(uint32_t framesInFlight);

        void ResolveFrame(Scene* scene, uint32_t frameIndex, const std::vector<RenderPassStats>& gpuStats);
        void BeginFrame(VkCommandBuffer cmd, uint32_t frameIndex);
        void EndFrame(VkCommandBuffer cmd, Scene* scene, uint32_t frameIndex);

        VkDeviceAddress GetGpuStatsBufferAddress(uint32_t frameIndex) const;

        const RawCpuRenderStats& GetCpuStats(uint32_t frameIndex) const;
        const std::vector<RenderPassStats>& GetGpuStats(uint32_t frameIndex) const;
    private:
        RenderBuffer _readbackBuffer;
        RenderBuffer _gpuStatsBuffer;

        std::vector<bool> _hasRecordedFrame;
        std::vector<RawCpuRenderStats> _cpuStatsPerFrame;
        std::vector<std::vector<RenderPassStats>> _gpuStatsPerFrame;
    };
}
