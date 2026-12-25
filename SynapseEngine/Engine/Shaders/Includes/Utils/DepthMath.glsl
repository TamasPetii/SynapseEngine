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

#endif
