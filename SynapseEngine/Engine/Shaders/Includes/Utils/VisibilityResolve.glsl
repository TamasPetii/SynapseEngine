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

#ifndef SYN_INCLUDES_UTILS_VISIBILITY_RESOLVE_GLSL
#define SYN_INCLUDES_UTILS_VISIBILITY_RESOLVE_GLSL

#include "../Common/FrameGlobalContext.glsl"
#include "../Common/Visibility.glsl"
#include "../Common/Mesh.glsl"
#include "../Common/Model.glsl"

struct ResolvedVisibility {
    uint entityId;
    uint drawDescriptorIdx;
    uint modelIndex;
    uint meshIndex;
    uint nodeIndex;
    uint lodIndex;
    uint isMeshletPipeline;
    uint localMeshletIndex;
    uint globalMeshletIndex;
    uint localTriangleIndex;
    uvec3 vertexIndices;
};

// Resolves a split visibility sample (entityId from R32_UINT, visData = (drawDescriptorIdx, primitivePayload) from R32G32_UINT)
// via MeshDrawDescriptor to its exact mesh/node/LOD metadata and triangle vertex indices.
bool ResolveVisibilityPixel(FrameGlobalContext ctx, uint entityId, uvec2 visData, out ResolvedVisibility outVis) {
    outVis.entityId           = INVALID_INDEX;
    outVis.drawDescriptorIdx  = INVALID_INDEX;
    outVis.modelIndex         = INVALID_INDEX;
    outVis.meshIndex          = INVALID_INDEX;
    outVis.nodeIndex          = INVALID_INDEX;
    outVis.lodIndex           = 0u;
    outVis.isMeshletPipeline  = 0u;
    outVis.localMeshletIndex  = 0u;
    outVis.globalMeshletIndex = 0u;
    outVis.localTriangleIndex = 0u;
    outVis.vertexIndices      = uvec3(0u);

    if (entityId == INVALID_INDEX || visData.x == INVALID_INDEX) {
        return false;
    }

    outVis.entityId          = entityId;
    outVis.drawDescriptorIdx = visData.x;

    MeshDrawDescriptor desc = GET_DRAW_DESCRIPTOR(ctx.globalIndirectCommandDescriptorBufferAddr, outVis.drawDescriptorIdx);
    outVis.modelIndex        = desc.modelIndex;
    outVis.meshIndex         = desc.meshIndex;
    outVis.nodeIndex         = desc.nodeIndex;
    outVis.lodIndex          = desc.lodIndex;
    outVis.isMeshletPipeline = desc.isMeshletPipeline;

    GpuModelAddresses addrs = GET_MODEL_ADDRESSES(ctx.modelAddressBufferAddr, desc.modelIndex);
    if (addrs.isReady == 0u) {
        return false;
    }

    uint flatLodIndex = (desc.meshIndex * 4u) + desc.lodIndex;

    if (desc.isMeshletPipeline == VIS_PIPELINE_MESH_SHADER) {
        outVis.localMeshletIndex  = UNPACK_VIS_MS_LOCAL_MESHLET(visData.y);
        outVis.localTriangleIndex = UNPACK_VIS_MS_TRIANGLE(visData.y);

        GpuMeshletDrawDescriptor submeshDraw = GET_MESHLET_DRAW_DESC(addrs.meshletDrawDescriptors, flatLodIndex);
        outVis.globalMeshletIndex = submeshDraw.meshletOffset + outVis.localMeshletIndex;

        GpuMeshletDescriptor meshlet = GET_MESHLET_DESC(addrs.meshletDescriptors, outVis.globalMeshletIndex);
        uint triBase = meshlet.triangleIndicesOffset + (outVis.localTriangleIndex * 3u);

        uint lv0 = uint(GET_MESHLET_TRIANGLE_INDEX(addrs.meshletTriangleIndices, triBase + 0u));
        uint lv1 = uint(GET_MESHLET_TRIANGLE_INDEX(addrs.meshletTriangleIndices, triBase + 1u));
        uint lv2 = uint(GET_MESHLET_TRIANGLE_INDEX(addrs.meshletTriangleIndices, triBase + 2u));

        outVis.vertexIndices = uvec3(
            GET_MESHLET_VERTEX_INDEX(addrs.meshletVertexIndices, meshlet.vertexIndicesOffset + lv0),
            GET_MESHLET_VERTEX_INDEX(addrs.meshletVertexIndices, meshlet.vertexIndicesOffset + lv1),
            GET_MESHLET_VERTEX_INDEX(addrs.meshletVertexIndices, meshlet.vertexIndicesOffset + lv2)
        );
    } else {
        outVis.localTriangleIndex = UNPACK_VIS_TRAD_TRIANGLE(visData.y);

        GpuMeshDescriptor meshDesc = GET_MESH_DESC(addrs.meshDescriptors, flatLodIndex);
        uint idxBase = meshDesc.indexOffset + (outVis.localTriangleIndex * 3u);

        outVis.vertexIndices = uvec3(
            GET_INDEX(addrs.indices, idxBase + 0u),
            GET_INDEX(addrs.indices, idxBase + 1u),
            GET_INDEX(addrs.indices, idxBase + 2u)
        );
    }

    return true;
}

#endif
