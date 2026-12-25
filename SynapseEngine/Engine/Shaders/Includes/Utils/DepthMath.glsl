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

#ifndef SYN_INCLUDES_UTILS_DEPTH_MATH_GLSL
#define SYN_INCLUDES_UTILS_DEPTH_MATH_GLSL

// Converts non-linear hardware depth to linear view-space depth [nearPlane, farPlane].
// - enableReverseZ == 0: Standard-Z (0.0 = near, 1.0 = far)
// - enableReverseZ == 1: Finite Reverse-Z (1.0 = near, 0.0 = far)
float ConvertDepthToLinear(float depth, float nearPlane, float farPlane, uint enableReverseZ) {
    if (enableReverseZ == 1u) {
        return (nearPlane * farPlane) / (nearPlane + depth * (farPlane - nearPlane));
    }
    return (nearPlane * farPlane) / (farPlane - depth * (farPlane - nearPlane));
}

// Standard-Z overload (used by shadow Hi-Z linearizers which remain Standard-Z).
float ConvertDepthToLinear(float depth, float nearPlane, float farPlane) {
    return ConvertDepthToLinear(depth, nearPlane, farPlane, 0u);
}

// Converts non-linear hardware depth to a 0..1 normalized linear depth (ALWAYS 0.0 = near, 1.0 = far).
// Because DepthPyramid stores this normalized linear range in both Standard-Z and Reverse-Z modes,
// Hi-Z downsampling (x = max, y = min), occlusion culling, and all Forward+ clustering passes stay unchanged.
float ConvertDepthToLinearNormalized(float depth, float nearPlane, float farPlane, uint enableReverseZ) {
    float linear = ConvertDepthToLinear(depth, nearPlane, farPlane, enableReverseZ);
    return (linear - nearPlane) / (farPlane - nearPlane);
}

// Standard-Z overload (used by shadow Hi-Z linearizers).
float ConvertDepthToLinearNormalized(float depth, float nearPlane, float farPlane) {
    return ConvertDepthToLinearNormalized(depth, nearPlane, farPlane, 0u);
}

// Converts a 0..1 normalized linear depth (0.0 = near, 1.0 = far) back to non-linear hardware depth
// matching the active depth convention (Standard-Z or Finite Reverse-Z).
float ConvertLinearNormalizedToDepth(float linearNormalized, float nearPlane, float farPlane, uint enableReverseZ) {
    float linear = mix(nearPlane, farPlane, linearNormalized);
    if (enableReverseZ == 1u) {
        return (nearPlane * (farPlane - linear)) / ((farPlane - nearPlane) * linear);
    }
    return (farPlane - (nearPlane * farPlane) / linear) / (farPlane - nearPlane);
}

float ConvertLinearNormalizedToDepth(float linearNormalized, float nearPlane, float farPlane) {
    return ConvertLinearNormalizedToDepth(linearNormalized, nearPlane, farPlane, 0u);
}

// Reconstructs 3D world-space position from screen UV [0..1] and hardware depth.
// Works identically for both Standard-Z and Reverse-Z as long as `depth` and `viewProjInv`
// use the same depth convention (e.g. hardware depth + camera.viewProjVulkanInv).
vec3 ReconstructWorldPosition(vec2 uv, float depth, mat4 viewProjInv) {
    vec4 ndc = vec4(uv * 2.0 - 1.0, depth, 1.0);
    vec4 worldPos = viewProjInv * ndc;
    return worldPos.xyz / worldPos.w;
}

// Reconstructs 3D view-space position from screen UV [0..1] and hardware depth.
// Works identically for both Standard-Z and Reverse-Z as long as `depth` matches `projInv`.
vec3 ReconstructViewPosition(vec2 uv, float depth, mat4 projInv) {
    vec4 ndc = vec4(uv * 2.0 - 1.0, depth, 1.0);
    vec4 viewPos = projInv * ndc;
    return viewPos.xyz / viewPos.w;
}

