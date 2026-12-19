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

#include "StatisticsViewModel.h"
#include "Engine/ServiceLocator.h"
#include "Engine/FrameContext.h"
#include "Engine/Render/PassGroupNames.h"
#include <algorithm>
#include <cctype>
#include <format>
#include <sstream>
#include <unordered_map>

namespace Syn {

    const StatisticsState& StatisticsViewModel::GetState() const {
        return _state;
    }

    const char* StatisticsViewModel::GetCategoryName(StatCategory category) {
        switch (category) {
        case StatCategory::All:               return "All Domains";
        case StatCategory::Scene:             return "Main Scene";
        case StatCategory::DirectionalShadow: return "Directional Shadows";
        case StatCategory::PointShadow:       return "Point Shadows";
        case StatCategory::SpotShadow:        return "Spot Shadows";
        default:                              return "Unknown";
        }
    }

    CullingStageStat StatisticsViewModel::MakeStage(uint64_t total, uint64_t visible, bool active) {
        CullingStageStat stage{};
        stage.total = total;
        stage.visible = visible;
        stage.culled = (total > visible) ? (total - visible) : 0ull;
        stage.active = active;

        if (total > 0) {
            if (visible == 0) {
                stage.survivalPct = 0.0;
                stage.culledPct = 100.0;
            } else if (visible >= total) {
                stage.survivalPct = 100.0;
                stage.culledPct = 0.0;
            } else {
                stage.survivalPct = (static_cast<double>(visible) / static_cast<double>(total)) * 100.0;
                stage.culledPct = (static_cast<double>(stage.culled) / static_cast<double>(total)) * 100.0;
            }
        }
        return stage;
    }

    void StatisticsViewModel::SyncWithEngine() {
        auto frameCtx = ServiceLocator::Get<FrameContext>();
        auto statsManager = ServiceLocator::Get<FrameStatisticsManager>();
        if (!frameCtx || !statsManager) return;

        if (_state.isPaused && _hasRefreshedOnce) {
            return;
        }

        const auto now = std::chrono::steady_clock::now();
        if (_hasRefreshedOnce && _state.refreshIntervalSec > 0.001f) {
            const float elapsedSec = std::chrono::duration<float>(now - _lastRefreshTime).count();
            if (elapsedSec < _state.refreshIntervalSec) {
                return;
            }
        }

        _lastRefreshTime = now;
        _hasRefreshedOnce = true;

        const uint32_t prevFrame = (frameCtx->currentFrameIndex + frameCtx->framesInFlight - 1) % frameCtx->framesInFlight;
        _lastRawCpuStats = statsManager->GetCpuStats(prevFrame);
        _lastRawStats = statsManager->GetGpuStats(prevFrame);

        RebuildState();
    }

    void StatisticsViewModel::RebuildState() {
        PopulateCullingOverview();
        PopulatePassStats(_lastRawStats);
    }

