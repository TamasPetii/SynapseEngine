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

#include "ForwardPlusDrawGroup.h"

namespace Syn
{
    ForwardPlusDrawGroup::ForwardPlusDrawGroup(uint32_t frameCount)
    {
        VkBufferUsageFlags storageUsage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
        VkBufferUsageFlags storageTransferUsage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
        VkBufferUsageFlags indirectUsage = VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;

        tileGridBuffer.Initialize({ "ForwardPlusDrawGroup_TileGridBuffer", BufferStrategy::GpuOnly, frameCount, 24, storageUsage, 3000, 6000 });
		tileGridBuffer.UpdateCapacityAll(1); 

        clusterListBuffer.Initialize({ "ForwardPlusDrawGroup_ClusterListBuffer", BufferStrategy::GpuOnly, frameCount, 36, storageUsage, 48000, 96000 });
        clusterListBuffer.UpdateCapacityAll(1);

        clusterCountBuffer.Initialize({ "ForwardPlusDrawGroup_ClusterCountBuffer", BufferStrategy::GpuOnly, frameCount, sizeof(VkDispatchIndirectCommand), indirectUsage, 1, 1});
        clusterCountBuffer.UpdateCapacityAll(1);

        dispatchArgsBuffer.Initialize({ "ForwardPlusDrawGroup_DispatchArgsBuffer", BufferStrategy::GpuOnly, frameCount, sizeof(ForwardPlusDispatchArgs), indirectUsage, 1, 1 });
        dispatchArgsBuffer.UpdateCapacityAll(1);

        pointLightIndexBuffer.Initialize({ "ForwardPlusDrawGroup_PointLightIndexBuffer", BufferStrategy::GpuOnly, frameCount, sizeof(uint32_t), storageUsage, 10000, 20000 });
        pointLightIndexBuffer.UpdateCapacityAll(1);
        
        spotLightIndexBuffer.Initialize({ "ForwardPlusDrawGroup_SpotLightIndexBuffer", BufferStrategy::GpuOnly, frameCount, sizeof(uint32_t), storageUsage, 10000, 20000 });
        spotLightIndexBuffer.UpdateCapacityAll(1);

        // Dedicated Transparent cluster buffers
        transparentTileGridBuffer.Initialize({ "ForwardPlusDrawGroup_TransparentTileGridBuffer", BufferStrategy::GpuOnly, frameCount, 24, storageUsage, 3000, 6000 });
        transparentTileGridBuffer.UpdateCapacityAll(1);

        transparentClusterListBuffer.Initialize({ "ForwardPlusDrawGroup_TransparentClusterListBuffer", BufferStrategy::GpuOnly, frameCount, 36, storageUsage, 48000, 96000 });
        transparentClusterListBuffer.UpdateCapacityAll(1);

        transparentClusterCountBuffer.Initialize({ "ForwardPlusDrawGroup_TransparentClusterCountBuffer", BufferStrategy::GpuOnly, frameCount, sizeof(VkDispatchIndirectCommand), indirectUsage, 1, 1 });
        transparentClusterCountBuffer.UpdateCapacityAll(1);

        transparentPointLightIndexBuffer.Initialize({ "ForwardPlusDrawGroup_TransparentPointLightIndexBuffer", BufferStrategy::GpuOnly, frameCount, sizeof(uint32_t), storageUsage, 10000, 20000 });
        transparentPointLightIndexBuffer.UpdateCapacityAll(1);

        transparentSpotLightIndexBuffer.Initialize({ "ForwardPlusDrawGroup_TransparentSpotLightIndexBuffer", BufferStrategy::GpuOnly, frameCount, sizeof(uint32_t), storageUsage, 10000, 20000 });
        transparentSpotLightIndexBuffer.UpdateCapacityAll(1);

        // Debug cluster wireframe indirect draw command buffers
        opaqueClusterWireframeCmdBuffer.Initialize({ "ForwardPlusDrawGroup_OpaqueClusterWireframeCmdBuffer", BufferStrategy::GpuOnly, frameCount, sizeof(VkDrawIndirectCommand), indirectUsage, 1, 1 });
        opaqueClusterWireframeCmdBuffer.UpdateCapacityAll(1);

        transparentClusterWireframeCmdBuffer.Initialize({ "ForwardPlusDrawGroup_TransparentClusterWireframeCmdBuffer", BufferStrategy::GpuOnly, frameCount, sizeof(VkDrawIndirectCommand), indirectUsage, 1, 1 });
        transparentClusterWireframeCmdBuffer.UpdateCapacityAll(1);

        // Radix Sort Pairs buffers
        pointRadixKeyBuffer.Initialize({ "ForwardPlusDrawGroup_PointRadixKeyBuffer", BufferStrategy::GpuOnly, frameCount, sizeof(uint32_t), storageTransferUsage, 65536, 131072 });
        pointRadixKeyBuffer.UpdateCapacityAll(1);

        spotRadixKeyBuffer.Initialize({ "ForwardPlusDrawGroup_SpotRadixKeyBuffer", BufferStrategy::GpuOnly, frameCount, sizeof(uint32_t), storageTransferUsage, 65536, 131072 });
        spotRadixKeyBuffer.UpdateCapacityAll(1);

        pointRadixPairCountBuffer.Initialize({ "ForwardPlusDrawGroup_PointRadixPairCountBuffer", BufferStrategy::GpuOnly, frameCount, sizeof(uint32_t), storageTransferUsage, 1, 1 });
        pointRadixPairCountBuffer.UpdateCapacityAll(1);

        spotRadixPairCountBuffer.Initialize({ "ForwardPlusDrawGroup_SpotRadixPairCountBuffer", BufferStrategy::GpuOnly, frameCount, sizeof(uint32_t), storageTransferUsage, 1, 1 });
        spotRadixPairCountBuffer.UpdateCapacityAll(1);

        pointRadixTempBuffer.Initialize({ "ForwardPlusDrawGroup_PointRadixTempBuffer", BufferStrategy::GpuOnly, frameCount, 1, storageTransferUsage, 65536, 131072 });
        pointRadixTempBuffer.UpdateCapacityAll(1);

        spotRadixTempBuffer.Initialize({ "ForwardPlusDrawGroup_SpotRadixTempBuffer", BufferStrategy::GpuOnly, frameCount, 1, storageTransferUsage, 65536, 131072 });
        spotRadixTempBuffer.UpdateCapacityAll(1);

        // Bitmatrix buffers
        pointBitmatrixBuffer.Initialize({ "ForwardPlusDrawGroup_PointBitmatrixBuffer", BufferStrategy::GpuOnly, frameCount, sizeof(uint32_t), storageUsage, 65536, 131072 });
        pointBitmatrixBuffer.UpdateCapacityAll(1);

        spotBitmatrixBuffer.Initialize({ "ForwardPlusDrawGroup_SpotBitmatrixBuffer", BufferStrategy::GpuOnly, frameCount, sizeof(uint32_t), storageUsage, 65536, 131072 });
        spotBitmatrixBuffer.UpdateCapacityAll(1);

        // Linked List (UE-style) buffers
        pointLinkedListHeadBuffer.Initialize({ "ForwardPlusDrawGroup_PointLinkedListHeadBuffer", BufferStrategy::GpuOnly, frameCount, sizeof(uint32_t), storageTransferUsage, 48000, 96000 });
        pointLinkedListHeadBuffer.UpdateCapacityAll(1);

        spotLinkedListHeadBuffer.Initialize({ "ForwardPlusDrawGroup_SpotLinkedListHeadBuffer", BufferStrategy::GpuOnly, frameCount, sizeof(uint32_t), storageTransferUsage, 48000, 96000 });
        spotLinkedListHeadBuffer.UpdateCapacityAll(1);

        // 8 bytes per ClusterLightLinkNode { uint lightIndex; uint nextLink; }
        pointLinkedListNodeBuffer.Initialize({ "ForwardPlusDrawGroup_PointLinkedListNodeBuffer", BufferStrategy::GpuOnly, frameCount, sizeof(uint32_t) * 2, storageUsage, 65536, 131072 });
        pointLinkedListNodeBuffer.UpdateCapacityAll(1);

        spotLinkedListNodeBuffer.Initialize({ "ForwardPlusDrawGroup_SpotLinkedListNodeBuffer", BufferStrategy::GpuOnly, frameCount, sizeof(uint32_t) * 2, storageUsage, 65536, 131072 });
        spotLinkedListNodeBuffer.UpdateCapacityAll(1);

        // 2 uint32 counters: [0] = nextLink, [1] = nextCompactOffset
        pointLinkedListCounterBuffer.Initialize({ "ForwardPlusDrawGroup_PointLinkedListCounterBuffer", BufferStrategy::GpuOnly, frameCount, sizeof(uint32_t) * 2, storageTransferUsage, 1, 1 });
        pointLinkedListCounterBuffer.UpdateCapacityAll(1);

        spotLinkedListCounterBuffer.Initialize({ "ForwardPlusDrawGroup_SpotLinkedListCounterBuffer", BufferStrategy::GpuOnly, frameCount, sizeof(uint32_t) * 2, storageTransferUsage, 1, 1 });
        spotLinkedListCounterBuffer.UpdateCapacityAll(1);
    }

