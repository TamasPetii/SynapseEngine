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

#include "SceneMemoryCollector.h"
#include "Engine/Memory/MemoryNames.h"
#include "Engine/Memory/MemoryUtils.h"
#include "Engine/ServiceLocator.h"
#include "Engine/Render/RenderTargetManager.h"
#include "Engine/Scene/SceneManager.h"
#include "Engine/Scene/Scene.h"

#include <format>
#include <unordered_map>

namespace Syn
{
    using namespace MemoryUtils;

    SceneMemoryCollector::SceneMemoryCollector(const RenderTargetManager* renderTargetManager)
        : _renderTargetManager(renderTargetManager)
    {}

    void SceneMemoryCollector::Collect(MemorySnapshot& outSnapshot) const
    {
        CollectRenderTargets(outSnapshot);

        auto* sceneMgr = ServiceLocator::Get<SceneManager>();
        if (!sceneMgr) return;

        Scene* scene = sceneMgr->GetActiveScene();
        if (!scene) return;

        CollectComponentBuffers(outSnapshot, scene);
        CollectSceneDrawData(outSnapshot, scene);
    }

    void SceneMemoryCollector::CollectRenderTargets(MemorySnapshot& outSnapshot) const
    {
        if (!_renderTargetManager) return;

        auto& summary = outSnapshot.summary;
        const uint32_t frames = _renderTargetManager->GetFramesInFlight();
        const auto groupNames = _renderTargetManager->GetGroupNames();

        MemoryBreakdownSubGroup rtSub{};
        rtSub.name = MemorySubGroupNames::RenderTargets;

        for (const auto& groupName : groupNames) {
            struct AggAttachment {
                uint64_t bytes = 0;
                uint32_t count = 0;
                const Vk::Image* sampleImg = nullptr;
            };
            std::unordered_map<std::string, AggAttachment> agg;

            for (uint32_t f = 0; f < frames; ++f) {
                const auto* rtGroup = _renderTargetManager->GetGroup(groupName, f);
                if (!rtGroup) continue;

                const auto attNames = rtGroup->GetAttachmentNames();
                for (const auto& attName : attNames) {
                    const Vk::Image* img = rtGroup->GetImage(attName);
                    if (!img) continue;
                    auto& a = agg[attName];
                    a.bytes += img->GetAllocatedSize();
                    ++a.count;
                    if (!a.sampleImg) a.sampleImg = img;
                }
            }

            for (const auto& [attName, a] : agg) {
                if (a.bytes == 0) continue;
                rtSub.entries.push_back({
                    std::format("{}/{}", groupName, attName),
                    "RenderTarget",
                    DescribeImage(a.sampleImg, a.count),
                    a.bytes,
                    0,
                    a.count
                });
                summary.trackedGpuImageBytes += a.bytes;
                summary.trackedGpuImageCount += a.count;
            }
        }

        AppendSubGroup(outSnapshot.gpuGroups, MemoryGroupNames::ImagesAndRenderTargets, std::move(rtSub));
    }