    void StatisticsViewModel::PopulateCullingOverview() {
        const auto& raw = _lastRawCpuStats;

        // 1. Scene-wide resource totals
        auto& res = _state.resources;
        res = SceneResourceOverview{};
        res.uniqueModels = raw.uniqueModels;
        res.uniqueMeshes = raw.uniqueMeshes;
        res.totalModelEntities = raw.totalModelEntities;
        res.totalMeshInstances = raw.totalMeshInstances;
        res.totalMeshletInstances = raw.totalMeshletInstances;
        res.traditionalDrawCommands = raw.activeTraditionalCommands;
        res.meshletDrawCommands = raw.activeMeshletCommands;
        res.totalDrawCommands = raw.activeTraditionalCommands + raw.activeMeshletCommands;
        res.totalAllocatedInstances = raw.totalAllocatedInstances;
        res.staticChunkCount = raw.sceneStaticChunkCount;
        res.mortonChunkCount = raw.sceneMortonChunkCount;
        res.maxPossibleIndices = raw.maxPossibleIndices;

        // 2. Forward+ clustering
        auto& fp = _state.forwardPlus;
        fp.pipelineActive = raw.isForwardPlusPipeline;
        fp.opaqueEnabled = raw.forwardPlusOpaqueEnabled;
        fp.transparentEnabled = raw.forwardPlusTransparentEnabled;
        fp.separatedTransparent = raw.forwardPlusSeparatedTransparent;
        fp.opaqueActiveClusters = raw.forwardPlusOpaqueClusters;
        fp.opaqueMaxClusters = raw.forwardPlusOpaqueMaxClusters;
        fp.transparentActiveClusters = raw.forwardPlusTransparentClusters;
        fp.transparentMaxClusters = raw.forwardPlusTransparentMaxClusters;

        // 3. Domain-scoped Lights, Max Geometry, and Culling Funnel
        auto& lights = _state.lights;
        lights = LightOverview{};

        auto& cull = _state.culling;
        cull = DomainCullingOverview{};
        cull.shaderCountersEnabled = raw.gpuShaderCountersEnabled;

        constexpr uint64_t kTaskMeshWorkgroupSize = 32ull;
        _state.totalTaskWorkgroups = 0;
        _state.totalTaskInvocations = 0;
        _state.totalMeshWorkgroups = 0;
        _state.totalMeshInvocations = 0;

        auto assignSingleDomain = [&](const DomainCullingRawStats& d) {
            cull.spatialAcceleration = d.spatialAcceleration;
            cull.cullingDevice = d.cullingDevice;
            cull.mixedSpatialModes = false;

            const bool staticActive = (d.spatialAcceleration == SpatialAccelerationType::StaticBvh);
            const bool mortonActive = (d.spatialAcceleration == SpatialAccelerationType::MortonBvh);

            cull.staticChunks = MakeStage(d.totalStaticChunks, d.visibleStaticChunks, staticActive);
            cull.mortonChunks = MakeStage(d.totalMortonChunks, d.visibleMortonChunks, mortonActive);

            if (staticActive) {
                cull.staticChunks.culledFrustum = d.chunksCulledFrustum;
                cull.staticChunks.culledHiz = d.chunksCulledHiz;
                cull.activeChunks = cull.staticChunks;
            } else if (mortonActive) {
                cull.mortonChunks.culledFrustum = d.chunksCulledFrustum;
                cull.mortonChunks.culledHiz = d.chunksCulledHiz;
                cull.activeChunks = cull.mortonChunks;
            } else {
                cull.activeChunks = MakeStage(0, 0, false);
            }

            cull.models = MakeStage(d.totalModels, d.visibleModels, d.totalModels > 0);
            cull.models.culledFrustum = d.modelsCulledFrustum;
            cull.models.culledHiz = d.modelsCulledHiz;
            cull.models.culledSmall = d.modelsCulledSmall;

            cull.meshes = MakeStage(d.totalMeshes, d.visibleMeshes, d.totalMeshes > 0);
            cull.meshes.culledFrustum = d.meshesCulledFrustum;
            cull.meshes.culledHiz = d.meshesCulledHiz;
            cull.meshes.culledSmall = d.meshesCulledSmall;

            cull.meshlets = MakeStage(d.meshletsTested, d.meshletsSurviving, d.meshletsTested > 0);
            cull.meshlets.culledCone = d.meshletsCulledCone;
            cull.meshlets.culledFrustum = d.meshletsCulledFrustum;
            cull.meshlets.culledHiz = d.meshletsCulledHiz;

            _state.totalTaskWorkgroups = d.taskWorkgroups;
            _state.totalTaskInvocations = d.taskWorkgroups * kTaskMeshWorkgroupSize;
            _state.totalMeshWorkgroups = d.meshletsSurviving;
            _state.totalMeshInvocations = d.meshletsSurviving * kTaskMeshWorkgroupSize;
        };

        switch (_state.activeCategory) {
        case StatCategory::All: {
            lights.totalLights = raw.totalDirLights + raw.totalSpotLights + raw.totalPointLights;
            lights.visibleLights = raw.visibleDirLights + raw.visibleSpotLights + raw.visiblePointLights;
            lights.shadowCastingLights = raw.shadowDirLights + raw.shadowSpotLights + raw.shadowPointLights;
            lights.activeShadowViews = raw.activeDirShadowCascades + raw.activeSpotShadowViews + raw.activePointShadowFaces;

            res.maxPossibleVertices = raw.maxPossibleVertices + raw.maxDirVertices + raw.maxSpotVertices + raw.maxPointVertices;
            res.maxPossibleTriangles = raw.maxPossibleTriangles + raw.maxDirTriangles + raw.maxSpotTriangles + raw.maxPointTriangles;

            const DomainCullingRawStats* domains[4] = {
                &raw.sceneCulling,
                &raw.dirShadowCulling,
                &raw.pointShadowCulling,
                &raw.spotShadowCulling
            };

            uint64_t staticTotal = 0, staticVis = 0, staticFrustum = 0, staticHiz = 0;
            uint64_t mortonTotal = 0, mortonVis = 0, mortonFrustum = 0, mortonHiz = 0;
            uint64_t activeChunkTotal = 0, activeChunkVis = 0, activeChunkFrustum = 0, activeChunkHiz = 0;
            uint64_t modelsTotal = 0, modelsVis = 0, modelsFrustum = 0, modelsHiz = 0, modelsSmall = 0;
            uint64_t meshesTotal = 0, meshesVis = 0, meshesFrustum = 0, meshesHiz = 0, meshesSmall = 0;
            uint64_t mlTested = 0, mlSurv = 0, mlCone = 0, mlFrustum = 0, mlHiz = 0, taskWgs = 0;

            bool anyStatic = false;
            bool anyMorton = false;
            SpatialAccelerationType firstMode = domains[0]->spatialAcceleration;
            bool mixed = false;

            for (const auto* d : domains) {
                if (d->spatialAcceleration != firstMode) mixed = true;

                if (d->spatialAcceleration == SpatialAccelerationType::StaticBvh) {
                    anyStatic = true;
                    staticTotal += d->totalStaticChunks;
                    staticVis += d->visibleStaticChunks;
                    staticFrustum += d->chunksCulledFrustum;
                    staticHiz += d->chunksCulledHiz;
                    activeChunkTotal += d->totalStaticChunks;
                    activeChunkVis += d->visibleStaticChunks;
                    activeChunkFrustum += d->chunksCulledFrustum;
                    activeChunkHiz += d->chunksCulledHiz;
                } else if (d->spatialAcceleration == SpatialAccelerationType::MortonBvh) {
                    anyMorton = true;
                    mortonTotal += d->totalMortonChunks;
                    mortonVis += d->visibleMortonChunks;
                    mortonFrustum += d->chunksCulledFrustum;
                    mortonHiz += d->chunksCulledHiz;
                    activeChunkTotal += d->totalMortonChunks;
                    activeChunkVis += d->visibleMortonChunks;
                    activeChunkFrustum += d->chunksCulledFrustum;
                    activeChunkHiz += d->chunksCulledHiz;
                }

                modelsTotal += d->totalModels;
                modelsVis += d->visibleModels;
                modelsFrustum += d->modelsCulledFrustum;
                modelsHiz += d->modelsCulledHiz;
                modelsSmall += d->modelsCulledSmall;

                meshesTotal += d->totalMeshes;
                meshesVis += d->visibleMeshes;
                meshesFrustum += d->meshesCulledFrustum;
                meshesHiz += d->meshesCulledHiz;
                meshesSmall += d->meshesCulledSmall;

                mlTested += d->meshletsTested;
                mlSurv += d->meshletsSurviving;
                mlCone += d->meshletsCulledCone;
                mlFrustum += d->meshletsCulledFrustum;
                mlHiz += d->meshletsCulledHiz;
                taskWgs += d->taskWorkgroups;
            }

            cull.spatialAcceleration = firstMode;
            cull.cullingDevice = raw.sceneCulling.cullingDevice;
            cull.mixedSpatialModes = mixed;

            cull.staticChunks = MakeStage(staticTotal, staticVis, anyStatic);
            cull.staticChunks.culledFrustum = staticFrustum;
            cull.staticChunks.culledHiz = staticHiz;

            cull.mortonChunks = MakeStage(mortonTotal, mortonVis, anyMorton);
            cull.mortonChunks.culledFrustum = mortonFrustum;
            cull.mortonChunks.culledHiz = mortonHiz;

            cull.activeChunks = MakeStage(activeChunkTotal, activeChunkVis, anyStatic || anyMorton);
            cull.activeChunks.culledFrustum = activeChunkFrustum;
            cull.activeChunks.culledHiz = activeChunkHiz;

            cull.models = MakeStage(modelsTotal, modelsVis, modelsTotal > 0);
            cull.models.culledFrustum = modelsFrustum;
            cull.models.culledHiz = modelsHiz;
            cull.models.culledSmall = modelsSmall;

            cull.meshes = MakeStage(meshesTotal, meshesVis, meshesTotal > 0);
            cull.meshes.culledFrustum = meshesFrustum;
            cull.meshes.culledHiz = meshesHiz;
            cull.meshes.culledSmall = meshesSmall;

            cull.meshlets = MakeStage(mlTested, mlSurv, mlTested > 0);
            cull.meshlets.culledCone = mlCone;
            cull.meshlets.culledFrustum = mlFrustum;
            cull.meshlets.culledHiz = mlHiz;

            _state.totalTaskWorkgroups = taskWgs;
            _state.totalTaskInvocations = taskWgs * kTaskMeshWorkgroupSize;
            _state.totalMeshWorkgroups = mlSurv;
            _state.totalMeshInvocations = mlSurv * kTaskMeshWorkgroupSize;
            break;
        }
        case StatCategory::Scene: {
            lights.totalLights = raw.totalDirLights + raw.totalSpotLights + raw.totalPointLights;
            lights.visibleLights = raw.visibleDirLights + raw.visibleSpotLights + raw.visiblePointLights;
            lights.shadowCastingLights = raw.shadowDirLights + raw.shadowSpotLights + raw.shadowPointLights;
            lights.activeShadowViews = 0;

            res.maxPossibleVertices = raw.maxPossibleVertices;
            res.maxPossibleTriangles = raw.maxPossibleTriangles;
            assignSingleDomain(raw.sceneCulling);
            break;
        }
        case StatCategory::DirectionalShadow: {
            lights.totalLights = raw.totalDirLights;
            lights.visibleLights = raw.visibleDirLights;
            lights.shadowCastingLights = raw.shadowDirLights;
            lights.activeShadowViews = raw.activeDirShadowCascades;

            res.maxPossibleVertices = raw.maxDirVertices;
            res.maxPossibleTriangles = raw.maxDirTriangles;
            assignSingleDomain(raw.dirShadowCulling);
            break;
        }
        case StatCategory::PointShadow: {
            lights.totalLights = raw.totalPointLights;
            lights.visibleLights = raw.visiblePointLights;
            lights.shadowCastingLights = raw.shadowPointLights;
            lights.activeShadowViews = raw.activePointShadowFaces;

            res.maxPossibleVertices = raw.maxPointVertices;
            res.maxPossibleTriangles = raw.maxPointTriangles;
            assignSingleDomain(raw.pointShadowCulling);
            break;
        }
        case StatCategory::SpotShadow: {
            lights.totalLights = raw.totalSpotLights;
            lights.visibleLights = raw.visibleSpotLights;
            lights.shadowCastingLights = raw.shadowSpotLights;
            lights.activeShadowViews = raw.activeSpotShadowViews;

            res.maxPossibleVertices = raw.maxSpotVertices;
            res.maxPossibleTriangles = raw.maxSpotTriangles;
            assignSingleDomain(raw.spotShadowCulling);
            break;
        }
        }
    }

