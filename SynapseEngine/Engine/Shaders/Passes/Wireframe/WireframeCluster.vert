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

#version 460
#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_buffer_reference2 : require
#extension GL_EXT_shader_explicit_arithmetic_types_int64 : require

#include "../../Includes/Core.glsl"
#include "../../Includes/Common/FrameGlobalContext.glsl"
#include "../../Includes/Common/Camera.glsl"
#include "../../Includes/Common/Cluster.glsl"
#include "../../Includes/Utils/ClusterMath.glsl"

layout(location = 0) out vec4 outColor;

#include "../../Includes/PushConstants/WireframeClusterPC.glsl"

layout(push_constant) uniform PushConstants {
    WireframeClusterPC pc;
};

// 12 frustum cell edges (24 LINE_LIST vertices)
// Corners 0..3: near plane (TL, TR, BR, BL)
// Corners 4..7: far plane  (TL, TR, BR, BL)
const uint EDGE_CORNERS[24] = uint[24](
    0u, 1u,  1u, 2u,  2u, 3u,  3u, 0u,
    4u, 5u,  5u, 6u,  6u, 7u,  7u, 4u,
    0u, 4u,  1u, 5u,  2u, 6u,  3u, 7u
);

void main() {
    FrameGlobalContext ctx = GET_FRAME_CONTEXT(pc.frameGlobalContextBufferAddr);

    ClusterData cluster = GET_CLUSTER_DATA(pc.clusterListBufferAddr, gl_InstanceIndex);

    uint mainCamIdx = GET_SPARSE_INDEX(ctx.cameraSparseMapBufferAddr, ctx.mainCameraEntity);
    CameraComponent mainCam = GET_CAMERA(ctx.cameraBufferAddr, mainCamIdx);

    uint tileX = cluster.tileIndex % ctx.tileCountX;
    uint tileY = cluster.tileIndex / ctx.tileCountX;

    vec2 minUV = vec2(tileX * ctx.tileSize, tileY * ctx.tileSize) / vec2(ctx.screenWidth, ctx.screenHeight);
    vec2 maxUV = vec2((tileX + 1u) * ctx.tileSize, (tileY + 1u) * ctx.tileSize) / vec2(ctx.screenWidth, ctx.screenHeight);

    vec2 ndcMin = minUV * 2.0 - 1.0;
    vec2 ndcMax = maxUV * 2.0 - 1.0;

    uint cornerIdx = EDGE_CORNERS[gl_VertexIndex % 24u];
    uint quadCorner = cornerIdx & 3u;
    bool isFar = (cornerIdx >= 4u);

    vec2 cornerNdc;
    if (quadCorner == 0u)      cornerNdc = vec2(ndcMin.x, ndcMin.y); // TL
    else if (quadCorner == 1u) cornerNdc = vec2(ndcMax.x, ndcMin.y); // TR
    else if (quadCorner == 2u) cornerNdc = vec2(ndcMax.x, ndcMax.y); // BR
    else                       cornerNdc = vec2(ndcMin.x, ndcMax.y); // BL

    vec3 farRay = ScreenToView(vec4(cornerNdc, 1.0, 1.0), mainCam.projVulkanInv);
    float targetZ = isFar ? cluster.maxZ : cluster.minZ;
    vec3 viewPos = farRay * (targetZ / max(abs(farRay.z), 0.0001));

    // Transform main camera cluster frustum corner into world space, then project with active (debug) camera
    vec3 worldPos = (mainCam.viewInv * vec4(viewPos, 1.0)).xyz;

    uint activeCamIdx = GET_SPARSE_INDEX(ctx.cameraSparseMapBufferAddr, ctx.activeCameraEntity);
    CameraComponent activeCam = GET_CAMERA(ctx.cameraBufferAddr, activeCamIdx);

    gl_Position = activeCam.viewProjVulkan * vec4(worldPos, 1.0);
    outColor = pc.color;
}