    void SceneMemoryCollector::CollectComponentBuffers(MemorySnapshot& outSnapshot, Scene* scene) const
    {
        auto* compBufMgr = scene->GetComponentBufferManager();
        if (!compBufMgr) return;

        auto& summary = outSnapshot.summary;
        const uint32_t frames = compBufMgr->GetFrameCount();
        const auto names = compBufMgr->GetBufferNames();

        MemoryBreakdownSubGroup gpuSub{};
        gpuSub.name = MemorySubGroupNames::EcsComponentBuffers;

        uint64_t totalCpuVersionBytes = 0;

        for (const auto& name : names) {
            uint64_t totalGpu = 0;
            uint64_t totalMapped = 0;
            uint32_t allocCount = 0;

            for (uint32_t f = 0; f < frames; ++f) {
                auto view = compBufMgr->GetComponentBuffer(name, f);
                if (view.buffer) {
                    const uint64_t b = view.buffer->GetAllocatedSize();
                    totalGpu += b;
                    if (view.buffer->IsPersistent()) {
                        totalMapped += b;
                    }
                    ++allocCount;
                }
                totalCpuVersionBytes += view.versions.size() * sizeof(uint32_t);
            }

            if (totalGpu == 0) continue;

            const bool isPersistent = (totalMapped > 0);
            gpuSub.entries.push_back({
                name,
                isPersistent ? "PersistentBuffer" : "GpuBuffer",
                std::format("{} | {} frame(s)", isPersistent ? "Persistent (Host-Mapped)" : "GPU-Only", allocCount),
                totalGpu,
                totalMapped,
                allocCount
            });

            summary.trackedGpuBufferBytes += totalGpu;
            summary.trackedGpuHostMappedBufferBytes += totalMapped;
            summary.trackedGpuBufferCount += allocCount;
        }

        AppendSubGroup(outSnapshot.gpuGroups, MemoryGroupNames::SceneAndComponents, std::move(gpuSub));

        if (totalCpuVersionBytes > 0) {
            MemoryBreakdownSubGroup syncSub{};
            syncSub.name = MemorySubGroupNames::HierarchyAndSync;
            syncSub.entries.push_back({
                "ComponentBuffer Version Arrays",
                "Sync",
                std::format("Per-element dirty versions ({} buffers)", names.size()),
                totalCpuVersionBytes,
                0,
                static_cast<uint32_t>(names.size())
            });
            FinalizeSubGroup(syncSub);
            summary.trackedCpuSceneBytes += syncSub.totalBytes;
            AppendSubGroup(outSnapshot.cpuGroups, MemoryGroupNames::SceneCpuData, std::move(syncSub));
        }
    }