    void StatisticsViewModel::PopulatePassStats(std::span<const RenderPassStats> rawStats) {
        _state.totalInputVertices = 0;
        _state.totalInputPrimitives = 0;
        _state.totalVSInvocations = 0;
        _state.totalFSInvocations = 0;
        _state.totalClippingInvocations = 0;
        _state.totalClippingPrimitives = 0;

        _state.groupedGpuStats.clear();
        std::unordered_map<std::string, size_t> groupIndexMap;

        for (const auto& pass : rawStats) {
            const bool isDir =
                (pass.groupName == PassGroupNames::DirectionLightShadowPasses ||
                 pass.groupName == PassGroupNames::DirectionLightShadowCullingPasses ||
                 pass.groupName == PassGroupNames::DirectionalLightCullingPasses);

            const bool isSpot =
                (pass.groupName == PassGroupNames::SpotLightShadowPasses ||
                 pass.groupName == PassGroupNames::SpotLightCullingPasses);

            const bool isPoint =
                (pass.groupName == PassGroupNames::PointLightShadowPasses ||
                 pass.groupName == PassGroupNames::PointLightCullingPasses);

            const bool isScene = !isDir && !isSpot && !isPoint;

            bool isMatch = false;
            switch (_state.activeCategory) {
            case StatCategory::All:               isMatch = true; break;
            case StatCategory::Scene:             isMatch = isScene; break;
            case StatCategory::DirectionalShadow: isMatch = isDir; break;
            case StatCategory::PointShadow:       isMatch = isPoint; break;
            case StatCategory::SpotShadow:        isMatch = isSpot; break;
            }
            if (!isMatch) continue;

            if (!_state.searchQuery.empty()) {
                const std::string fullStr = pass.groupName + " " + pass.passName;
                const bool matchesSearch = std::search(
                    fullStr.begin(), fullStr.end(),
                    _state.searchQuery.begin(), _state.searchQuery.end(),
                    [](char c1, char c2) {
                        return std::tolower(static_cast<unsigned char>(c1)) == std::tolower(static_cast<unsigned char>(c2));
                    }) != fullStr.end();
                if (!matchesSearch) continue;
            }

            _state.totalInputVertices += pass.inputAssemblyVertices;
            _state.totalInputPrimitives += pass.inputAssemblyPrimitives;
            _state.totalVSInvocations += pass.vertexShaderInvocations;
            _state.totalFSInvocations += pass.fragmentShaderInvocations;
            _state.totalClippingInvocations += pass.clippingInvocations;
            _state.totalClippingPrimitives += pass.clippingPrimitives;

            auto it = groupIndexMap.find(pass.groupName);
            if (it == groupIndexMap.end()) {
                groupIndexMap[pass.groupName] = _state.groupedGpuStats.size();
                UiStatGroup newGroup{};
                newGroup.name = pass.groupName;
                _state.groupedGpuStats.push_back(std::move(newGroup));
                it = groupIndexMap.find(pass.groupName);
            }

            UiStatGroup& group = _state.groupedGpuStats[it->second];
            group.inputAssemblyVertices += pass.inputAssemblyVertices;
            group.inputAssemblyPrimitives += pass.inputAssemblyPrimitives;
            group.vertexShaderInvocations += pass.vertexShaderInvocations;
            group.fragmentShaderInvocations += pass.fragmentShaderInvocations;
            group.clippingInvocations += pass.clippingInvocations;
            group.clippingPrimitives += pass.clippingPrimitives;
            group.passes.push_back(pass);
        }

        // Apply active sort mode (ExecutionOrder preserves original render graph order)
        if (_state.sortMode != StatSortMode::ExecutionOrder) {
            auto groupCmp = [mode = _state.sortMode](const UiStatGroup& a, const UiStatGroup& b) {
                switch (mode) {
                case StatSortMode::NameAsc:       return a.name < b.name;
                case StatSortMode::NameDesc:      return a.name > b.name;
                case StatSortMode::TrianglesAsc:  return a.clippingPrimitives < b.clippingPrimitives;
                case StatSortMode::TrianglesDesc: return a.clippingPrimitives > b.clippingPrimitives;
                case StatSortMode::FragmentsAsc:  return a.fragmentShaderInvocations < b.fragmentShaderInvocations;
                case StatSortMode::FragmentsDesc: return a.fragmentShaderInvocations > b.fragmentShaderInvocations;
                default:                          return false;
                }
            };

            auto passCmp = [mode = _state.sortMode](const RenderPassStats& a, const RenderPassStats& b) {
                switch (mode) {
                case StatSortMode::NameAsc:       return a.passName < b.passName;
                case StatSortMode::NameDesc:      return a.passName > b.passName;
                case StatSortMode::TrianglesAsc:  return a.clippingPrimitives < b.clippingPrimitives;
                case StatSortMode::TrianglesDesc: return a.clippingPrimitives > b.clippingPrimitives;
                case StatSortMode::FragmentsAsc:  return a.fragmentShaderInvocations < b.fragmentShaderInvocations;
                case StatSortMode::FragmentsDesc: return a.fragmentShaderInvocations > b.fragmentShaderInvocations;
                default:                          return false;
                }
            };

            std::stable_sort(_state.groupedGpuStats.begin(), _state.groupedGpuStats.end(), groupCmp);
            for (auto& group : _state.groupedGpuStats) {
                std::stable_sort(group.passes.begin(), group.passes.end(), passCmp);
            }
        }
    }

