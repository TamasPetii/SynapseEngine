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

namespace Syn
{
    struct SYN_API MemoryGroupNames
    {
        // GPU Groups
        static constexpr const char* ImagesAndRenderTargets = "Images & Render Targets";
        static constexpr const char* GeometryAndAssets      = "Geometry & Asset Buffers";
        static constexpr const char* SceneAndComponents     = "Scene & Component Buffers";
        static constexpr const char* OtherVmaAllocations    = "Other VMA Allocations";

        // CPU Groups
        static constexpr const char* EcsRegistry            = "ECS Registry";
        static constexpr const char* ResourceManagers       = "Resource Managers";
        static constexpr const char* SceneCpuData           = "Scene CPU Data & Sync";
    };

    struct SYN_API MemorySubGroupNames
    {
        // GPU SubGroups
        static constexpr const char* RenderTargets          = "Render Targets";
        static constexpr const char* ShadowAtlases          = "Shadow Atlases";
        static constexpr const char* Textures               = "Textures (ImageManager)";
        static constexpr const char* Environments           = "Environments (IBL)";
        static constexpr const char* PreviewAtlas           = "Preview Atlas";
        static constexpr const char* VideoSurfaces          = "Video Surfaces";

        static constexpr const char* ModelsGpu              = "Models (ModelManager)";
        static constexpr const char* AnimationsGpu          = "Animations (AnimationManager)";
        static constexpr const char* MaterialsAndBindless   = "Materials & Bindless Tables";

        static constexpr const char* EcsComponentBuffers    = "ECS Component Buffers";
        static constexpr const char* ModelsDrawData         = "Models DrawData";
        static constexpr const char* ForwardPlusClustering  = "Forward+ Clustering";
        static constexpr const char* SpatialChunksBvh       = "Spatial Chunks & BVH";
        static constexpr const char* LightsAndShadows       = "Lights & Shadow Buffers";
        static constexpr const char* DebugAndSsao           = "Debug & SSAO Buffers";
        static constexpr const char* UncategorizedEditor    = "Uncategorized / Editor";

        // CPU SubGroups
        static constexpr const char* ComponentPools         = "Component Pools";
        static constexpr const char* EntityStorageOverhead  = "Entity Storage & Overhead";
        static constexpr const char* ModelsCpu              = "ModelManager (CPU Geometry)";
        static constexpr const char* AnimationsCpu          = "AnimationManager (CPU Tracks)";
        static constexpr const char* AudioCpu               = "AudioManager (PCM & Waveforms)";
        static constexpr const char* ShadersCpu             = "ShaderManager (SPIR-V & Reflection)";
        static constexpr const char* AssetMetadata          = "Asset Metadata & Directories";
        static constexpr const char* DrawDataCpuStaging     = "DrawData CPU Staging";
        static constexpr const char* HierarchyAndSync       = "Hierarchy & Sync Tracking";
    };
}
