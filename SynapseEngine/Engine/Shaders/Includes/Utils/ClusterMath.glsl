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

#ifndef SYN_INCLUDES_UTILS_CLUSTER_MATH_GLSL
#define SYN_INCLUDES_UTILS_CLUSTER_MATH_GLSL

vec3 ScreenToView(vec4 screenCoords, mat4 projVulkanInv) {
    vec4 view = projVulkanInv * screenCoords;
    return view.xyz / view.w;
}

void GetClusterViewSpaceAABB(
    uint tileIndex, uint tileCountX, uint tileSize, float screenWidth, float screenHeight,
    float minZ, float maxZ, mat4 projVulkanInv, 
    out vec3 aabbMin, out vec3 aabbMax) 
{
    uint tileX = tileIndex % tileCountX;
    uint tileY = tileIndex / tileCountX;

    // 1. Calculate NDC coordinates [-1, 1] for the 4 corners of the Tile
    vec2 minScreen = vec2(tileX * tileSize, tileY * tileSize) / vec2(screenWidth, screenHeight);
    vec2 maxScreen = vec2((tileX + 1) * tileSize, (tileY + 1) * tileSize) / vec2(screenWidth, screenHeight);
    
    // [0, 1] to [-1, 1] mapping (No Y-flip needed if projVulkanInv already handles Vulkan's clip space)
    minScreen = minScreen * 2.0 - 1.0;
    maxScreen = maxScreen * 2.0 - 1.0;

    // 2. Unproject corners at Far Plane (NDC Z = 1.0) to get view space rays
    vec3 p0 = ScreenToView(vec4(minScreen.x, minScreen.y, 1.0, 1.0), projVulkanInv);
    vec3 p1 = ScreenToView(vec4(maxScreen.x, minScreen.y, 1.0, 1.0), projVulkanInv);
    vec3 p2 = ScreenToView(vec4(minScreen.x, maxScreen.y, 1.0, 1.0), projVulkanInv);
    vec3 p3 = ScreenToView(vec4(maxScreen.x, maxScreen.y, 1.0, 1.0), projVulkanInv);

    // 3. Scale rays linearly by the cluster's specific minZ and maxZ depths
    float minRatio = minZ / abs(p0.z);
    float maxRatio = maxZ / abs(p0.z);

    vec3 minP0 = p0 * minRatio; vec3 maxP0 = p0 * maxRatio;
    vec3 minP1 = p1 * minRatio; vec3 maxP1 = p1 * maxRatio;
    vec3 minP2 = p2 * minRatio; vec3 maxP2 = p2 * maxRatio;
    vec3 minP3 = p3 * minRatio; vec3 maxP3 = p3 * maxRatio;

    // 4. Construct the bounding box enclosing all 8 points
    aabbMin = min(min(min(minP0, minP1), min(minP2, minP3)), min(min(maxP0, maxP1), min(maxP2, maxP3)));
    aabbMax = max(max(max(minP0, minP1), max(minP2, minP3)), max(max(maxP0, maxP1), max(maxP2, maxP3)));
}

uint CalculateClusterSliceCount(float tileMinZ, float tileMaxZ, float sliceScaleFactor, uint maxSlices) {
    float range = tileMaxZ - tileMinZ;
    if (range < 0.1 || maxSlices <= 1u) return 1u;

    float ratio = tileMaxZ / max(tileMinZ, 0.0001);
    uint slices = uint(log2(ratio) * sliceScaleFactor);
    
    return clamp(slices + 1u, 1u, maxSlices);
}

void GetClusterSliceBounds(uint sliceIdx, uint sliceCount, float tileMinZ, float tileMaxZ, out float sliceMinZ, out float sliceMaxZ) {
    if (sliceCount <= 1u) {
        sliceMinZ = tileMinZ;
        sliceMaxZ = tileMaxZ;
        return;
    }

    float t0 = float(sliceIdx) / float(sliceCount);
    float t1 = float(sliceIdx + 1u) / float(sliceCount);

#ifdef USE_CLUSTER_LINEAR_SLICING
    sliceMinZ = mix(tileMinZ, tileMaxZ, t0);
    sliceMaxZ = mix(tileMinZ, tileMaxZ, t1);
#else
    float ratio = tileMaxZ / max(tileMinZ, 0.0001);
    sliceMinZ = tileMinZ * pow(ratio, t0);
    sliceMaxZ = tileMinZ * pow(ratio, t1);
#endif
}

