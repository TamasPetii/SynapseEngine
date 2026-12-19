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

#ifndef SYN_INCLUDES_COMMON_GPU_FRAME_STATS_GLSL
#define SYN_INCLUDES_COMMON_GPU_FRAME_STATS_GLSL

#include "../SharedGpuTypes.glsl"

struct GpuDomainCullingCounters {
    uint chunksCulledFrustum;
    uint chunksCulledHiz;

    uint visibleModels;
    uint modelsCulledFrustum;
    uint modelsCulledHiz;
    uint modelsCulledSmall;

    uint visibleMeshes;
    uint meshesCulledFrustum;
    uint meshesCulledHiz;
    uint meshesCulledSmall;

    uint meshletsTested;
    uint meshletsSurviving;
    uint meshletsCulledCone;
    uint meshletsCulledFrustum;
    uint meshletsCulledHiz;
    uint taskWorkgroups;
};

struct GpuFrameStats {
    GpuDomainCullingCounters scene;
    GpuDomainCullingCounters dirShadow;
    GpuDomainCullingCounters pointShadow;
    GpuDomainCullingCounters spotShadow;
};

#ifndef __cplusplus

layout(buffer_reference, std430) buffer GpuFrameStatsBuffer {
    GpuFrameStats data;
};

#define GET_GPU_FRAME_STATS(addr) GpuFrameStatsBuffer(addr).data

#ifdef SYN_ENABLE_GPU_STATS

#define SYN_STAT_ADD_SUBGROUP(ctx, domain, field, count) \
    do { \
        if ((ctx).gpuStatsBufferAddr != 0ul) { \
            uint _synStatSg = subgroupAdd(count); \
            if (subgroupElect() && _synStatSg > 0u) { \
                atomicAdd(GET_GPU_FRAME_STATS((ctx).gpuStatsBufferAddr).domain.field, _synStatSg); \
            } \
        } \
    } while (false)

#define SYN_STAT_ADD_VISIBLE_MODEL_SUBGROUP(ctx, domain) \
    SYN_STAT_ADD_SUBGROUP(ctx, domain, visibleModels, 1u)

#define SYN_STAT_ADD_VISIBLE_MESHES_SUBGROUP(ctx, domain, count) \
    SYN_STAT_ADD_SUBGROUP(ctx, domain, visibleMeshes, count)

#define SYN_STAT_RECORD_MESHLETS(ctx, domain, tested, surviving, cone, frustum, hiz) \
    do { \
        if ((ctx).gpuStatsBufferAddr != 0ul && (tested) > 0u) { \
            atomicAdd(GET_GPU_FRAME_STATS((ctx).gpuStatsBufferAddr).domain.taskWorkgroups, 1u); \
            atomicAdd(GET_GPU_FRAME_STATS((ctx).gpuStatsBufferAddr).domain.meshletsTested, (tested)); \
            if ((surviving) > 0u) atomicAdd(GET_GPU_FRAME_STATS((ctx).gpuStatsBufferAddr).domain.meshletsSurviving, (surviving)); \
            if ((cone) > 0u) atomicAdd(GET_GPU_FRAME_STATS((ctx).gpuStatsBufferAddr).domain.meshletsCulledCone, (cone)); \
            if ((frustum) > 0u) atomicAdd(GET_GPU_FRAME_STATS((ctx).gpuStatsBufferAddr).domain.meshletsCulledFrustum, (frustum)); \
            if ((hiz) > 0u) atomicAdd(GET_GPU_FRAME_STATS((ctx).gpuStatsBufferAddr).domain.meshletsCulledHiz, (hiz)); \
        } \
    } while (false)

#else

#define SYN_STAT_ADD_SUBGROUP(ctx, domain, field, count) do {} while (false)
#define SYN_STAT_ADD_VISIBLE_MODEL_SUBGROUP(ctx, domain) do {} while (false)
#define SYN_STAT_ADD_VISIBLE_MESHES_SUBGROUP(ctx, domain, count) do {} while (false)
#define SYN_STAT_RECORD_MESHLETS(ctx, domain, tested, surviving, cone, frustum, hiz) do {} while (false)

#endif

#endif

#endif
