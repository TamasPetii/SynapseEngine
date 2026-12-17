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

#ifndef SYN_INCLUDES_COMMON_FORWARD_PLUS_GLSL
#define SYN_INCLUDES_COMMON_FORWARD_PLUS_GLSL

#include "../Core.glsl"
#include "IndirectCommand.glsl"

struct TileData {
    float minZ;
    float maxZ;
    uint sliceCount;
    uint clusterBaseOffset;
    uint64_t sliceMask;
};

struct ClusterData {
    uint tileIndex;
    uint sliceIndex; 
    float minZ;
    float maxZ;
    
    uint pointLightCount;
    uint pointLightOffset;
    uint spotLightCount;
    uint spotLightOffset;

    uint depthMask;
};

layout(buffer_reference, std430) restrict buffer TileGridBuffer { 
    TileData data[]; 
};

layout(buffer_reference, std430) restrict buffer ClusterListBuffer { 
    ClusterData data[]; 
};

layout(buffer_reference, std430) restrict buffer LightIndexListBuffer { 
    uint data[]; 
};

layout(buffer_reference, std430) restrict buffer ClusterPairCountBuffer {
    uint data;
};

layout(buffer_reference, std430) restrict buffer ClusterPairKeyBuffer {
    uint data[];
};

layout(buffer_reference, std430) restrict buffer ClusterBitmatrixBuffer {
    uint data[];
};

struct ClusterLightLinkNode {
    uint lightIndex;
    uint nextLink;
};

struct ClusterLinkedListCounters {
    uint nextLink;
    uint nextCompactOffset;
};

layout(buffer_reference, std430) restrict buffer ClusterLinkedListHeadBuffer {
    uint data[];
};

layout(buffer_reference, std430) restrict buffer ClusterLinkedListNodeBuffer {
    ClusterLightLinkNode data[];
};

layout(buffer_reference, std430) restrict buffer ClusterLinkedListCounterBuffer {
    ClusterLinkedListCounters data;
};


#define GET_TILE_DATA(addr, idx)                 TileGridBuffer(addr).data[idx]
#define GET_CLUSTER_DATA(addr, idx)              ClusterListBuffer(addr).data[idx]
#define GET_LIGHT_INDEX(addr, idx)               LightIndexListBuffer(addr).data[idx]
#define GET_CLUSTER_COUNT(addr)                  GET_VK_DISPATCH_CMD(addr).groupCountX
#define GET_RADIX_PAIR_COUNT(addr)               ClusterPairCountBuffer(addr).data
#define GET_RADIX_PAIR_KEY(addr, idx)            ClusterPairKeyBuffer(addr).data[idx]
#define GET_BITMATRIX_WORD(addr, idx)            ClusterBitmatrixBuffer(addr).data[idx]
#define GET_LINKED_LIST_HEAD(addr, idx)          ClusterLinkedListHeadBuffer(addr).data[idx]
#define GET_LINKED_LIST_NODE(addr, idx)          ClusterLinkedListNodeBuffer(addr).data[idx]
#define GET_LINKED_LIST_NEXT_LINK(addr)          ClusterLinkedListCounterBuffer(addr).data.nextLink
#define GET_LINKED_LIST_COMPACT_OFFSET(addr)     ClusterLinkedListCounterBuffer(addr).data.nextCompactOffset

#endif