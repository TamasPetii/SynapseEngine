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
#include <cstdint>
#include <utility>

namespace Syn
{
    enum SYN_API RenderResolutionPreset
    {
        Viewport,
        FullHD,
        QHD_2K,
        UHD_4K,
        UHD_8K
    };

    enum SYN_API ViewportDisplayMode
    {
        AspectFit,
        FillViewport
    };

    inline std::pair<uint32_t, uint32_t> ResolveRenderResolution(RenderResolutionPreset preset, uint32_t viewportWidth, uint32_t viewportHeight)
    {
        switch (preset)
        {
        case RenderResolutionPreset::FullHD: return { 1920u, 1080u };
        case RenderResolutionPreset::QHD_2K: return { 2560u, 1440u };
        case RenderResolutionPreset::UHD_4K: return { 3840u, 2160u };
        case RenderResolutionPreset::UHD_8K: return { 7680u, 4320u };
        case RenderResolutionPreset::Viewport:
        default:
            return { viewportWidth, viewportHeight };
        }
    }

    enum SYN_API PipelineType
    {
        Deferred,
        ForwardPlus
    };

    enum SYN_API ForwardPlusOpaqueShadingMode
    {
        DepthEquals,
        VisibilityBuffer
    };

    enum SYN_API ForwardPlusTechnique
    {
        DHBAC,
        DHAC,
        DBAC,
        DBBC,
        DBC,
        VFC
    };

    enum SYN_API ClusterLightCullingAlgorithm
    {
        DoubleCulling,
        RadixSort,
        Bitmatrix,
        LinkedList
    };

    enum SYN_API ClusterLightDispatchMode
    {
        Collaborative,
        Native
    };

    enum SYN_API ClusterLightCullingShape
    {
        Volume,
        Frustum
    };

    enum SYN_API ClusterCollaborativeThreadCount
    {
        Threads32,
        Threads64
    };

    enum SYN_API ClusterSlicingMode
    {
        Logarithmic,
        Linear
    };

    struct SYN_API LightingSettings
    {
        LightingSettings();

        RenderResolutionPreset renderResolution;
        ViewportDisplayMode viewportDisplayMode;
        PipelineType pipelineType;
        ForwardPlusOpaqueShadingMode forwardPlusOpaqueShadingMode;
        ForwardPlusTechnique forwardPlusTechnique;
        ClusterLightCullingAlgorithm clusterLightCullingAlgorithm;
        ClusterLightDispatchMode clusterLightDispatchMode;
        ClusterLightCullingShape clusterLightCullingShape;
        ClusterCollaborativeThreadCount clusterCollaborativeThreadCount;
        ClusterSlicingMode clusterSlicingMode;

        uint32_t tileSize;
        uint32_t maxSlicesPerTile;
        uint32_t dhbacHizSampleMip;
        uint32_t msaaSamples;

        float ambientStrength;
        float emissiveStrength;

        // Lighting Features Toggles (Shared: Deferred & Forward+)
        bool enableReverseZ;
        bool enableEmissiveAo;
        bool enablePointLights;
        bool enableSpotLights;
        bool enableDirectionalLights;

        // Forward+ Clustering Toggles
        bool enableForwardPlusOpaqueClustering;
        bool enableForwardPlusTransparentClustering;
    };
}