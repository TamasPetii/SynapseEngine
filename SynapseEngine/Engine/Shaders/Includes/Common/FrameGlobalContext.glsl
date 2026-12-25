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

#ifndef SYN_INCLUDES_COMMON_FRAME_CONTEXT_GLSL
#define SYN_INCLUDES_COMMON_FRAME_CONTEXT_GLSL

#include "../Core.glsl"
#include "../SharedGpuTypes.glsl"

struct FrameGlobalContext {
    uint64_t textureMetadataBufferAddr;
    uint64_t environmentBufferAddr;

    uint64_t globalDrawCountBufferAddr; 
    uint64_t globalInstanceIndexBufferAddr; 
    uint64_t globalIndirectCommandBufferAddr; 
    uint64_t globalIndirectCommandDescriptorBufferAddr;   
    uint64_t globalModelAllocationBufferAddr;
    uint64_t globalMeshAllocationBufferAddr; 
    
    uint64_t cameraVisibleIndexBufferAddr;
    uint64_t cameraBufferAddr;
    uint64_t cameraSparseMapBufferAddr;

    uint64_t tagSparseMapBufferAddr;
    uint64_t tagDataBufferAddr;

    uint64_t transformBufferAddr;
    uint64_t transformSparseMapBufferAddr;
    uint64_t transformModelLinkBufferAddr;

    uint64_t staticChunkDataBufferAddr;
    uint64_t staticChunkVisibleIndexBufferAddr;
    uint64_t staticChunkCountBufferAddr;

    uint64_t modelAddressBufferAddr; 
    uint64_t modelBufferAddr;
    uint64_t modelSparseMapBufferAddr;
    uint64_t modelCountBufferAddr;
    uint64_t modelVisibleIndexBufferAddr;

    uint64_t animationAddressBufferAddr;
    uint64_t animationBufferAddr;
    uint64_t animationSparseMapBufferAddr;

    uint64_t materialLookupBufferAddr; 
    uint64_t materialBufferAddr; 
    uint64_t pipelineLookupBufferAddr;

    uint64_t directionLightIndirectCommandBufferAddr;
    uint64_t directionLightVisibleIndexBufferAddr;
    uint64_t directionLightDataBufferAddr;
    uint64_t directionLightSparseMapBufferAddr;

    uint64_t directionLightShadowIndirectGeometryCommandBufferAddr;
    uint64_t directionLightShadowSparseMapBufferAddr;
    uint64_t directionLightShadowDataBufferAddr;
    uint64_t directionLightShadowColliderDataBufferAddr;
    uint64_t directionLightShadowInstanceBufferAddr;
    uint64_t directionLightVisibleShadowIndexBufferAddr;
    uint64_t directionLightShadowModelCountBufferAddr;
    uint64_t directionLightShadowModelVisibleIndexBufferAddr;
    uint64_t directionLightShadowChunkCountBufferAddr;
    uint64_t directionLightShadowChunkVisibleIndexBufferAddr;
    uint64_t directionLightShadowMortonChunkCountBufferAddr;
    uint64_t directionLightShadowMortonChunkVisibleIndexBufferAddr;
    uint64_t directionLightShadowAnimatedStaticDispatchBufferAddr;
    uint64_t directionLightShadowAnimatedStaticListBufferAddr;

    uint64_t spotLightIndirectCommandBufferAddr;
    uint64_t spotLightVisibleIndexBufferAddr;
    uint64_t spotLightDataBufferAddr;
    uint64_t spotLightColliderBufferAddr;
    uint64_t spotLightSparseMapBufferAddr;

