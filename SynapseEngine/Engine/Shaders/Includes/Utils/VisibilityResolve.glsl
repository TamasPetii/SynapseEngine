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

struct BarycentricDeriv {
    vec3 lambda;
    vec3 ddx;
    vec3 ddy;
    bool frontFacing;
};

// Computes exact perspective-correct barycentric coordinates and pixel-space partial derivatives
// directly in homogeneous clip space (Olano & Greer 1997). Safe even when vertices lie on or behind w <= 0.
BarycentricDeriv ComputePerspectiveBarycentrics(vec4 clip0, vec4 clip1, vec4 clip2, vec2 ndcPos, vec2 invScreenSize) {
    vec3 v0 = vec3(clip0.xy, clip0.w);
    vec3 v1 = vec3(clip1.xy, clip1.w);
    vec3 v2 = vec3(clip2.xy, clip2.w);

    vec3 e0 = cross(v1, v2);
    vec3 e1 = cross(v2, v0);
    vec3 e2 = cross(v0, v1);

    vec3 q = vec3(ndcPos, 1.0);
    vec3 E = vec3(dot(e0, q), dot(e1, q), dot(e2, q));
    float S = E.x + E.y + E.z;

    float invS = (abs(S) > 1e-20) ? (1.0 / S) : 0.0;
    vec3 lambda = E * invS;

    vec3 dEdx = vec3(e0.x, e1.x, e2.x);
    vec3 dEdy = vec3(e0.y, e1.y, e2.y);
    float dSdx = dEdx.x + dEdx.y + dEdx.z;
    float dSdy = dEdy.x + dEdy.y + dEdy.z;

    // Convert from NDC derivatives to pixel-space derivatives (dNDC/dPixel = 2 / screenSize)
    vec2 ndcPerPixel = 2.0 * invScreenSize;

    BarycentricDeriv result;
    result.lambda = lambda;
    result.ddx = (dEdx - lambda * dSdx) * (invS * ndcPerPixel.x);
    result.ddy = (dEdy - lambda * dSdy) * (invS * ndcPerPixel.y);
    // With Vulkan's Y-flipped clip space (projVulkan[1][1] *= -1) and VK_FRONT_FACE_COUNTER_CLOCKWISE,
    // front-facing triangles have negative homogeneous signed area (S < 0).
    result.frontFacing = (S < 0.0);
    return result;
}

vec2 InterpolateVec2(vec3 lambda, vec2 a, vec2 b, vec2 c) {
    return a * lambda.x + b * lambda.y + c * lambda.z;
}

vec3 InterpolateVec3(vec3 lambda, vec3 a, vec3 b, vec3 c) {
    return a * lambda.x + b * lambda.y + c * lambda.z;
}

#endif
