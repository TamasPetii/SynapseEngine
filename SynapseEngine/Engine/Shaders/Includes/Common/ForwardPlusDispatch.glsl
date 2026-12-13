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

#ifndef SYN_INCLUDES_COMMON_FORWARD_PLUS_DISPATCH_GLSL
#define SYN_INCLUDES_COMMON_FORWARD_PLUS_DISPATCH_GLSL

#include "../Core.glsl"

#define MAX_FAST_PATH_LIGHTS 512

struct ForwardPlusDispatchArgs {
    // Shared Fast Path (<= MAX_FAST_PATH_LIGHTS)
    uvec4 pointFastPathCollab;
    uvec4 pointFastPathNative;
    uvec4 spotFastPathCollab;
    uvec4 spotFastPathNative;

    // Double Culling (Collaborative)
    uvec4 pointScalableCount;
    uvec4 pointScalablePrefixSum;
    uvec4 pointScalableWrite;

    uvec4 spotScalableCount;
    uvec4 spotScalablePrefixSum;
    uvec4 spotScalableWrite;

    // Double Culling (Native 1 Thread / Light)
    uvec4 pointNativeCount;
    uvec4 pointNativePrefixSum;
    uvec4 pointNativeWrite;

    uvec4 spotNativeCount;
    uvec4 spotNativePrefixSum;
    uvec4 spotNativeWrite;

    // Radix Sort Pairs
    uvec4 pointRadixEmitCollab;
    uvec4 pointRadixEmitNative;
    uvec4 pointRadixFinalize;

    uvec4 spotRadixEmitCollab;
    uvec4 spotRadixEmitNative;
    uvec4 spotRadixFinalize;

    // Bitmatrix
    uvec4 pointBitmatrixCullCollab;
    uvec4 pointBitmatrixCullNative;
    uvec4 pointBitmatrixCompact;

    uvec4 spotBitmatrixCullCollab;
    uvec4 spotBitmatrixCullNative;
    uvec4 spotBitmatrixCompact;

    // Linked List (UE-style)
    uvec4 pointLinkedListBuildCollab;
    uvec4 pointLinkedListBuildNative;
    uvec4 pointLinkedListCompact;

    uvec4 spotLinkedListBuildCollab;
    uvec4 spotLinkedListBuildNative;
    uvec4 spotLinkedListCompact;
};

layout(buffer_reference, std430) restrict buffer ForwardPlusDispatchArgsBuffer { 
    ForwardPlusDispatchArgs data; 
};

#define GET_FORWARD_PLUS_DISPATCH_ARGS(addr) ForwardPlusDispatchArgsBuffer(addr).data

#endif