    uint64_t spotLightShadowIndirectGeometryCommandBufferAddr;
    uint64_t spotLightShadowInstanceBufferAddr;
    uint64_t spotLightShadowUnsortedInstanceBufferAddr;
    uint64_t spotLightDrawDescriptorBufferAddr;
    uint64_t spotLightShadowSparseMapBufferAddr;
    uint64_t spotLightShadowDataBufferAddr;  
    uint64_t spotLightVisibleShadowIndexBufferAddr;
    uint64_t spotLightShadowModelCountBufferAddr;
    uint64_t spotLightShadowModelVisibleIndexBufferAddr;
    uint64_t spotLightShadowChunkCountBufferAddr;
    uint64_t spotLightShadowChunkVisibleIndexBufferAddr;
    uint64_t spotLightShadowMortonChunkCountBufferAddr;
    uint64_t spotLightShadowMortonChunkVisibleIndexBufferAddr;
    uint64_t spotLightShadowGridLookupBufferAddr;
    uint64_t spotLightShadowVisibleCountBufferAddr;
    uint64_t spotLightShadowDrawCallKeyBufferAddr;
    uint64_t spotLightShadowSortValuesBufferAddr;
    uint64_t spotLightShadowVisibleMeshCountBufferAddr;
    uint64_t spotLightShadowFinalizeDispatchBufferAddr;
    uint64_t spotLightShadowAtlasSortKeyBufferAddr;
    uint64_t spotLightShadowAtlasSortValueBufferAddr;

    uint64_t pointLightIndirectCommandBufferAddr;
    uint64_t pointLightVisibleIndexBufferAddr;
    uint64_t pointLightDataBufferAddr;
    uint64_t pointLightColliderBufferAddr;
    uint64_t pointLightSparseMapBufferAddr;

    uint64_t pointLightShadowIndirectGeometryCommandBufferAddr;
    uint64_t pointLightShadowSparseMapBufferAddr;
    uint64_t pointLightShadowDataBufferAddr;
    uint64_t pointLightShadowInstanceBufferAddr;
    uint64_t pointLightShadowUnsortedInstanceBufferAddr;
    uint64_t pointLightDrawDescriptorBufferAddr;
    uint64_t pointLightVisibleShadowIndexBufferAddr;
    uint64_t pointLightShadowModelCountBufferAddr;
    uint64_t pointLightShadowModelVisibleIndexBufferAddr;
    uint64_t pointLightShadowChunkCountBufferAddr;
    uint64_t pointLightShadowChunkVisibleIndexBufferAddr;
    uint64_t pointLightShadowMortonChunkCountBufferAddr;
    uint64_t pointLightShadowMortonChunkVisibleIndexBufferAddr;
    uint64_t pointLightShadowGridLookupBufferAddr;
    uint64_t pointLightShadowVisibleCountBufferAddr;
    uint64_t pointLightShadowDrawCallKeyBufferAddr;
    uint64_t pointLightShadowSortValuesBufferAddr;
    uint64_t pointLightShadowVisibleMeshCountBufferAddr;
    uint64_t pointLightShadowFinalizeDispatchBufferAddr;
    uint64_t pointLightShadowAtlasSortKeyBufferAddr;
    uint64_t pointLightShadowAtlasSortValueBufferAddr;

    uint64_t forwardPlusTileGridListBufferAddr;
    uint64_t forwardPlusClusterCountBufferAddr;
    uint64_t forwardPlusClusterListBufferAddr;
    uint64_t forwardPlusPointLightIndexListBufferAddr;
    uint64_t forwardPlusSpotLightIndexListBufferAddr;

    uint64_t forwardPlusTransparentTileGridListBufferAddr;
    uint64_t forwardPlusTransparentClusterCountBufferAddr;
    uint64_t forwardPlusTransparentClusterListBufferAddr;
    uint64_t forwardPlusTransparentPointLightIndexListBufferAddr;
    uint64_t forwardPlusTransparentSpotLightIndexListBufferAddr;

    uint64_t wireframeMeshAabbIndirectCommandBufferAddr;
    uint64_t wireframeMeshSphereIndirectCommandBufferAddr;

    uint64_t sceneAabbBufferAddr;
    uint64_t mortonKeysBufferAddr;
    uint64_t mortonValuesBufferAddr;
    uint64_t mortonChunkDataBufferAddr;
    uint64_t mortonChunkIndirectDispatchBufferAddr;
    uint64_t mortonChunkIndirectDrawBufferAddr;
    uint64_t mortonChunkVisibleIndirectDispatchBufferAddr;
    uint64_t mortonChunkVisibleIndexBufferAddr;
    uint64_t mortonChunkTransformsIndexBufferAddr;

    uint64_t ssaoKernelBufferAddr;

