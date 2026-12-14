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

namespace Syn
{
    enum SYN_API PipelineType
    {
        Deferred,
        ForwardPlus
    };

    enum SYN_API ForwardPlusTechnique
    {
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

    struct SYN_API LightingSettings
    {
        LightingSettings();

        PipelineType pipelineType;
        ForwardPlusTechnique forwardPlusTechnique;
        ClusterLightCullingAlgorithm clusterLightCullingAlgorithm;
        ClusterLightDispatchMode clusterLightDispatchMode;
        ClusterLightCullingShape clusterLightCullingShape;
        ClusterCollaborativeThreadCount clusterCollaborativeThreadCount;

        uint32_t tileSize;
        uint32_t msaaSamples;

        float ambientStrength;
        float emissiveStrength;

        // Deferred Features Toggles
        bool enableDeferredEmissiveAo;
        bool enableDeferredPointLights;
        bool enableDeferredSpotLights;
        bool enableDeferredDirectionalLights;

        // Forward+ Features Toggles
        bool enableForwardPlusOpaqueClustering;
        bool enableForwardPlusTransparentClustering;
        bool enableForwardPlusEmissiveAo;
        bool enableForwardPlusPointLights;
        bool enableForwardPlusSpotLights;
        bool enableForwardPlusDirectionalLights;
    };
}