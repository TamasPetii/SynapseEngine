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

#include "ResourceMemoryCollector.h"
#include "Engine/Memory/MemoryNames.h"
#include "Engine/Memory/MemoryUtils.h"
#include "Engine/ServiceLocator.h"

#include "Engine/Mesh/ModelManager.h"
#include "Engine/Image/ImageManager.h"
#include "Engine/Material/MaterialManager.h"
#include "Engine/Animation/AnimationManager.h"
#include "Engine/Audio/AudioManager.h"
#include "Engine/Video/VideoManager.h"
#include "Engine/Environment/EnvironmentManager.h"
#include "Engine/Shader/ShaderManager.h"
#include "Engine/Manager/PreviewManager.h"
#include "Engine/Manager/DescriptorManager.h"

#include <algorithm>
#include <format>

namespace Syn
{
    using namespace MemoryUtils;

    void ResourceMemoryCollector::Collect(MemorySnapshot& outSnapshot) const
    {
        auto& summary = outSnapshot.summary;

        // =========================================================================
        // 1. Models (GPU Geometry/Meshlets + CPU ModelData)
        // =========================================================================
        if (auto* modelMgr = ServiceLocator::Get<ModelManager>()) {
            const auto paths = modelMgr->GetResourcePaths();
            const auto snaps = modelMgr->GetResourceSnapshot();
            const size_t count = std::min(paths.size(), snaps.size());

            MemoryBreakdownSubGroup gpuSub{};
            gpuSub.name = MemorySubGroupNames::ModelsGpu;

            MemoryBreakdownSubGroup cpuSub{};
            cpuSub.name = MemorySubGroupNames::ModelsCpu;

            for (size_t i = 0; i < count; ++i) {
                const auto& res = snaps[i].resource;
                if (!res) continue;

                const std::string name = ShortAssetName(paths[i], "Model");

                // GPU buffers
                const auto& hw = res->hardwareBuffers;
                uint64_t geomBytes = 0, tradBytes = 0, meshletBytes = 0, hierBytes = 0;
                uint32_t bufCount = 0;
                auto acc = [&](const std::unique_ptr<Vk::Buffer>& b, uint64_t& bucket) {
                    if (b) { bucket += b->GetAllocatedSize(); ++bufCount; }
                };

                acc(hw.vertexPositions, geomBytes);
                acc(hw.vertexAttributes, geomBytes);
                acc(hw.indices, geomBytes);
                acc(hw.meshMaterialIndices, geomBytes);
                acc(hw.meshDescriptors, tradBytes);
                acc(hw.meshColliders, tradBytes);
                acc(hw.lodDescriptors, tradBytes);
                acc(hw.meshletVertexIndices, meshletBytes);
                acc(hw.meshletTriangleIndices, meshletBytes);
                acc(hw.meshletDescriptors, meshletBytes);
                acc(hw.meshletDrawDescriptors, meshletBytes);
                acc(hw.meshletColliders, meshletBytes);
                acc(hw.nodeTransforms, hierBytes);

                const uint64_t totalGpu = geomBytes + tradBytes + meshletBytes + hierBytes;
                if (totalGpu > 0) {
                    gpuSub.entries.push_back({
                        name,
                        "ModelBuffers",
                        std::format("{} verts | {} meshes | Geom {:.1f} MB | Meshlet {:.1f} MB",
                            res->cpuData.globalVertexCount,
                            res->cpuData.globalMeshCount,
                            static_cast<double>(geomBytes) / (1024.0 * 1024.0),
                            static_cast<double>(meshletBytes) / (1024.0 * 1024.0)),
                        totalGpu,
                        0,
                        bufCount
                    });
                    summary.trackedGpuBufferBytes += totalGpu;
                    summary.trackedGpuBufferCount += bufCount;
                }

                // CPU data
                const auto& c = res->cpuData;
                uint64_t cpuGeom = VecCapBytes(c.vertices) + VecCapBytes(c.indices) + VecCapBytes(c.worldPositions);
                uint64_t cpuMeshlet = VecCapBytes(c.meshletVertexIndices) + VecCapBytes(c.meshletTriangleIndices)
                                    + VecCapBytes(c.meshletDescriptors) + VecCapBytes(c.meshletDrawDescriptors);
                uint64_t cpuMeta = VecCapBytes(c.meshColliders) + VecCapBytes(c.meshDescriptors)
                                 + VecCapBytes(c.lodDescriptors) + VecCapBytes(c.meshNodeDescriptors)
                                 + VecCapBytes(c.baseDrawCommands) + VecCapBytes(c.meshNodeIndices)
                                 + VecCapBytes(c.meshMaterialIndices) + VecCapBytes(c.nodeTransforms);
                uint64_t cpuPhys = VecCapBytes(c.physicsVertices);
                for (const auto& lod : c.batchedIndicesPerLod) cpuMeta += VecCapBytes(lod);
                for (const auto& lod : c.physicsIndicesPerLod) cpuPhys += VecCapBytes(lod);

                const uint64_t totalCpu = sizeof(StaticMesh) + cpuGeom + cpuMeshlet + cpuMeta + cpuPhys;
                cpuSub.entries.push_back({
                    name,
                    "CpuModel",
                    std::format("Verts/Idx {:.1f} MB | Meshlet {:.1f} MB | Physics {:.1f} MB",
                        static_cast<double>(cpuGeom) / (1024.0 * 1024.0),
                        static_cast<double>(cpuMeshlet) / (1024.0 * 1024.0),
                        static_cast<double>(cpuPhys) / (1024.0 * 1024.0)),
                    totalCpu,
                    cpuPhys,
                    1
                });
            }

            AddRenderBufferEntry(gpuSub, "Model Address Buffer", modelMgr->GetAddressBuffer(), summary);

            FinalizeSubGroup(cpuSub);
            summary.trackedCpuManagerBytes += cpuSub.totalBytes;

            AppendSubGroup(outSnapshot.gpuGroups, MemoryGroupNames::GeometryAndAssets, std::move(gpuSub));
            AppendSubGroup(outSnapshot.cpuGroups, MemoryGroupNames::ResourceManagers, std::move(cpuSub));
        }

        // =========================================================================
        // 2. Textures (ImageManager)
        // =========================================================================
        if (auto* imageMgr = ServiceLocator::Get<ImageManager>()) {
            const auto paths = imageMgr->GetResourcePaths();
            const auto snaps = imageMgr->GetResourceSnapshot();
            const size_t count = std::min(paths.size(), snaps.size());

            MemoryBreakdownSubGroup texSub{};
            texSub.name = MemorySubGroupNames::Textures;

            for (size_t i = 0; i < count; ++i) {
                const auto& res = snaps[i].resource;
                if (!res || !res->image) continue;
                const uint64_t bytes = res->image->GetAllocatedSize();
                if (bytes == 0) continue;

                std::string detail = DescribeImage(res->image.get(), 1);
                if (res->cpuData.isCompressed) detail += " [Compressed]";

                texSub.entries.push_back({
                    ShortAssetName(paths[i], "Texture"),
                    "Texture",
                    std::move(detail),
                    bytes,
                    0,
                    1
                });
                summary.trackedGpuImageBytes += bytes;
                summary.trackedGpuImageCount += 1;
            }

            AppendSubGroup(outSnapshot.gpuGroups, MemoryGroupNames::ImagesAndRenderTargets, std::move(texSub));
        }

        // =========================================================================
        // 3. Environments (IBL Cubemaps)
        // =========================================================================
        if (auto* envMgr = ServiceLocator::Get<EnvironmentManager>()) {
            const auto paths = envMgr->GetResourcePaths();
            const auto snaps = envMgr->GetResourceSnapshot();
            const size_t count = std::min(paths.size(), snaps.size());

            MemoryBreakdownSubGroup envSub{};
            envSub.name = MemorySubGroupNames::Environments;

            for (size_t i = 0; i < count; ++i) {
                const auto& res = snaps[i].resource;
                if (!res) continue;
                const std::string baseName = ShortAssetName(paths[i], "Environment");

                auto addCube = [&](const char* suffix, const std::shared_ptr<Texture>& tex) {
                    if (!tex || !tex->image) return;
                    const uint64_t bytes = tex->image->GetAllocatedSize();
                    if (bytes == 0) return;

                    envSub.entries.push_back({
                        std::format("{} ({})", baseName, suffix),
                        "Cubemap",
                        DescribeImage(tex->image.get(), 1),
                        bytes,
                        0,
                        1
                    });
                    summary.trackedGpuImageBytes += bytes;
                    summary.trackedGpuImageCount += 1;
                };

                addCube("Base", res->baseCubemap);
                addCube("Irradiance", res->irradianceMap);
                addCube("Prefiltered", res->prefilteredMap);
            }

            AppendSubGroup(outSnapshot.gpuGroups, MemoryGroupNames::ImagesAndRenderTargets, std::move(envSub));
        }

        // =========================================================================
        // 4. Preview Atlas (PreviewManager)
        // =========================================================================
        if (auto* previewMgr = ServiceLocator::Get<PreviewManager>()) {
            MemoryBreakdownSubGroup prevSub{};
            prevSub.name = MemorySubGroupNames::PreviewAtlas;

            auto addPrev = [&](const char* label, Vk::Image* img) {
                if (!img) return;
                const uint64_t bytes = img->GetAllocatedSize();
                if (bytes == 0) return;

                prevSub.entries.push_back({ label, "Preview", DescribeImage(img, 1), bytes, 0, 1 });
                summary.trackedGpuImageBytes += bytes;
                summary.trackedGpuImageCount += 1;
            };

            addPrev("Atlas Color", previewMgr->GetAtlasImage());
            addPrev("Atlas Depth", previewMgr->GetAtlasDepthImage());
            addPrev("Scratch Color", previewMgr->GetScratchColorImage());
            addPrev("Scratch Bloom", previewMgr->GetScratchBloomImage());

            AppendSubGroup(outSnapshot.gpuGroups, MemoryGroupNames::ImagesAndRenderTargets, std::move(prevSub));
        }

        // =========================================================================
        // 5. Video Surfaces (VideoManager)
        // =========================================================================
        if (auto* videoMgr = ServiceLocator::Get<VideoManager>()) {
            const auto paths = videoMgr->GetResourcePaths();
            const auto snaps = videoMgr->GetResourceSnapshot();
            const size_t count = std::min(paths.size(), snaps.size());

            MemoryBreakdownSubGroup vidSub{};
            vidSub.name = MemorySubGroupNames::VideoSurfaces;

            for (size_t i = 0; i < count; ++i) {
                const auto& state = snaps[i].resource;
                if (!state || !state->video) continue;
                const std::string baseName = ShortAssetName(paths[i], "Video");

                auto addVid = [&](const char* suffix, const std::shared_ptr<Vk::Image>& img) {
                    if (!img) return;
                    const uint64_t bytes = img->GetAllocatedSize();
                    if (bytes == 0) return;
                    vidSub.entries.push_back({ std::format("{} ({})", baseName, suffix), "Video", DescribeImage(img.get(), 1), bytes, 0, 1 });
                    summary.trackedGpuImageBytes += bytes;
                    summary.trackedGpuImageCount += 1;
                };

                addVid("Decoded", state->video->image);
                addVid("Converted", state->video->convertedImage);
            }

            AppendSubGroup(outSnapshot.gpuGroups, MemoryGroupNames::ImagesAndRenderTargets, std::move(vidSub));
        }

        // =========================================================================
        // 6. Animations (GPU + CPU)
        // =========================================================================
        if (auto* animMgr = ServiceLocator::Get<AnimationManager>()) {
            const auto paths = animMgr->GetResourcePaths();
            const auto snaps = animMgr->GetResourceSnapshot();
            const size_t count = std::min(paths.size(), snaps.size());

            MemoryBreakdownSubGroup gpuSub{};
            gpuSub.name = MemorySubGroupNames::AnimationsGpu;

            MemoryBreakdownSubGroup cpuSub{};
            cpuSub.name = MemorySubGroupNames::AnimationsCpu;

            for (size_t i = 0; i < count; ++i) {
                const auto& res = snaps[i].resource;
                if (!res) continue;
                const std::string name = ShortAssetName(paths[i], "Animation");

                const auto& hw = res->hardwareBuffers;
                uint64_t totalGpu = 0;
                uint32_t bufCount = 0;
                auto acc = [&](const std::unique_ptr<Vk::Buffer>& b) {
                    if (b) { totalGpu += b->GetAllocatedSize(); ++bufCount; }
                };
                acc(hw.vertexSkinData);
                acc(hw.nodeTransforms);
                acc(hw.frameGlobalColliders);
                acc(hw.frameMeshColliders);
                acc(hw.frameMeshletColliders);

                if (totalGpu > 0) {
                    gpuSub.entries.push_back({ name, "AnimationBuffers", std::format("{} GPU buffers", bufCount), totalGpu, 0, bufCount });
                    summary.trackedGpuBufferBytes += totalGpu;
                    summary.trackedGpuBufferCount += bufCount;
                }

                const auto& c = res->cpuData;
                const uint64_t colliderBytes = VecCapBytes(c.frameGlobalColliders) + VecCapBytes(c.frameMeshColliders);
                uint64_t trackBytes = VecCapBytes(c.tracks) + VecCapBytes(c.nodes);
                for (const auto& t : c.tracks) {
                    trackBytes += t.nodeName.capacity() + VecCapBytes(t.positions) + VecCapBytes(t.rotations) + VecCapBytes(t.scales);
                }
                for (const auto& n : c.nodes) {
                    trackBytes += n.name.capacity();
                }

                cpuSub.entries.push_back({
                    name,
                    "CpuAnimation",
                    std::format("{} tracks | {} nodes | Colliders {:.1f} KB", c.tracks.size(), c.nodes.size(), static_cast<double>(colliderBytes) / 1024.0),
                    sizeof(Animation) + colliderBytes + trackBytes,
                    colliderBytes,
                    static_cast<uint32_t>(c.tracks.size())
                });
            }

            AddRenderBufferEntry(gpuSub, "Animation Address Buffer", animMgr->GetAddressBuffer(), summary);

            FinalizeSubGroup(cpuSub);
            summary.trackedCpuManagerBytes += cpuSub.totalBytes;

            AppendSubGroup(outSnapshot.gpuGroups, MemoryGroupNames::GeometryAndAssets, std::move(gpuSub));
            AppendSubGroup(outSnapshot.cpuGroups, MemoryGroupNames::ResourceManagers, std::move(cpuSub));
        }

        // =========================================================================
        // 7. Materials & Bindless Tables (GPU)
        // =========================================================================
        {
            MemoryBreakdownSubGroup bindlessSub{};
            bindlessSub.name = MemorySubGroupNames::MaterialsAndBindless;

            if (auto* matMgr = ServiceLocator::Get<MaterialManager>()) {
                AddRenderBufferEntry(bindlessSub, "Material Address Buffer", matMgr->GetAddressBuffer(), summary);
            }
            if (auto* imgMgr = ServiceLocator::Get<ImageManager>()) {
                AddRenderBufferEntry(bindlessSub, "Image Address Buffer", imgMgr->GetAddressBuffer(), summary);
            }
            if (auto* envMgr = ServiceLocator::Get<EnvironmentManager>()) {
                AddRenderBufferEntry(bindlessSub, "Environment Address Buffer", envMgr->GetAddressBuffer(), summary);
            }
            if (auto* vidMgr = ServiceLocator::Get<VideoManager>()) {
                AddRenderBufferEntry(bindlessSub, "Video Address Buffer", vidMgr->GetAddressBuffer(), summary);
            }
            if (auto* descMgr = ServiceLocator::Get<DescriptorManager>()) {
                if (auto* bindless = descMgr->GetBindlessBuffer()) {
                    const uint64_t gpuB = bindless->GetBuffer() ? bindless->GetBuffer()->GetAllocatedSize() : 0;
                    const uint64_t mapB = bindless->GetMappedBuffer() ? bindless->GetMappedBuffer()->GetAllocatedSize() : 0;
                    const uint64_t tot = gpuB + mapB;
                    const uint32_t cnt = (gpuB > 0 ? 1u : 0u) + (mapB > 0 ? 1u : 0u);
                    if (tot > 0) {
                        bindlessSub.entries.push_back({ "Bindless Descriptor Buffer", "DescriptorBuffer", "Hybrid GPU + Host-Mapped", tot, mapB, cnt });
                        summary.trackedGpuBufferBytes += tot;
                        summary.trackedGpuHostMappedBufferBytes += mapB;
                        summary.trackedGpuBufferCount += cnt;
                    }
                }
            }

            AppendSubGroup(outSnapshot.gpuGroups, MemoryGroupNames::GeometryAndAssets, std::move(bindlessSub));
        }

        // =========================================================================
        // 8. Audio (CPU PCM & Waveforms)
        // =========================================================================
        if (auto* audioMgr = ServiceLocator::Get<AudioManager>()) {
            const auto paths = audioMgr->GetResourcePaths();
            const auto snaps = audioMgr->GetResourceSnapshot();
            const size_t count = std::min(paths.size(), snaps.size());

            MemoryBreakdownSubGroup audioSub{};
            audioSub.name = MemorySubGroupNames::AudioCpu;

            for (size_t i = 0; i < count; ++i) {
                const auto& res = snaps[i].resource;
                if (!res) continue;
                const auto& c = res->cpuData;
                const uint64_t pcmBytes = VecCapBytes(c.samples);
                const uint64_t waveBytes = VecCapBytes(c.waveform);

                audioSub.entries.push_back({
                    ShortAssetName(paths[i], "Sound"),
                    "CpuAudio",
                    std::format("{} ch | {} Hz | {} frames", c.channels, c.sampleRate, c.totalFrames),
                    sizeof(Sound) + pcmBytes + waveBytes,
                    waveBytes,
                    1
                });
            }

            FinalizeSubGroup(audioSub);
            summary.trackedCpuManagerBytes += audioSub.totalBytes;
            AppendSubGroup(outSnapshot.cpuGroups, MemoryGroupNames::ResourceManagers, std::move(audioSub));
        }

        // =========================================================================
        // 9. ShaderManager (CPU SPIR-V & Reflection Cache)
        // =========================================================================
        if (auto* shaderMgr = ServiceLocator::Get<ShaderManager>()) {
            const auto cached = shaderMgr->GetCachedShaders();
            uint64_t shaderBytes = 0;
            for (const auto& s : cached) {
                shaderBytes += sizeof(Shader) + s->cpuData.identifier.capacity();
                if (s->transientGpuData) {
                    shaderBytes += sizeof(GpuShaderData) + VecCapBytes(s->transientGpuData->spirv);
                }
            }

            if (shaderBytes > 0) {
                MemoryBreakdownSubGroup shSub{};
                shSub.name = MemorySubGroupNames::ShadersCpu;
                shSub.entries.push_back({
                    "Cached CPU Shaders",
                    "Shaders",
                    std::format("{} shader modules | {} programs", cached.size(), shaderMgr->GetResourceCount()),
                    shaderBytes,
                    0,
                    static_cast<uint32_t>(cached.size())
                });
                FinalizeSubGroup(shSub);
                summary.trackedCpuManagerBytes += shSub.totalBytes;
                AppendSubGroup(outSnapshot.cpuGroups, MemoryGroupNames::ResourceManagers, std::move(shSub));
            }
        }

        // =========================================================================
        // 10. Asset Metadata & Directories (CPU)
        // =========================================================================
        {
            MemoryBreakdownSubGroup metaSub{};
            metaSub.name = MemorySubGroupNames::AssetMetadata;

            if (auto* matMgr = ServiceLocator::Get<MaterialManager>()) {
                const size_t cnt = matMgr->GetResourceCount();
                if (cnt > 0) metaSub.entries.push_back({ "MaterialManager", "Metadata", std::format("{} materials", cnt), cnt * sizeof(Material), 0, static_cast<uint32_t>(cnt) });
            }
            if (auto* imgMgr = ServiceLocator::Get<ImageManager>()) {
                const size_t cnt = imgMgr->GetResourceCount();
                if (cnt > 0) metaSub.entries.push_back({ "ImageManager", "Metadata", std::format("{} textures", cnt), cnt * sizeof(Texture), 0, static_cast<uint32_t>(cnt) });
            }
            if (auto* envMgr = ServiceLocator::Get<EnvironmentManager>()) {
                const size_t cnt = envMgr->GetResourceCount();
                if (cnt > 0) metaSub.entries.push_back({ "EnvironmentManager", "Metadata", std::format("{} environments", cnt), cnt * sizeof(Environment), 0, static_cast<uint32_t>(cnt) });
            }
            if (auto* vidMgr = ServiceLocator::Get<VideoManager>()) {
                const size_t cnt = vidMgr->GetResourceCount();
                if (cnt > 0) metaSub.entries.push_back({ "VideoManager", "Metadata", std::format("{} streams", cnt), cnt * sizeof(VideoStreamState), 0, static_cast<uint32_t>(cnt) });
            }

            FinalizeSubGroup(metaSub);
            summary.trackedCpuManagerBytes += metaSub.totalBytes;
            AppendSubGroup(outSnapshot.cpuGroups, MemoryGroupNames::ResourceManagers, std::move(metaSub));
        }
    }
}