    void SceneMemoryCollector::CollectSceneDrawData(MemorySnapshot& outSnapshot, Scene* scene) const
    {
        const auto* dd = scene->GetSceneDrawData();
        if (!dd) return;

        auto& summary = outSnapshot.summary;

        // 1. Shadow Atlases (GPU Images)
        {
            MemoryBreakdownSubGroup shadowSub{};
            shadowSub.name = MemorySubGroupNames::ShadowAtlases;

            AddImageVectorEntry(shadowSub, "DirShadow / Depth Atlas", dd->DirectionLightShadow.shadowAtlas, summary);
            AddImageVectorEntry(shadowSub, "DirShadow / Hi-Z Pyramid", dd->DirectionLightShadow.shadowDepthPyramid, summary);
            AddImageVectorEntry(shadowSub, "DirShadow / Color Atlas", dd->DirectionLightShadow.shadowColorAtlas, summary);
            AddImageVectorEntry(shadowSub, "DirShadow / Static Depth Cache", dd->DirectionLightShadow.staticShadowAtlas, summary);
            AddImageVectorEntry(shadowSub, "DirShadow / Static Color Cache", dd->DirectionLightShadow.staticShadowColorAtlas, summary);

            AddImageVectorEntry(shadowSub, "SpotShadow / Depth Atlas", dd->SpotLightShadow.shadowAtlas, summary);
            AddImageVectorEntry(shadowSub, "SpotShadow / Hi-Z Pyramid", dd->SpotLightShadow.shadowDepthPyramid, summary);
            AddImageVectorEntry(shadowSub, "SpotShadow / Color Atlas", dd->SpotLightShadow.shadowColorAtlas, summary);

            AddImageVectorEntry(shadowSub, "PointShadow / Depth Atlas", dd->PointLightShadow.shadowAtlas, summary);
            AddImageVectorEntry(shadowSub, "PointShadow / Hi-Z Pyramid", dd->PointLightShadow.shadowDepthPyramid, summary);
            AddImageVectorEntry(shadowSub, "PointShadow / Color Atlas", dd->PointLightShadow.shadowColorAtlas, summary);

            AppendSubGroup(outSnapshot.gpuGroups, MemoryGroupNames::ImagesAndRenderTargets, std::move(shadowSub));
        }

        // 2. Models DrawData (GPU Buffers)
        {
            MemoryBreakdownSubGroup sub{};
            sub.name = MemorySubGroupNames::ModelsDrawData;
            AddRenderBufferEntry(sub, "FrameContext", dd->frameContextBuffer, summary);
            AddRenderBufferEntry(sub, "Model Instances", dd->Models.instanceBuffer, summary);
            AddRenderBufferEntry(sub, "Indirect Commands", dd->Models.indirectBuffer, summary);
            AddRenderBufferEntry(sub, "Mesh Descriptors", dd->Models.descriptorBuffer, summary);
            AddRenderBufferEntry(sub, "Model Allocations", dd->Models.modelAllocBuffer, summary);
            AddRenderBufferEntry(sub, "Mesh Allocations", dd->Models.meshAllocBuffer, summary);
            AddRenderBufferEntry(sub, "Material Indices", dd->Models.materialIndexBuffer, summary);
            AddRenderBufferEntry(sub, "Pipeline Indices", dd->Models.pipelineIndexBuffer, summary);
            AddRenderBufferEntry(sub, "Draw Counts", dd->Models.drawCountBuffer, summary);
            AddRenderBufferEntry(sub, "Compute Counts", dd->Models.computeCountBuffer, summary);
            AppendSubGroup(outSnapshot.gpuGroups, MemoryGroupNames::SceneAndComponents, std::move(sub));
        }

        // 3. Forward+ Clustering (GPU Buffers)
        {
            MemoryBreakdownSubGroup sub{};
            sub.name = MemorySubGroupNames::ForwardPlusClustering;
            const auto& fp = dd->ForwardPlus;
            AddRenderBufferEntry(sub, "Opaque Tile Grid", fp.tileGridBuffer, summary);
            AddRenderBufferEntry(sub, "Opaque Cluster List", fp.clusterListBuffer, summary);
            AddRenderBufferEntry(sub, "Opaque Cluster Count", fp.clusterCountBuffer, summary);
            AddRenderBufferEntry(sub, "Opaque Point Light Indices", fp.pointLightIndexBuffer, summary);
            AddRenderBufferEntry(sub, "Opaque Spot Light Indices", fp.spotLightIndexBuffer, summary);
            AddRenderBufferEntry(sub, "Dispatch Args", fp.dispatchArgsBuffer, summary);
            AddRenderBufferEntry(sub, "Transparent Tile Grid", fp.transparentTileGridBuffer, summary);
            AddRenderBufferEntry(sub, "Transparent Cluster List", fp.transparentClusterListBuffer, summary);
            AddRenderBufferEntry(sub, "Transparent Cluster Count", fp.transparentClusterCountBuffer, summary);
            AddRenderBufferEntry(sub, "Transparent Point Indices", fp.transparentPointLightIndexBuffer, summary);
            AddRenderBufferEntry(sub, "Transparent Spot Indices", fp.transparentSpotLightIndexBuffer, summary);
            AddRenderBufferEntry(sub, "Point Bitmatrix", fp.pointBitmatrixBuffer, summary);
            AddRenderBufferEntry(sub, "Spot Bitmatrix", fp.spotBitmatrixBuffer, summary);
            AddRenderBufferEntry(sub, "Point Radix Keys", fp.pointRadixKeyBuffer, summary);
            AddRenderBufferEntry(sub, "Spot Radix Keys", fp.spotRadixKeyBuffer, summary);
            AddRenderBufferEntry(sub, "Point Radix Temp", fp.pointRadixTempBuffer, summary);
            AddRenderBufferEntry(sub, "Spot Radix Temp", fp.spotRadixTempBuffer, summary);
            AddRenderBufferEntry(sub, "Point Radix Pair Counts", fp.pointRadixPairCountBuffer, summary);
            AddRenderBufferEntry(sub, "Spot Radix Pair Counts", fp.spotRadixPairCountBuffer, summary);
            AddRenderBufferEntry(sub, "Point LinkedList Heads", fp.pointLinkedListHeadBuffer, summary);
            AddRenderBufferEntry(sub, "Spot LinkedList Heads", fp.spotLinkedListHeadBuffer, summary);
            AddRenderBufferEntry(sub, "Point LinkedList Nodes", fp.pointLinkedListNodeBuffer, summary);
            AddRenderBufferEntry(sub, "Spot LinkedList Nodes", fp.spotLinkedListNodeBuffer, summary);
            AddRenderBufferEntry(sub, "Point LinkedList Counters", fp.pointLinkedListCounterBuffer, summary);
            AddRenderBufferEntry(sub, "Spot LinkedList Counters", fp.spotLinkedListCounterBuffer, summary);
            AddRenderBufferEntry(sub, "Opaque Wireframe Cmds", fp.opaqueClusterWireframeCmdBuffer, summary);
            AddRenderBufferEntry(sub, "Transparent Wireframe Cmds", fp.transparentClusterWireframeCmdBuffer, summary);
            AppendSubGroup(outSnapshot.gpuGroups, MemoryGroupNames::SceneAndComponents, std::move(sub));
        }

        // 4. Spatial Chunks & BVH (GPU Buffers)
        {
            MemoryBreakdownSubGroup sub{};
            sub.name = MemorySubGroupNames::SpatialChunksBvh;
            const auto& ch = dd->Chunks;
            AddRenderBufferEntry(sub, "Static Chunk Data", ch.chunkDataBuffer, summary);
            AddRenderBufferEntry(sub, "Chunk Visibility", ch.chunkVisibilityBuffer, summary);
            AddRenderBufferEntry(sub, "Chunk AABB Cmd", ch.chunkAabbSingleCmdBuffer, summary);
            AddRenderBufferEntry(sub, "Chunk Indirect Dispatch", ch.chunkIndirectDispatchBuffer, summary);
            AddRenderBufferEntry(sub, "Scene AABB", ch.sceneAabbBuffer, summary);
            AddRenderBufferEntry(sub, "Morton Radix Sort Temp", ch.mortonRadixSortTempBuffer, summary);
            AddRenderBufferEntry(sub, "Morton Indirect Dispatch", ch.mortonIndirectDispatchBuffer, summary);
            AddRenderBufferEntry(sub, "Morton Indirect Draw", ch.mortonIndirectDrawBuffer, summary);
            AddRenderBufferEntry(sub, "Morton AABB Cmd", ch.mortonAabbSingleCmdBuffer, summary);
            AddRenderBufferEntry(sub, "Morton Visible Dispatch", ch.mortonChunkVisibleIndirectDispatchBuffer, summary);
            AppendSubGroup(outSnapshot.gpuGroups, MemoryGroupNames::SceneAndComponents, std::move(sub));
        }

        // 5. Lights & Shadow Buffers (GPU Buffers)
        {
            MemoryBreakdownSubGroup sub{};
            sub.name = MemorySubGroupNames::LightsAndShadows;

            AddRenderBufferEntry(sub, "DirLight Indirect", dd->DirectionLights.indirectBuffer, summary);
            AddRenderBufferEntry(sub, "DirLight Billboard Cmd", dd->DirectionLights.billboardSingleCmdBuffer, summary);
            AddRenderBufferEntry(sub, "PointLight Indirect", dd->PointLights.indirectBuffer, summary);
            AddRenderBufferEntry(sub, "PointLight Debug Cmds", dd->PointLights.sphereSingleCmdBuffer, summary);
            AddRenderBufferEntry(sub, "SpotLight Indirect", dd->SpotLights.indirectBuffer, summary);
            AddRenderBufferEntry(sub, "SpotLight Debug Cmds", dd->SpotLights.coneSingleCmdBuffer, summary);

            const auto& ds = dd->DirectionLightShadow;
            AddRenderBufferEntry(sub, "DirShadow Instances", ds.instanceBuffer, summary);
            AddRenderBufferEntry(sub, "DirShadow Indirect", ds.indirectBuffer, summary);
            AddRenderBufferEntry(sub, "DirShadow Dispatches", ds.modelDispatchBuffer, summary);
            AddRenderBufferEntry(sub, "DirShadow Static Chunk Disp", ds.staticChunkDispatchBuffer, summary);
            AddRenderBufferEntry(sub, "DirShadow Morton Chunk Disp", ds.mortonChunkDispatchBuffer, summary);
            AddRenderBufferEntry(sub, "DirShadow AnimStatic Disp", ds.animatedStaticDispatchBuffer, summary);

            const auto& ss = dd->SpotLightShadow;
            AddRenderBufferEntry(sub, "SpotShadow Instances", ss.instanceBuffer, summary);
            AddRenderBufferEntry(sub, "SpotShadow Unsorted Inst", ss.unsortedInstanceBuffer, summary);
            AddRenderBufferEntry(sub, "SpotShadow DrawCall Keys", ss.drawCallKeyBuffer, summary);
            AddRenderBufferEntry(sub, "SpotShadow Indirect", ss.indirectBuffer, summary);
            AddRenderBufferEntry(sub, "SpotShadow Descriptors", ss.descriptorBuffer, summary);
            AddRenderBufferEntry(sub, "SpotShadow Radix Temp", ss.radixSortTempBuffer, summary);
            AddRenderBufferEntry(sub, "SpotShadow Atlas Radix Temp", ss.atlasRadixSortTempBuffer, summary);
            AddRenderBufferEntry(sub, "SpotShadow Sort Values", ss.sortValuesBuffer, summary);
            AddRenderBufferEntry(sub, "SpotShadow Grid Lookup", ss.gridLookupBuffer, summary);
            AddRenderBufferEntry(sub, "SpotShadow Model Dispatch", ss.modelDispatchBuffer, summary);

            const auto& ps = dd->PointLightShadow;
            AddRenderBufferEntry(sub, "PointShadow Instances", ps.instanceBuffer, summary);
            AddRenderBufferEntry(sub, "PointShadow Unsorted Inst", ps.unsortedInstanceBuffer, summary);
            AddRenderBufferEntry(sub, "PointShadow DrawCall Keys", ps.drawCallKeyBuffer, summary);
            AddRenderBufferEntry(sub, "PointShadow Indirect", ps.indirectBuffer, summary);
            AddRenderBufferEntry(sub, "PointShadow Descriptors", ps.descriptorBuffer, summary);
            AddRenderBufferEntry(sub, "PointShadow Radix Temp", ps.radixSortTempBuffer, summary);
            AddRenderBufferEntry(sub, "PointShadow Atlas Radix Temp", ps.atlasRadixSortTempBuffer, summary);
            AddRenderBufferEntry(sub, "PointShadow Sort Values", ps.sortValuesBuffer, summary);
            AddRenderBufferEntry(sub, "PointShadow Grid Lookup", ps.gridLookupBuffer, summary);
            AddRenderBufferEntry(sub, "PointShadow Model Dispatch", ps.modelDispatchBuffer, summary);

            AppendSubGroup(outSnapshot.gpuGroups, MemoryGroupNames::SceneAndComponents, std::move(sub));
        }

        // 6. Debug & SSAO (GPU Buffers)
        {
            MemoryBreakdownSubGroup sub{};
            sub.name = MemorySubGroupNames::DebugAndSsao;
            AddRenderBufferEntry(sub, "Model AABB Indirect", dd->Debug.modelAabbIndirectBuffer, summary);
            AddRenderBufferEntry(sub, "Model Sphere Indirect", dd->Debug.modelSphereIndirectBuffer, summary);
            AddRenderBufferEntry(sub, "Jolt Debug Vertices", dd->Debug.joltDebugVertexBuffer, summary);
            AddRenderBufferEntry(sub, "Jolt Debug Indices", dd->Debug.joltDebugIndexBuffer, summary);
            AddRenderBufferEntry(sub, "Jolt Debug Instances", dd->Debug.joltDebugInstanceBuffer, summary);
            AddRenderBufferEntry(sub, "Jolt Debug Indirect", dd->Debug.joltDebugIndirectBuffer, summary);
            AddRenderBufferEntry(sub, "SSAO Sample Kernel", dd->Ssao.kernelBuffer, summary);
            AppendSubGroup(outSnapshot.gpuGroups, MemoryGroupNames::SceneAndComponents, std::move(sub));
        }

        // 7. Scene CPU Staging Buffers
        {
            MemoryBreakdownSubGroup ddSub{};
            ddSub.name = MemorySubGroupNames::DrawDataCpuStaging;

            auto addCpuItem = [&](const char* name, uint64_t bytes, uint32_t count, const char* detail) {
                if (bytes == 0) return;
                ddSub.entries.push_back({ name, "CpuStaging", detail, bytes, 0, count });
            };

            const uint64_t modCpu =
                CpuDataCapBytes(dd->Models.instances) + CpuDataCapBytes(dd->Models.traditionalCmds) +
                CpuDataCapBytes(dd->Models.meshletCmds) + CpuDataCapBytes(dd->Models.descriptors) +
                CpuDataCapBytes(dd->Models.meshAllocations) + CpuDataCapBytes(dd->Models.modelAllocations) +
                CpuDataCapBytes(dd->Models.paddedTraditionalCounts) + CpuDataCapBytes(dd->Models.paddedMeshletCounts);
            addCpuItem("Models CPU Staging", modCpu, dd->Models.totalAllocatedInstances, "Instances, indirect commands & descriptors");

            const uint64_t chunkCpu = VecCapBytes(dd->Chunks.chunks) + VecCapBytes(dd->Chunks.visibleChunkIds);
            addCpuItem("Spatial Chunks (BVH)", chunkCpu, static_cast<uint32_t>(dd->Chunks.chunks.size()), "Static chunk bounds & visibility IDs");

            const uint64_t dirShadCpu =
                CpuDataCapBytes(dd->DirectionLightShadow.traditionalCmds) + CpuDataCapBytes(dd->DirectionLightShadow.meshletCmds) +
                CpuDataCapBytes(dd->DirectionLightShadow.instances) + CpuDataCapBytes(dd->DirectionLightShadow.paddedTraditionalCounts) +
                CpuDataCapBytes(dd->DirectionLightShadow.paddedMeshletCounts) + CpuDataCapBytes(dd->DirectionLightShadow.visibleLights) +
                CpuDataCapBytes(dd->DirectionLightShadow.visibleChunkIds);
            addCpuItem("DirShadow CPU Staging", dirShadCpu, 1, "Cascaded shadow commands & instances");

            const uint64_t spotShadCpu =
                CpuDataCapBytes(dd->SpotLightShadow.gridLookupData) + CpuDataCapBytes(dd->SpotLightShadow.shadowDescriptors) +
                CpuDataCapBytes(dd->SpotLightShadow.traditionalCmds) + CpuDataCapBytes(dd->SpotLightShadow.meshletCmds) +
                CpuDataCapBytes(dd->SpotLightShadow.instances) + CpuDataCapBytes(dd->SpotLightShadow.visibleLights) +
                CpuDataCapBytes(dd->SpotLightShadow.visibleChunkIds);
            addCpuItem("SpotShadow CPU Staging", spotShadCpu, 1, "Spot shadow commands, descriptors & instances");

            const uint64_t pointShadCpu =
                CpuDataCapBytes(dd->PointLightShadow.gridLookupData) + CpuDataCapBytes(dd->PointLightShadow.shadowDescriptors) +
                CpuDataCapBytes(dd->PointLightShadow.traditionalCmds) + CpuDataCapBytes(dd->PointLightShadow.meshletCmds) +
                CpuDataCapBytes(dd->PointLightShadow.instances) + CpuDataCapBytes(dd->PointLightShadow.visibleLights) +
                CpuDataCapBytes(dd->PointLightShadow.visibleChunkIds);
            addCpuItem("PointShadow CPU Staging", pointShadCpu, 1, "Point shadow cubemap commands & instances");

            const uint64_t lightsCpu =
                CpuDataCapBytes(dd->DirectionLights.instances) + CpuDataCapBytes(dd->PointLights.instances) + CpuDataCapBytes(dd->SpotLights.instances);
            addCpuItem("Light Instance Lists", lightsCpu, 3, "CPU visible light index arrays");

            const uint64_t debugCpu = CpuDataCapBytes(dd->Debug.modelAabbCmds) + CpuDataCapBytes(dd->Debug.modelSphereCmds);
            addCpuItem("Debug Wireframe Cmds", debugCpu, 2, "AABB & bounding sphere draw templates");

            FinalizeSubGroup(ddSub);
            summary.trackedCpuSceneBytes += ddSub.totalBytes;
            AppendSubGroup(outSnapshot.cpuGroups, MemoryGroupNames::SceneCpuData, std::move(ddSub));
        }
    }
}