    void ForwardPlusDrawGroup::CoherentToGpuBufferSync(VkCommandBuffer cmd, uint32_t frameIndex) {

    }

    void ForwardPlusDrawGroup::CheckResize(
        uint32_t tileSize,
        uint32_t width,
        uint32_t height,
        uint32_t frameIndex,
        uint32_t pointLightCount,
        uint32_t spotLightCount,
        ForwardPlusTechnique technique,
        ClusterLightCullingAlgorithm algorithm,
        uint32_t maxSlicesPerTile)
    {
        uint32_t gridX = ComputeGroupSize::CalculateDispatchCount(width, tileSize);
        uint32_t gridY = ComputeGroupSize::CalculateDispatchCount(height, tileSize);

        uint64_t clampedMaxSlices = std::clamp<uint64_t>(maxSlicesPerTile, 1ull, 64ull);
        uint64_t techniqueMaxSlices = clampedMaxSlices;
        if (technique == ForwardPlusTechnique::DBC || technique == ForwardPlusTechnique::DBBC) {
            techniqueMaxSlices = 1ull;
        }

        uint64_t techniqueMaxClusters = static_cast<uint64_t>(gridX) * static_cast<uint64_t>(gridY) * techniqueMaxSlices;
        maxClusters = static_cast<uint32_t>(std::max<uint64_t>(techniqueMaxClusters, 1ull));

        tileGridBuffer.UpdateCapacity(frameIndex, std::max<uint64_t>(static_cast<uint64_t>(gridX) * static_cast<uint64_t>(gridY), 1ull));
        clusterListBuffer.UpdateCapacity(frameIndex, maxClusters);

        // Cap per-frame light index buffers at 128 MB each (33.5M uint32 indices) to prevent VMA OOM / uint32 overflow at 8x8 tiles.
        constexpr uint64_t MAX_LIGHT_INDICES = 33'554'432ull;

        uint64_t totalPointLightIndices = std::clamp<uint64_t>(
            techniqueMaxClusters * std::max<uint64_t>(pointLightCount, 1ull),
            1ull,
            MAX_LIGHT_INDICES
        );
        uint64_t totalSpotLightIndices = std::clamp<uint64_t>(
            techniqueMaxClusters * std::max<uint64_t>(spotLightCount, 1ull),
            1ull,
            MAX_LIGHT_INDICES
        );

        pointLightIndexBuffer.UpdateCapacity(frameIndex, totalPointLightIndices);
        spotLightIndexBuffer.UpdateCapacity(frameIndex, totalSpotLightIndices);

        uint64_t scratchMaxClusters = techniqueMaxClusters;
        uint64_t scratchMaxPointIndices = pointLightIndexBuffer.GetElementCount(frameIndex);
        uint64_t scratchMaxSpotIndices = spotLightIndexBuffer.GetElementCount(frameIndex);

        if (UsesSeparatedTransparentClusters(technique)) {
            uint64_t transparentMaxSlices = (technique == ForwardPlusTechnique::DBAC || technique == ForwardPlusTechnique::DHBAC) ? clampedMaxSlices : 1ull;
            uint64_t transparentClusterCap = static_cast<uint64_t>(gridX) * static_cast<uint64_t>(gridY) * transparentMaxSlices;
            transparentMaxClusters = static_cast<uint32_t>(std::max<uint64_t>(transparentClusterCap, 1ull));

            transparentTileGridBuffer.UpdateCapacity(frameIndex, std::max<uint64_t>(static_cast<uint64_t>(gridX) * static_cast<uint64_t>(gridY), 1ull));
            transparentClusterListBuffer.UpdateCapacity(frameIndex, transparentMaxClusters);

            uint64_t totalTransparentPointLightIndices = std::clamp<uint64_t>(
                transparentClusterCap * std::max<uint64_t>(pointLightCount, 1ull),
                1ull,
                MAX_LIGHT_INDICES
            );
            uint64_t totalTransparentSpotLightIndices = std::clamp<uint64_t>(
                transparentClusterCap * std::max<uint64_t>(spotLightCount, 1ull),
                1ull,
                MAX_LIGHT_INDICES
            );

            transparentPointLightIndexBuffer.UpdateCapacity(frameIndex, totalTransparentPointLightIndices);
            transparentSpotLightIndexBuffer.UpdateCapacity(frameIndex, totalTransparentSpotLightIndices);

            scratchMaxClusters = std::max<uint64_t>(scratchMaxClusters, transparentClusterCap);
            scratchMaxPointIndices = std::max<uint64_t>(scratchMaxPointIndices, transparentPointLightIndexBuffer.GetElementCount(frameIndex));
            scratchMaxSpotIndices = std::max<uint64_t>(scratchMaxSpotIndices, transparentSpotLightIndexBuffer.GetElementCount(frameIndex));
        } else {
            transparentMaxClusters = 0u;
            transparentTileGridBuffer.UpdateCapacity(frameIndex, 1ull);
            transparentClusterListBuffer.UpdateCapacity(frameIndex, 1ull);
            transparentPointLightIndexBuffer.UpdateCapacity(frameIndex, 1ull);
            transparentSpotLightIndexBuffer.UpdateCapacity(frameIndex, 1ull);
        }

        if (algorithm == ClusterLightCullingAlgorithm::RadixSort) {
            constexpr uint64_t MAX_RADIX_PAIRS = 16'777'216ull;

            uint64_t pointCap = std::min<uint64_t>(
                scratchMaxPointIndices,
                std::min<uint64_t>(scratchMaxClusters * std::max<uint64_t>(pointLightCount, 1ull), MAX_RADIX_PAIRS)
            );
            uint64_t spotCap = std::min<uint64_t>(
                scratchMaxSpotIndices,
                std::min<uint64_t>(scratchMaxClusters * std::max<uint64_t>(spotLightCount, 1ull), MAX_RADIX_PAIRS)
            );

            pointRadixKeyBuffer.UpdateCapacity(frameIndex, std::max<uint64_t>(pointCap, 1ull));
            spotRadixKeyBuffer.UpdateCapacity(frameIndex, std::max<uint64_t>(spotCap, 1ull));
        } else {
            pointRadixKeyBuffer.UpdateCapacity(frameIndex, 1ull);
            spotRadixKeyBuffer.UpdateCapacity(frameIndex, 1ull);
            pointRadixTempBuffer.UpdateCapacity(frameIndex, 1ull);
            spotRadixTempBuffer.UpdateCapacity(frameIndex, 1ull);
        }

        if (algorithm == ClusterLightCullingAlgorithm::Bitmatrix) {
            constexpr uint64_t MAX_BITMATRIX_WORDS = 33'554'432ull;

            uint64_t pointWordsPerCluster = std::max<uint64_t>((static_cast<uint64_t>(pointLightCount) + 31ull) / 32ull, 1ull);
            uint64_t spotWordsPerCluster  = std::max<uint64_t>((static_cast<uint64_t>(spotLightCount) + 31ull) / 32ull, 1ull);

            uint64_t pointBitmatrixWords = std::min<uint64_t>(scratchMaxClusters * pointWordsPerCluster, MAX_BITMATRIX_WORDS);
            uint64_t spotBitmatrixWords  = std::min<uint64_t>(scratchMaxClusters * spotWordsPerCluster, MAX_BITMATRIX_WORDS);

            pointBitmatrixBuffer.UpdateCapacity(frameIndex, std::max<uint64_t>(pointBitmatrixWords, 1ull));
            spotBitmatrixBuffer.UpdateCapacity(frameIndex, std::max<uint64_t>(spotBitmatrixWords, 1ull));
        } else {
            pointBitmatrixBuffer.UpdateCapacity(frameIndex, 1ull);
            spotBitmatrixBuffer.UpdateCapacity(frameIndex, 1ull);
        }

        if (algorithm == ClusterLightCullingAlgorithm::LinkedList) {
            constexpr uint64_t MAX_LINKED_LIST_NODES = 16'777'216ull;

            uint64_t headCap = std::max<uint64_t>(scratchMaxClusters, 1ull);
            pointLinkedListHeadBuffer.UpdateCapacity(frameIndex, headCap);
            spotLinkedListHeadBuffer.UpdateCapacity(frameIndex, headCap);

            uint64_t pointNodeCap = std::min<uint64_t>(
                scratchMaxPointIndices,
                std::min<uint64_t>(scratchMaxClusters * std::max<uint64_t>(pointLightCount, 1ull), MAX_LINKED_LIST_NODES)
            );
            uint64_t spotNodeCap = std::min<uint64_t>(
                scratchMaxSpotIndices,
                std::min<uint64_t>(scratchMaxClusters * std::max<uint64_t>(spotLightCount, 1ull), MAX_LINKED_LIST_NODES)
            );

            pointLinkedListNodeBuffer.UpdateCapacity(frameIndex, std::max<uint64_t>(pointNodeCap, 1ull));
            spotLinkedListNodeBuffer.UpdateCapacity(frameIndex, std::max<uint64_t>(spotNodeCap, 1ull));
        } else {
            pointLinkedListHeadBuffer.UpdateCapacity(frameIndex, 1ull);
            spotLinkedListHeadBuffer.UpdateCapacity(frameIndex, 1ull);
            pointLinkedListNodeBuffer.UpdateCapacity(frameIndex, 1ull);
            spotLinkedListNodeBuffer.UpdateCapacity(frameIndex, 1ull);
        }
    }
}