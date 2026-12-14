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

#ifndef SYN_INCLUDES_PUSH_CONSTANTS_CLUSTER_RADIX_PC_GLSL
#define SYN_INCLUDES_PUSH_CONSTANTS_CLUSTER_RADIX_PC_GLSL

#include "../SharedGpuTypes.glsl"

struct ClusterRadixPC {
    uint64_t frameGlobalContextBufferAddr;
    uint64_t dispatchArgsBufferAddr;
    uint64_t clusterCountBufferAddr;
    uint64_t clusterListBufferAddr;
    uint64_t lightIndexListBufferAddr;
    uint64_t pairKeysBufferAddr;
    uint64_t pairCountBufferAddr;
    uint maxPairCapacity;
    uint _pad;
};

#endif
