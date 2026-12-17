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
#include "IDrawGroup.h"
#include "Engine/Render/ComputeGroupSize.h"
#include "Engine/Scene/Settings/LightingSettings.h"

namespace Syn
{
    enum class SYN_API ClusterPassDomain : uint32_t {
        Opaque = 0,
        Transparent = 1
    };

    struct SYN_API ForwardPlusDispatchCmd {
        uint32_t x, y, z, pad;
    };

    struct SYN_API ForwardPlusDispatchArgs {
        // Shared Fast Path (<= MAX_FAST_PATH_LIGHTS)
        ForwardPlusDispatchCmd pointFastPathCollab;
        ForwardPlusDispatchCmd pointFastPathNative;
        ForwardPlusDispatchCmd spotFastPathCollab;
        ForwardPlusDispatchCmd spotFastPathNative;

        // Double Culling (Collaborative)
        ForwardPlusDispatchCmd pointScalableCount;
        ForwardPlusDispatchCmd pointScalablePrefixSum;
        ForwardPlusDispatchCmd pointScalableWrite;

        ForwardPlusDispatchCmd spotScalableCount;
        ForwardPlusDispatchCmd spotScalablePrefixSum;
        ForwardPlusDispatchCmd spotScalableWrite;

        // Double Culling (Native 1 Thread / Light)
        ForwardPlusDispatchCmd pointNativeCount;
        ForwardPlusDispatchCmd pointNativePrefixSum;
        ForwardPlusDispatchCmd pointNativeWrite;

        ForwardPlusDispatchCmd spotNativeCount;
        ForwardPlusDispatchCmd spotNativePrefixSum;
        ForwardPlusDispatchCmd spotNativeWrite;

        // Radix Sort Pairs
        ForwardPlusDispatchCmd pointRadixEmitCollab;
        ForwardPlusDispatchCmd pointRadixEmitNative;
        ForwardPlusDispatchCmd pointRadixFinalize;

        ForwardPlusDispatchCmd spotRadixEmitCollab;
        ForwardPlusDispatchCmd spotRadixEmitNative;
        ForwardPlusDispatchCmd spotRadixFinalize;

        // Bitmatrix
        ForwardPlusDispatchCmd pointBitmatrixCullCollab;
        ForwardPlusDispatchCmd pointBitmatrixCullNative;
        ForwardPlusDispatchCmd pointBitmatrixCompact;

        ForwardPlusDispatchCmd spotBitmatrixCullCollab;
        ForwardPlusDispatchCmd spotBitmatrixCullNative;
        ForwardPlusDispatchCmd spotBitmatrixCompact;

        // Linked List (UE-style)
        ForwardPlusDispatchCmd pointLinkedListBuildCollab;
        ForwardPlusDispatchCmd pointLinkedListBuildNative;
        ForwardPlusDispatchCmd pointLinkedListCompact;

        ForwardPlusDispatchCmd spotLinkedListBuildCollab;
        ForwardPlusDispatchCmd spotLinkedListBuildNative;
        ForwardPlusDispatchCmd spotLinkedListCompact;
    };

    struct SYN_API ForwardPlusDrawGroup : public IDrawGroup 
    {
        ForwardPlusDrawGroup(uint32_t frameCount);	
        virtual void CoherentToGpuBufferSync(VkCommandBuffer cmd, uint32_t frameIndex) override;
        void CheckResize(
            uint32_t tileSize,
            uint32_t width,
            uint32_t height,
            uint32_t frameIndex,
            uint32_t pointLightCount = 0,
            uint32_t spotLightCount = 0,
            ForwardPlusTechnique technique = ForwardPlusTechnique::DHAC,
            ClusterLightCullingAlgorithm algorithm = ClusterLightCullingAlgorithm::Bitmatrix,
            uint32_t maxSlicesPerTile = 32
        );

        RenderBuffer tileGridBuffer;
        RenderBuffer clusterListBuffer;
        RenderBuffer clusterCountBuffer;

        RenderBuffer dispatchArgsBuffer;

        RenderBuffer pointLightIndexBuffer;
        RenderBuffer spotLightIndexBuffer;

        // Dedicated Transparent cluster buffers (allocated lazily for techniques with separated Opaque/Transparent clustering: DBC, DBBC, future separated DHAC)
        RenderBuffer transparentTileGridBuffer;
        RenderBuffer transparentClusterListBuffer;
        RenderBuffer transparentClusterCountBuffer;
        RenderBuffer transparentPointLightIndexBuffer;
        RenderBuffer transparentSpotLightIndexBuffer;

        static bool UsesSeparatedTransparentClusters(ForwardPlusTechnique technique) {
            return technique == ForwardPlusTechnique::DHBAC
                || technique == ForwardPlusTechnique::DBC
                || technique == ForwardPlusTechnique::DBBC
                || technique == ForwardPlusTechnique::DBAC;
        }

        RenderBuffer& GetTileGridBuffer(ClusterPassDomain domain) {
            return (domain == ClusterPassDomain::Transparent) ? transparentTileGridBuffer : tileGridBuffer;
        }
        RenderBuffer& GetClusterListBuffer(ClusterPassDomain domain) {
            return (domain == ClusterPassDomain::Transparent) ? transparentClusterListBuffer : clusterListBuffer;
        }
        RenderBuffer& GetClusterCountBuffer(ClusterPassDomain domain) {
            return (domain == ClusterPassDomain::Transparent) ? transparentClusterCountBuffer : clusterCountBuffer;
        }
        RenderBuffer& GetPointLightIndexBuffer(ClusterPassDomain domain) {
            return (domain == ClusterPassDomain::Transparent) ? transparentPointLightIndexBuffer : pointLightIndexBuffer;
        }
        RenderBuffer& GetSpotLightIndexBuffer(ClusterPassDomain domain) {
            return (domain == ClusterPassDomain::Transparent) ? transparentSpotLightIndexBuffer : spotLightIndexBuffer;
        }
        RenderBuffer& GetClusterWireframeCmdBuffer(ClusterPassDomain domain) {
            return (domain == ClusterPassDomain::Transparent) ? transparentClusterWireframeCmdBuffer : opaqueClusterWireframeCmdBuffer;
        }

        // Debug cluster wireframe indirect draw command buffers (VkDrawIndirectCommand)
        RenderBuffer opaqueClusterWireframeCmdBuffer;
        RenderBuffer transparentClusterWireframeCmdBuffer;

        // Radix Sort Pairs buffers (allocated lazily when RadixSort algorithm is active)
        RenderBuffer pointRadixKeyBuffer;
        RenderBuffer spotRadixKeyBuffer;
        RenderBuffer pointRadixPairCountBuffer;
        RenderBuffer spotRadixPairCountBuffer;
        RenderBuffer pointRadixTempBuffer;
        RenderBuffer spotRadixTempBuffer;

        // Bitmatrix buffers (allocated lazily when Bitmatrix algorithm is active)
        RenderBuffer pointBitmatrixBuffer;
        RenderBuffer spotBitmatrixBuffer;

        // Linked List buffers (allocated lazily when LinkedList algorithm is active)
        RenderBuffer pointLinkedListHeadBuffer;
        RenderBuffer spotLinkedListHeadBuffer;
        RenderBuffer pointLinkedListNodeBuffer;
        RenderBuffer spotLinkedListNodeBuffer;
        RenderBuffer pointLinkedListCounterBuffer;
        RenderBuffer spotLinkedListCounterBuffer;

        uint32_t maxClusters = 0;
        uint32_t transparentMaxClusters = 0;
    };
}