uint GetClusterSliceIndex(float viewSpaceDepth, float tileMinZ, float tileMaxZ, uint sliceCount) {
    if (sliceCount <= 1u) return 0u;
    if (viewSpaceDepth <= tileMinZ) return 0u;
    if (viewSpaceDepth >= tileMaxZ) return sliceCount - 1u;

#ifdef USE_CLUSTER_LINEAR_SLICING
    float range = max(tileMaxZ - tileMinZ, 0.0001);
    float t = (viewSpaceDepth - tileMinZ) / range;
    uint sliceIdx = uint(t * float(sliceCount));
#else
    float ratio = tileMaxZ / max(tileMinZ, 0.0001);
    float logTileRatio = log2(ratio);
    float logDepthRatio = log2(viewSpaceDepth / max(tileMinZ, 0.0001));
    uint sliceIdx = uint((logDepthRatio / max(logTileRatio, 0.0001)) * float(sliceCount));
#endif

    return clamp(sliceIdx, 0u, sliceCount - 1u);
}

uint BitCount64(uint64_t mask) {
    uvec2 parts = unpackUint2x32(mask);
    return bitCount(parts.x) + bitCount(parts.y);
}

uint64_t ConstructSliceRangeMask(uint startBit, uint endBit) {
    uint64_t mask = 0xFFFFFFFFFFFFFFFFul;
    mask >>= (63u - (endBit - startBit));
    mask <<= startBit;
    return mask;
}

bool IsSliceBitSet(uint sliceIdx, uint64_t mask) {
    return (mask & (1ul << sliceIdx)) != 0ul;
}

uint CountSliceBitsBefore(uint sliceIdx, uint64_t mask) {
    return BitCount64(mask & ((1ul << sliceIdx) - 1ul));
}

uint GetTileActiveClusterCount(uint sliceCount, uint64_t mask) {
    uint maskCount = BitCount64(mask);
    return (maskCount > 0u) ? maskCount : sliceCount;
}

bool ResolveTileClusterOffset(
    float viewSpaceDepth, float tileMinZ, float tileMaxZ, uint sliceCount,
    uint64_t sliceMask, out uint outLocalOffset)
{
    outLocalOffset = 0u;
    if (sliceCount == 0u) {
        return false;
    }

    uint sliceIdx = GetClusterSliceIndex(viewSpaceDepth, tileMinZ, tileMaxZ, sliceCount);

    // Dense slicing (DHAC, DBAC, DBBC, DBC, VFC, or transparent tiles)
    if (sliceMask == 0ul) {
        outLocalOffset = sliceIdx;
        return true;
    }

    // DHBAC sparse bitmask slicing: cluster offset = number of set bits preceding sliceIdx
    if (IsSliceBitSet(sliceIdx, sliceMask)) {
        outLocalOffset = CountSliceBitsBefore(sliceIdx, sliceMask);
        return true;
    }

    // Guard against +/-1 slice boundary float rounding between depth linearization and view-space reconstruction
    if (sliceIdx > 0u && IsSliceBitSet(sliceIdx - 1u, sliceMask)) {
        outLocalOffset = CountSliceBitsBefore(sliceIdx - 1u, sliceMask);
        return true;
    }
    if (sliceIdx + 1u < sliceCount && IsSliceBitSet(sliceIdx + 1u, sliceMask)) {
        outLocalOffset = CountSliceBitsBefore(sliceIdx + 1u, sliceMask);
        return true;
    }

    return false;
}

uint ConstructEntityDepthMask(float minZ, float maxZ, float depthRangeMin, float depthRangeMax, float depthRangeRecip) {
    if (maxZ < depthRangeMin || minZ > depthRangeMax) {
        return 0u;
    }

    float startF = clamp(floor((minZ - depthRangeMin) * depthRangeRecip), 0.0, 31.0);
    float endF   = clamp(floor((maxZ - depthRangeMin) * depthRangeRecip), 0.0, 31.0);

    uint maskStart = uint(startF);
    uint maskEnd   = max(uint(endF), maskStart);

    uint lightMask = 0xFFFFFFFFu;
    lightMask >>= (31u - (maskEnd - maskStart));
    lightMask <<= maskStart;
    return lightMask;
}

void GetSpotLightConeViewZRange(
    vec3 viewSpacePos, vec3 viewSpaceDir, float range, float outerAngleCos, float outerAngleSin,
    out float outMinZ, out float outMaxZ
) {
    float apexZ = -viewSpacePos.z;
    float dz = -viewSpaceDir.z;
    float sinAlpha = sqrt(max(1.0 - dz * dz, 0.0));

    float maxFwd = (dz >= outerAngleCos)  ?  1.0 : (dz * outerAngleCos + sinAlpha * outerAngleSin);
    float minFwd = (-dz >= outerAngleCos) ? -1.0 : (dz * outerAngleCos - sinAlpha * outerAngleSin);

    outMinZ = apexZ + range * min(0.0, minFwd);
    outMaxZ = apexZ + range * max(0.0, maxFwd);
}

#endif