// Reconstructs view-space position from DepthPyramid's normalized linear Z (0.0 = near, 1.0 = far).
// Uses direct projection unprojection for perspective cameras (exact & fast in both Standard-Z and Reverse-Z).
vec3 GetViewPosFromLinearZ(vec2 uv, float linearZ, CameraComponent camera, uint enableReverseZ) {
    if (camera.projVulkan[3][3] == 0.0) {
        float linearDist = mix(camera.params.x, camera.params.y, linearZ);
        vec2 ndc = uv * 2.0 - 1.0;
        return vec3(
            ndc.x * linearDist / camera.projVulkan[0][0],
            ndc.y * linearDist / camera.projVulkan[1][1],
            -linearDist
        );
    }

    float hwDepth = ConvertLinearNormalizedToDepth(linearZ, camera.params.x, camera.params.y, enableReverseZ);
    vec3 worldPos = ReconstructWorldPosition(uv, hwDepth, camera.viewProjVulkanInv);
    return (camera.view * vec4(worldPos, 1.0)).xyz;
}

vec3 GetViewPosFromLinearZ(vec2 uv, float linearZ, CameraComponent camera) {
    return GetViewPosFromLinearZ(uv, linearZ, camera, 0u);
}

// Edge-preserving 4-tap view-space normal reconstruction from hardware depth (OpaqueDepth).
// Picks the closer-depth neighbor on each axis to stay on the same surface and avoid silhouette halos.
vec3 ReconstructViewNormal4Tap(
    sampler2D depthTex,
    ivec2 pos,
    vec2 uv,
    float baseDepthNorm,
    vec3 viewPos,
    vec2 invScreenSize,
    ivec2 maxCoord,
    CameraComponent camera,
    uint enableReverseZ
) {
    float nearPlane = camera.params.x;
    float farPlane = camera.params.y;

    float zL = ConvertDepthToLinearNormalized(texelFetch(depthTex, max(pos - ivec2(1, 0), ivec2(0)), 0).x, nearPlane, farPlane, enableReverseZ);
    float zR = ConvertDepthToLinearNormalized(texelFetch(depthTex, min(pos + ivec2(1, 0), maxCoord), 0).x, nearPlane, farPlane, enableReverseZ);
    float zU = ConvertDepthToLinearNormalized(texelFetch(depthTex, max(pos - ivec2(0, 1), ivec2(0)), 0).x, nearPlane, farPlane, enableReverseZ);
    float zD = ConvertDepthToLinearNormalized(texelFetch(depthTex, min(pos + ivec2(0, 1), maxCoord), 0).x, nearPlane, farPlane, enableReverseZ);

    vec2 offsetU = vec2(invScreenSize.x, 0.0);
    vec2 offsetV = vec2(0.0, invScreenSize.y);

    // Right-handed tangent vectors: dPdx points right, dPdy points up (Vulkan UV.y grows downward)
    vec3 dPdx = (abs(zR - baseDepthNorm) < abs(zL - baseDepthNorm))
        ? (GetViewPosFromLinearZ(uv + offsetU, zR, camera, enableReverseZ) - viewPos)
        : (viewPos - GetViewPosFromLinearZ(uv - offsetU, zL, camera, enableReverseZ));

    vec3 dPdy = (abs(zD - baseDepthNorm) < abs(zU - baseDepthNorm))
        ? (viewPos - GetViewPosFromLinearZ(uv + offsetV, zD, camera, enableReverseZ))
        : (GetViewPosFromLinearZ(uv - offsetV, zU, camera, enableReverseZ) - viewPos);

    vec3 crossN = cross(dPdx, dPdy);
    float crossLenSq = dot(crossN, crossN);
    return (crossLenSq > 1e-12) ? (crossN * inversesqrt(crossLenSq)) : vec3(0.0, 0.0, 1.0);
}

#endif