    uint64_t boxColliderSparseMapBufferAddr;
    uint64_t boxColliderDataBufferAddr;
    uint64_t sphereColliderSparseMapBufferAddr;
    uint64_t sphereColliderDataBufferAddr;
    uint64_t capsuleColliderSparseMapBufferAddr;
    uint64_t capsuleColliderDataBufferAddr;

    uint64_t hierarchySparseMapBufferAddr;
    uint64_t selectionOutlineBufferAddr;
    uint64_t gpuStatsBufferAddr;

    float screenWidth;
    float screenHeight;
    float ambientStrength;
    float emissiveStrength;
    float alphaLimitDiscard;

    uint enableMeshletConeCulling;

    uint enableGeometryDynamicLod;
    uint enableDirectionLightShadowDynamicLod;
    uint enablePointLightShadowDynamicLod;
    uint enableSpotLightShadowDynamicLod;

    uint enableChunkFrustumCulling;
    uint enableModelFrustumCulling;
    uint enableMeshFrustumCulling;
    uint enableMeshletFrustumCulling;
    uint enablePointLightFrustumCulling;
    uint enableSpotLightFrustumCulling;

    uint enableChunkOcclusionCulling;
    uint enableModelOcclusionCulling;
    uint enableMeshOcclusionCulling;
    uint enableMeshletOcclusionCulling;
    uint enablePointLightOcclusionCulling;
    uint enableSpotLightOcclusionCulling;

    uint enableEmissiveAo;
    uint enablePointLights;
    uint enableSpotLights;
    uint enableDirectionalLights;

    // Main camera depth convention (0 = Standard-Z [near=0, far=1], 1 = Reverse-Z [near=1, far=0]).
    // Applies to main camera projVulkan/viewProjVulkan and main scene depth buffers; shadow maps stay Standard-Z.
    uint enableReverseZ;

    uint globalIndirectCommandCount;
    uint globalTraditionalCommandsCount;
    uint globalMeshletCommandsCount;

    uint mainCameraEntity;
    uint activeCameraEntity;

    uint staticChunkCount;
    uint modelCount;
    uint maxMeshCullingBatches;
    uint totalAllocatedInstances;
    uint directionLightCount;
    uint activeDirectionLightCount;
    uint pointLightCount;
    uint spotLightCount;

    uint enableGeometryBvhCulling;
    uint enableDirectionLightBvhCulling;
    uint enableSpotLightBvhCulling;
    uint enablePointLightBvhCulling;

    uint allTransformCount;
    uint staticTransformCount;
    uint dynamicTransformCount;
    uint streamTransformCount;
    uint nonStaticTransformCount;

    uint tileSize;
    uint tileCountX;
    uint tileCountY;
    uint maxSlicesPerTile;
    uint dhbacHizSampleMip;
    float hizMipLevel;
    float sliceScaleFactor;
    uint forwardPlusMaxPointLightIndices;
    uint forwardPlusMaxSpotLightIndices;
    uint forwardPlusMaxTransparentPointLightIndices;
    uint forwardPlusMaxTransparentSpotLightIndices;

    uint enableSsao;
    uint enableSsaoLight;

    uint activeDirectionLightShadowCount;
    uint directionLightShadowLodBias;
    uint directionLightShadowMaxDirLights;
    uint directionLightShadowMaxCascades;
    uint directionLightShadowMultiplier;
    uint directionLightShadowAtlasSize;
    uint directionLightShadowMinBlockSize;
    uint directionLightShadowGridSize;
    uint directionLightShadowHizMipLevels;

    uint spotLightShadowLodBias;
    uint spotLightShadowMultiplier;
    uint spotLightShadowAtlasSize;
    uint spotLightShadowMinBlockSize;
    uint spotLightShadowGridSize;
    uint spotLightShadowHizMipLevels;

    uint pointLightShadowLodBias;
    uint pointLightShadowMultiplier;
    uint pointLightShadowAtlasSize;
    uint pointLightShadowMinBlockSize;
    uint pointLightShadowGridSize;
    uint pointLightShadowHizMipLevels;

    uint brdfLutTextureIndex;
    uint activeEnvironmentIndex;
};

#ifndef __cplusplus

layout(buffer_reference, std430) readonly restrict buffer FrameContextBuffer { 
    FrameGlobalContext data; 
};

#define GET_FRAME_CONTEXT(addr) FrameContextBuffer(addr).data

#endif

#endif