    void StatisticsViewModel::Dispatch(const StatisticsIntent& intent) {
        std::visit([this](auto&& arg) {
            using T = std::decay_t<decltype(arg)>;
            if constexpr (std::is_same_v<T, StatisticsSetSearchQueryIntent>) {
                if (_state.searchQuery != arg.query) {
                    _state.searchQuery = arg.query;
                    PopulatePassStats(_lastRawStats);
                }
            }
            else if constexpr (std::is_same_v<T, StatisticsSetCategoryIntent>) {
                if (_state.activeCategory != arg.category) {
                    _state.activeCategory = arg.category;
                    RebuildState();
                }
            }
            else if constexpr (std::is_same_v<T, StatisticsSetSortModeIntent>) {
                if (_state.sortMode != arg.mode) {
                    _state.sortMode = arg.mode;
                    PopulatePassStats(_lastRawStats);
                }
            }
            else if constexpr (std::is_same_v<T, StatisticsTogglePauseIntent>) {
                _state.isPaused = arg.paused;
                if (!_state.isPaused) {
                    _hasRefreshedOnce = false;
                }
            }
            else if constexpr (std::is_same_v<T, StatisticsSetRefreshIntervalIntent>) {
                _state.refreshIntervalSec = std::clamp(arg.intervalSec, 0.0f, 5.0f);
            }
        }, intent);
    }

