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
#include "Engine/Statistics/IRenderStatCollector.h"
#include "Engine/Scene/Settings/CullingSettings.h"
#include <cstdint>
#include <string>
#include <vector>

namespace Syn
{
    enum class StatCategory {
        All,
        Scene,
        DirectionalShadow,
        PointShadow,
        SpotShadow
    };

    enum class StatSortMode {
        ExecutionOrder,
        NameAsc,
        NameDesc,
        TrianglesAsc,
        TrianglesDesc,
        FragmentsAsc,
        FragmentsDesc
    };

    struct CullingStageStat {
        uint64_t total = 0;
        uint64_t visible = 0;
        uint64_t culled = 0;
        uint64_t culledFrustum = 0;
        uint64_t culledHiz = 0;
        uint64_t culledCone = 0;
        uint64_t culledSmall = 0;
        double survivalPct = 0.0;
        double culledPct = 0.0;
        bool active = false;
    };

    struct DomainCullingOverview {
        SpatialAccelerationType spatialAcceleration = SpatialAccelerationType::None;
        CullingDeviceType cullingDevice = CullingDeviceType::GPU;
        bool mixedSpatialModes = false;
        bool shaderCountersEnabled = false;

        CullingStageStat staticChunks;
        CullingStageStat mortonChunks;
        CullingStageStat activeChunks;

        CullingStageStat models;
        CullingStageStat meshes;
        CullingStageStat meshlets;
    };

    struct SceneResourceOverview {
        uint32_t uniqueModels = 0;
        uint32_t uniqueMeshes = 0;
        uint32_t totalModelEntities = 0;
        uint32_t totalMeshInstances = 0;
        uint32_t totalMeshletInstances = 0;

        uint32_t traditionalDrawCommands = 0;
        uint32_t meshletDrawCommands = 0;
        uint32_t totalDrawCommands = 0;
        uint32_t totalAllocatedInstances = 0;

        uint32_t staticChunkCount = 0;
        uint32_t mortonChunkCount = 0;

        uint64_t maxPossibleVertices = 0;
        uint64_t maxPossibleIndices = 0;
        uint64_t maxPossibleTriangles = 0;
    };

    struct LightOverview {
        uint32_t totalLights = 0;
        uint32_t visibleLights = 0;
        uint32_t shadowCastingLights = 0;
        uint32_t activeShadowViews = 0;
    };

    struct ForwardPlusOverview {
        bool pipelineActive = false;
        bool opaqueEnabled = false;
        bool transparentEnabled = false;
        bool separatedTransparent = false;
        uint32_t opaqueActiveClusters = 0;
        uint32_t opaqueMaxClusters = 0;
        uint32_t transparentActiveClusters = 0;
        uint32_t transparentMaxClusters = 0;
    };

    struct UiStatGroup {
        std::string name;
        uint64_t inputAssemblyVertices = 0;
        uint64_t inputAssemblyPrimitives = 0;
        uint64_t vertexShaderInvocations = 0;
        uint64_t fragmentShaderInvocations = 0;
        uint64_t clippingInvocations = 0;
        uint64_t clippingPrimitives = 0;
        std::vector<RenderPassStats> passes;
    };

    struct StatisticsState {
        StatCategory activeCategory = StatCategory::All;
        StatSortMode sortMode = StatSortMode::ExecutionOrder;

        bool isPaused = false;
        float refreshIntervalSec = 0.25f;
        std::string searchQuery = "";

        DomainCullingOverview culling;
        SceneResourceOverview resources;
        LightOverview lights;
        ForwardPlusOverview forwardPlus;

        std::vector<UiStatGroup> groupedGpuStats;

        uint64_t totalInputVertices = 0;
        uint64_t totalInputPrimitives = 0;
        uint64_t totalVSInvocations = 0;
        uint64_t totalFSInvocations = 0;
        uint64_t totalTaskWorkgroups = 0;
        uint64_t totalTaskInvocations = 0;
        uint64_t totalMeshWorkgroups = 0;
        uint64_t totalMeshInvocations = 0;
        uint64_t totalClippingInvocations = 0;
        uint64_t totalClippingPrimitives = 0;
    };
}