    std::string StatisticsViewModel::GenerateCsvExport() const {
        std::ostringstream oss;
        oss << "# Render Statistics (" << GetCategoryName(_state.activeCategory) << ")\n";
        oss << "Stage,Visible,Total,Culled,SurvivalPct,CulledPct,CulledFrustum,CulledHiZ,CulledCone,CulledSubPixel\n";

        auto writeStage = [&](const char* name, const CullingStageStat& s) {
            oss << std::format("{},{},{},{},{:.2f},{:.2f},{},{},{},{}\n",
                name, s.visible, s.total, s.culled, s.survivalPct, s.culledPct,
                s.culledFrustum, s.culledHiz, s.culledCone, s.culledSmall);
        };

        if (_state.culling.staticChunks.active) writeStage("StaticChunks", _state.culling.staticChunks);
        if (_state.culling.mortonChunks.active) writeStage("MortonChunks", _state.culling.mortonChunks);
        writeStage("Models", _state.culling.models);
        writeStage("Meshes", _state.culling.meshes);
        writeStage("Meshlets", _state.culling.meshlets);

        const auto clipStage = MakeStage(_state.totalClippingInvocations, _state.totalClippingPrimitives, true);
        writeStage("TrianglesClipper", clipStage);

        oss << "\n# Shader Invocations\n";
        oss << "Vertex,Fragment,Task,Mesh,TaskWorkgroups,MeshWorkgroups\n";
        oss << std::format("{},{},{},{},{},{}\n",
            _state.totalVSInvocations,
            _state.totalFSInvocations,
            _state.totalTaskInvocations,
            _state.totalMeshInvocations,
            _state.totalTaskWorkgroups,
            _state.totalMeshWorkgroups);

        oss << "\n# Render Pass Pipeline Statistics\n";
        oss << "Group,Pass,IAVertices,IAPrimitives,VSInvocations,ClipperIn,ClipperOut,FSInvocations\n";
        for (const auto& group : _state.groupedGpuStats) {
            for (const auto& pass : group.passes) {
                oss << std::format("{},{},{},{},{},{},{},{}\n",
                    group.name,
                    pass.passName,
                    pass.inputAssemblyVertices,
                    pass.inputAssemblyPrimitives,
                    pass.vertexShaderInvocations,
                    pass.clippingInvocations,
                    pass.clippingPrimitives,
                    pass.fragmentShaderInvocations);
            }
        }
        return oss.str();
    }
}
