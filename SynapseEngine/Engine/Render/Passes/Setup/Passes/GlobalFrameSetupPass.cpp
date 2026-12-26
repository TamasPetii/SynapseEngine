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

#include "GlobalFrameSetupPass.h"
#include "Engine/ServiceLocator.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Manager/ComponentBufferManager.h"
#include "Engine/Material/MaterialManager.h"
#include "Engine/Video/VideoManager.h"
#include "Engine/Mesh/ModelManager.h"
#include "Engine/Animation/AnimationManager.h"
#include "Engine/Image/ImageManager.h"
#include "Engine/Render/RenderNames.h"
#include "Engine/Render/ComputeGroupSize.h"
#include "Engine/Scene/BufferNames.h"

#include "Engine/Component/Core/CameraComponent.h"
#include "Engine/Component/Light/Direction/DirectionLightComponent.h"
#include "Engine/Component/Light/Point/PointLightComponent.h"
#include "Engine/Component/Light/Spot/SpotLightComponent.h"
#include "Engine/Component/Rendering/ModelComponent.h"
#include "Engine/Component/Core/TransformComponent.h"
#include "Engine/Vk/Rendering/GpuUploader.h"
#include "Engine/Environment/EnvironmentManager.h"
#include "Engine/Manager/DescriptorManager.h"
#include "Engine/Statistics/FrameStatisticsManager.h"

namespace Syn {

    #include "Engine/Shaders/Includes/Common/FrameGlobalContext.glsl"

    void GlobalFrameSetupPass::Transfer(const RenderContext& context) {
        auto scene = context.scene;
        auto drawData = scene->GetSceneDrawData();
        auto settings = scene->GetSettings();
        auto compManager = scene->GetComponentBufferManager();
        auto rtGroup = context.renderTargetManager->GetGroup(RenderTargetGroupNames::Main, context.frameIndex);

        uint32_t fIdx = context.frameIndex;
        uint32_t width = rtGroup->GetWidth();
        uint32_t height = rtGroup->GetHeight();

        auto [modelPool, directionLightPool, pointLightPool, spotLightPool, cameraPool, transformPool] = scene->GetRegistry()->GetPools<ModelComponent, DirectionLightComponent, PointLightComponent, SpotLightComponent, CameraComponent, TransformComponent>();

        drawData->ForwardPlus.CheckResize(
            settings->lighting.tileSize,
            width,
            height,
            fIdx,
            static_cast<uint32_t>(pointLightPool->Size()),
            static_cast<uint32_t>(spotLightPool->Size()),
            settings->lighting.forwardPlusTechnique,
            settings->lighting.clusterLightCullingAlgorithm,
            settings->lighting.maxSlicesPerTile
        );

        auto modelManager = ServiceLocator::Get<ModelManager>();
        auto materialManager = ServiceLocator::Get<MaterialManager>();
        auto animationManager = ServiceLocator::Get<AnimationManager>();
		auto imageManager = ServiceLocator::Get<ImageManager>();
        auto environmentManager = ServiceLocator::Get<EnvironmentManager>();

        FrameGlobalContext ctx = {};

		ctx.textureMetadataBufferAddr = imageManager->GetAddressBufferDeviceAddress();
        ctx.environmentBufferAddr = environmentManager->GetAddressBufferDeviceAddress();

        ctx.globalDrawCountBufferAddr = drawData->Models.drawCountBuffer.GetAddress(fIdx);
        ctx.globalInstanceIndexBufferAddr = drawData->Models.instanceBuffer.GetAddress(fIdx);
        ctx.globalIndirectCommandBufferAddr = drawData->Models.indirectBuffer.GetAddress(fIdx);
        ctx.globalIndirectCommandDescriptorBufferAddr = drawData->Models.descriptorBuffer.GetAddress(fIdx);
        ctx.globalModelAllocationBufferAddr = drawData->Models.modelAllocBuffer.GetAddress(fIdx);
        ctx.globalMeshAllocationBufferAddr = drawData->Models.meshAllocBuffer.GetAddress(fIdx);

        ctx.cameraVisibleIndexBufferAddr = compManager->GetBufferAddr(BufferNames::CameraVisibleData, fIdx);
        ctx.cameraBufferAddr = compManager->GetBufferAddr(BufferNames::CameraData, fIdx);
        ctx.cameraSparseMapBufferAddr = compManager->GetBufferAddr(BufferNames::CameraSparseMap, fIdx);
        
        ctx.transformBufferAddr = compManager->GetBufferAddr(BufferNames::TransformData, fIdx);
        ctx.transformSparseMapBufferAddr = compManager->GetBufferAddr(BufferNames::TransformSparseMap, fIdx);
		ctx.transformModelLinkBufferAddr = compManager->GetBufferAddr(BufferNames::TransformModelLinkData, fIdx);

        ctx.tagSparseMapBufferAddr = compManager->GetBufferAddr(BufferNames::TagSparseMap, fIdx);
        ctx.tagDataBufferAddr = compManager->GetBufferAddr(BufferNames::TagData, fIdx);

		ctx.staticChunkDataBufferAddr = drawData->Chunks.chunkDataBuffer.GetAddress(fIdx);
        ctx.staticChunkVisibleIndexBufferAddr = drawData->Chunks.chunkVisibilityBuffer.GetAddress(fIdx);
        ctx.staticChunkCountBufferAddr = drawData->Chunks.chunkIndirectDispatchBuffer.GetAddress(fIdx);

        ctx.sceneAabbBufferAddr = drawData->Chunks.sceneAabbBuffer.GetAddress(fIdx);
        ctx.mortonChunkIndirectDispatchBufferAddr = drawData->Chunks.mortonIndirectDispatchBuffer.GetAddress(fIdx);
        ctx.mortonChunkIndirectDrawBufferAddr = drawData->Chunks.mortonIndirectDrawBuffer.GetAddress(fIdx);
        ctx.mortonKeysBufferAddr = compManager->GetBufferAddr(BufferNames::MortonKeysData, fIdx);
        ctx.mortonValuesBufferAddr = compManager->GetBufferAddr(BufferNames::MortonValuesData, fIdx);
        ctx.mortonChunkDataBufferAddr = compManager->GetBufferAddr(BufferNames::MortonChunkData, fIdx);
        ctx.mortonChunkVisibleIndexBufferAddr = compManager->GetBufferAddr(BufferNames::MortonChunkVisibileIndex, fIdx);
        ctx.mortonChunkTransformsIndexBufferAddr = compManager->GetBufferAddr(BufferNames::MortonChunkTransformsIndex, fIdx);
        ctx.mortonChunkVisibleIndirectDispatchBufferAddr = drawData->Chunks.mortonChunkVisibleIndirectDispatchBuffer.GetAddress(fIdx);

        ctx.modelAddressBufferAddr = modelManager->GetAddressBufferDeviceAddress();
        ctx.modelBufferAddr = compManager->GetBufferAddr(BufferNames::ModelData, fIdx);
        ctx.modelSparseMapBufferAddr = compManager->GetBufferAddr(BufferNames::ModelSparseMap, fIdx);
		ctx.modelCountBufferAddr = drawData->Models.computeCountBuffer.GetAddress(fIdx);
        ctx.modelVisibleIndexBufferAddr = compManager->GetBufferAddr(BufferNames::ModelVisibleData, fIdx);

        ctx.animationAddressBufferAddr = animationManager->GetAddressBufferDeviceAddress();
        ctx.animationBufferAddr = compManager->GetBufferAddr(BufferNames::AnimationData, fIdx);
        ctx.animationSparseMapBufferAddr = compManager->GetBufferAddr(BufferNames::AnimationSparseMap, fIdx);
        
        ctx.materialLookupBufferAddr = drawData->Models.materialIndexBuffer.GetAddress(fIdx);
        ctx.materialBufferAddr = materialManager->GetAddressBufferDeviceAddress();
        ctx.pipelineLookupBufferAddr = drawData->Models.pipelineIndexBuffer.GetAddress(fIdx);

        //Direction Light Buffers
        ctx.directionLightIndirectCommandBufferAddr = drawData->DirectionLights.indirectBuffer.GetAddress(fIdx);
        ctx.directionLightVisibleIndexBufferAddr = compManager->GetBufferAddr(BufferNames::DirectionLightVisibleData, fIdx);
        ctx.directionLightDataBufferAddr = compManager->GetBufferAddr(BufferNames::DirectionLightData, fIdx);
        ctx.directionLightSparseMapBufferAddr = compManager->GetBufferAddr(BufferNames::DirectionLightSparseMap, fIdx);
        
        //Direction Light Shadow Buffers
        ctx.directionLightShadowIndirectGeometryCommandBufferAddr = drawData->DirectionLightShadow.indirectBuffer.GetAddress(fIdx);
        ctx.directionLightShadowSparseMapBufferAddr = compManager->GetBufferAddr(BufferNames::DirectionLightShadowSparseMap, fIdx);
        ctx.directionLightShadowDataBufferAddr = compManager->GetBufferAddr(BufferNames::DirectionLightShadowData, fIdx);
		ctx.directionLightShadowColliderDataBufferAddr = compManager->GetBufferAddr(BufferNames::DirectionLightShadowColliderData, fIdx);
		ctx.directionLightShadowInstanceBufferAddr = drawData->DirectionLightShadow.instanceBuffer.GetAddress(fIdx);
		ctx.directionLightVisibleShadowIndexBufferAddr = compManager->GetBufferAddr(BufferNames::DirectionLightVisibleShadowData, fIdx);
		ctx.directionLightShadowModelCountBufferAddr = drawData->DirectionLightShadow.modelDispatchBuffer.GetAddress(fIdx);
		ctx.directionLightShadowModelVisibleIndexBufferAddr = compManager->GetBufferAddr(BufferNames::DirectionLightShadowModelVisibleData, fIdx);
		ctx.directionLightShadowChunkCountBufferAddr = drawData->DirectionLightShadow.staticChunkDispatchBuffer.GetAddress(fIdx);
		ctx.directionLightShadowChunkVisibleIndexBufferAddr = compManager->GetBufferAddr(BufferNames::DirectionLightShadowStaticChunkVisibleIndex, fIdx);
        ctx.directionLightShadowMortonChunkCountBufferAddr = drawData->DirectionLightShadow.mortonChunkDispatchBuffer.GetAddress(fIdx);
        ctx.directionLightShadowMortonChunkVisibleIndexBufferAddr = compManager->GetBufferAddr(BufferNames::DirectionLightShadowMortonChunkVisibleIndex, fIdx);
        ctx.directionLightShadowAnimatedStaticDispatchBufferAddr = drawData->DirectionLightShadow.animatedStaticDispatchBuffer.GetAddress(fIdx);
        ctx.directionLightShadowAnimatedStaticListBufferAddr = compManager->GetBufferAddr(BufferNames::DirectionLightShadowAnimatedStaticList, fIdx);

        //Spot Light Buffers
        ctx.spotLightSparseMapBufferAddr = compManager->GetBufferAddr(BufferNames::SpotLightSparseMap, fIdx);
        ctx.spotLightIndirectCommandBufferAddr = drawData->SpotLights.indirectBuffer.GetAddress(fIdx);
        ctx.spotLightVisibleIndexBufferAddr = compManager->GetBufferAddr(BufferNames::SpotLightVisibleData, fIdx);
        ctx.spotLightDataBufferAddr = compManager->GetBufferAddr(BufferNames::SpotLightData, fIdx);
        ctx.spotLightColliderBufferAddr = compManager->GetBufferAddr(BufferNames::SpotLightColliderData, fIdx);

        //Spot Light Shadow Buffers
        ctx.spotLightShadowIndirectGeometryCommandBufferAddr = drawData->SpotLightShadow.indirectBuffer.GetAddress(fIdx);
        ctx.spotLightShadowSparseMapBufferAddr = compManager->GetBufferAddr(BufferNames::SpotLightShadowSparseMap, fIdx);
        ctx.spotLightShadowDataBufferAddr = compManager->GetBufferAddr(BufferNames::SpotLightShadowData, fIdx);
        ctx.spotLightShadowInstanceBufferAddr = drawData->SpotLightShadow.instanceBuffer.GetAddress(fIdx);
        ctx.spotLightShadowUnsortedInstanceBufferAddr = drawData->SpotLightShadow.unsortedInstanceBuffer.GetAddress(fIdx);
        ctx.spotLightDrawDescriptorBufferAddr = drawData->SpotLightShadow.descriptorBuffer.GetAddress(fIdx);
        ctx.spotLightVisibleShadowIndexBufferAddr = compManager->GetBufferAddr(BufferNames::SpotLightShadowVisibleData, fIdx);       
        ctx.spotLightShadowModelCountBufferAddr = drawData->SpotLightShadow.modelDispatchBuffer.GetAddress(fIdx);
        ctx.spotLightShadowModelVisibleIndexBufferAddr = compManager->GetBufferAddr(BufferNames::SpotLightShadowModelVisibleData, fIdx);
        ctx.spotLightShadowChunkCountBufferAddr = drawData->SpotLightShadow.staticChunkDispatchBuffer.GetAddress(fIdx);
        ctx.spotLightShadowChunkVisibleIndexBufferAddr = compManager->GetBufferAddr(BufferNames::SpotLightShadowStaticChunkVisibleIndex, fIdx);
        ctx.spotLightShadowMortonChunkCountBufferAddr = drawData->SpotLightShadow.mortonChunkDispatchBuffer.GetAddress(fIdx);
        ctx.spotLightShadowMortonChunkVisibleIndexBufferAddr = compManager->GetBufferAddr(BufferNames::SpotLightShadowMortonChunkVisibleIndex, fIdx);
        ctx.spotLightShadowGridLookupBufferAddr = drawData->SpotLightShadow.gridLookupBuffer.GetAddress(fIdx);
        ctx.spotLightShadowVisibleCountBufferAddr = drawData->SpotLightShadow.visibleCountDispatchBuffer.GetAddress(fIdx);
        ctx.spotLightShadowDrawCallKeyBufferAddr = drawData->SpotLightShadow.drawCallKeyBuffer.GetAddress(fIdx);
        ctx.spotLightShadowSortValuesBufferAddr = drawData->SpotLightShadow.sortValuesBuffer.GetAddress(fIdx);
        ctx.spotLightShadowVisibleMeshCountBufferAddr = drawData->SpotLightShadow.visibleMeshCountDispatchBuffer.GetAddress(fIdx);
        ctx.spotLightShadowFinalizeDispatchBufferAddr = drawData->SpotLightShadow.finalizeDispatchBuffer.GetAddress(fIdx);
        ctx.spotLightShadowAtlasSortKeyBufferAddr = compManager->GetBufferAddr(BufferNames::SpotLightShadowAtlasSortKeyBuffer, fIdx);
        ctx.spotLightShadowAtlasSortValueBufferAddr = compManager->GetBufferAddr(BufferNames::SpotLightShadowAtlasSortValueBuffer, fIdx);

        //Point Light Buffers
        ctx.pointLightSparseMapBufferAddr = compManager->GetBufferAddr(BufferNames::PointLightSparseMap, fIdx);
        ctx.pointLightIndirectCommandBufferAddr = drawData->PointLights.indirectBuffer.GetAddress(fIdx);
        ctx.pointLightVisibleIndexBufferAddr = compManager->GetBufferAddr(BufferNames::PointLightVisibleData, fIdx);
        ctx.pointLightDataBufferAddr = compManager->GetBufferAddr(BufferNames::PointLightData, fIdx);
        ctx.pointLightColliderBufferAddr = compManager->GetBufferAddr(BufferNames::PointLightColliderData, fIdx);

        //Point Light Shadow Buffers
        ctx.pointLightShadowIndirectGeometryCommandBufferAddr = drawData->PointLightShadow.indirectBuffer.GetAddress(fIdx);
        ctx.pointLightShadowSparseMapBufferAddr = compManager->GetBufferAddr(BufferNames::PointLightShadowSparseMap, fIdx);
        ctx.pointLightShadowDataBufferAddr = compManager->GetBufferAddr(BufferNames::PointLightShadowData, fIdx);
        ctx.pointLightShadowInstanceBufferAddr = drawData->PointLightShadow.instanceBuffer.GetAddress(fIdx);
        ctx.pointLightShadowUnsortedInstanceBufferAddr = drawData->PointLightShadow.unsortedInstanceBuffer.GetAddress(fIdx);
        ctx.pointLightDrawDescriptorBufferAddr = drawData->PointLightShadow.descriptorBuffer.GetAddress(fIdx);
        ctx.pointLightVisibleShadowIndexBufferAddr = compManager->GetBufferAddr(BufferNames::PointLightShadowVisibleData, fIdx);
        ctx.pointLightShadowModelCountBufferAddr = drawData->PointLightShadow.modelDispatchBuffer.GetAddress(fIdx);
        ctx.pointLightShadowModelVisibleIndexBufferAddr = compManager->GetBufferAddr(BufferNames::PointLightShadowModelVisibleData, fIdx);
        ctx.pointLightShadowChunkCountBufferAddr = drawData->PointLightShadow.staticChunkDispatchBuffer.GetAddress(fIdx);
        ctx.pointLightShadowChunkVisibleIndexBufferAddr = compManager->GetBufferAddr(BufferNames::PointLightShadowStaticChunkVisibleIndex, fIdx);
        ctx.pointLightShadowMortonChunkCountBufferAddr = drawData->PointLightShadow.mortonChunkDispatchBuffer.GetAddress(fIdx);
        ctx.pointLightShadowMortonChunkVisibleIndexBufferAddr = compManager->GetBufferAddr(BufferNames::PointLightShadowMortonChunkVisibleIndex, fIdx);
        ctx.pointLightShadowGridLookupBufferAddr = drawData->PointLightShadow.gridLookupBuffer.GetAddress(fIdx);
        ctx.pointLightShadowVisibleCountBufferAddr = drawData->PointLightShadow.visibleCountDispatchBuffer.GetAddress(fIdx);
        ctx.pointLightShadowDrawCallKeyBufferAddr = drawData->PointLightShadow.drawCallKeyBuffer.GetAddress(fIdx);
        ctx.pointLightShadowSortValuesBufferAddr = drawData->PointLightShadow.sortValuesBuffer.GetAddress(fIdx);
        ctx.pointLightShadowVisibleMeshCountBufferAddr = drawData->PointLightShadow.visibleMeshCountDispatchBuffer.GetAddress(fIdx);
        ctx.pointLightShadowFinalizeDispatchBufferAddr = drawData->PointLightShadow.finalizeDispatchBuffer.GetAddress(fIdx);
        ctx.pointLightShadowAtlasSortKeyBufferAddr = compManager->GetBufferAddr(BufferNames::PointLightShadowAtlasSortKeyBuffer, fIdx);
        ctx.pointLightShadowAtlasSortValueBufferAddr = compManager->GetBufferAddr(BufferNames::PointLightShadowAtlasSortValueBuffer, fIdx);

        ctx.forwardPlusTileGridListBufferAddr = drawData->ForwardPlus.tileGridBuffer.GetAddress(fIdx);
        ctx.forwardPlusClusterCountBufferAddr = drawData->ForwardPlus.clusterCountBuffer.GetAddress(fIdx);
        ctx.forwardPlusClusterListBufferAddr = drawData->ForwardPlus.clusterListBuffer.GetAddress(fIdx);
        ctx.forwardPlusPointLightIndexListBufferAddr = drawData->ForwardPlus.pointLightIndexBuffer.GetAddress(fIdx);
        ctx.forwardPlusSpotLightIndexListBufferAddr = drawData->ForwardPlus.spotLightIndexBuffer.GetAddress(fIdx);

        if (ForwardPlusDrawGroup::UsesSeparatedTransparentClusters(settings->lighting.forwardPlusTechnique)) {
            ctx.forwardPlusTransparentTileGridListBufferAddr = drawData->ForwardPlus.transparentTileGridBuffer.GetAddress(fIdx);
            ctx.forwardPlusTransparentClusterCountBufferAddr = drawData->ForwardPlus.transparentClusterCountBuffer.GetAddress(fIdx);
            ctx.forwardPlusTransparentClusterListBufferAddr = drawData->ForwardPlus.transparentClusterListBuffer.GetAddress(fIdx);
            ctx.forwardPlusTransparentPointLightIndexListBufferAddr = drawData->ForwardPlus.transparentPointLightIndexBuffer.GetAddress(fIdx);
            ctx.forwardPlusTransparentSpotLightIndexListBufferAddr = drawData->ForwardPlus.transparentSpotLightIndexBuffer.GetAddress(fIdx);
        } else {
            ctx.forwardPlusTransparentTileGridListBufferAddr = ctx.forwardPlusTileGridListBufferAddr;
            ctx.forwardPlusTransparentClusterCountBufferAddr = ctx.forwardPlusClusterCountBufferAddr;
            ctx.forwardPlusTransparentClusterListBufferAddr = ctx.forwardPlusClusterListBufferAddr;
            ctx.forwardPlusTransparentPointLightIndexListBufferAddr = ctx.forwardPlusPointLightIndexListBufferAddr;
            ctx.forwardPlusTransparentSpotLightIndexListBufferAddr = ctx.forwardPlusSpotLightIndexListBufferAddr;
        }

        ctx.wireframeMeshAabbIndirectCommandBufferAddr = drawData->Debug.modelAabbIndirectBuffer.GetAddress(fIdx);
        ctx.wireframeMeshSphereIndirectCommandBufferAddr = drawData->Debug.modelSphereIndirectBuffer.GetAddress(fIdx);

		ctx.ssaoKernelBufferAddr = drawData->Ssao.kernelBuffer.GetAddress(fIdx);

        ctx.hierarchySparseMapBufferAddr = compManager->GetBufferAddr(BufferNames::HierarchySparseMap, fIdx);
        ctx.selectionOutlineBufferAddr = compManager->GetBufferAddr(BufferNames::SelectionOutlineData, fIdx);
        auto frameStatManager = ServiceLocator::Get<FrameStatisticsManager>();
        ctx.gpuStatsBufferAddr = frameStatManager ? frameStatManager->GetGpuStatsBufferAddress(fIdx) : 0ull;

        ctx.boxColliderSparseMapBufferAddr = compManager->GetBufferAddr(BufferNames::BoxColliderSparseMap, fIdx);
        ctx.boxColliderDataBufferAddr = compManager->GetBufferAddr(BufferNames::BoxColliderData, fIdx);
        ctx.sphereColliderSparseMapBufferAddr = compManager->GetBufferAddr(BufferNames::SphereColliderSparseMap, fIdx);
        ctx.sphereColliderDataBufferAddr = compManager->GetBufferAddr(BufferNames::SphereColliderData, fIdx);
        ctx.capsuleColliderSparseMapBufferAddr = compManager->GetBufferAddr(BufferNames::CapsuleColliderSparseMap, fIdx);
        ctx.capsuleColliderDataBufferAddr = compManager->GetBufferAddr(BufferNames::CapsuleColliderData, fIdx);

		ctx.enableSsao = settings->postProcess.enableSsao ? 1 : 0;
		ctx.enableSsaoLight = settings->postProcess.enableSsaoLight ? 1 : 0;

        ctx.screenWidth = static_cast<float>(rtGroup->GetWidth());
        ctx.screenHeight = static_cast<float>(rtGroup->GetHeight());
        ctx.ambientStrength = settings->lighting.ambientStrength;
        ctx.emissiveStrength = settings->lighting.emissiveStrength;
        ctx.alphaLimitDiscard = 0.025f;

        ctx.activeDirectionLightShadowCount = drawData->DirectionLightShadow.visibleLightCount;
		ctx.directionLightShadowLodBias = SHADOW_LOD_BIAS;
		ctx.directionLightShadowMaxDirLights = MAX_DIR_LIGHTS;
		ctx.directionLightShadowMaxCascades = CASCADES_PER_LIGHT;
		ctx.directionLightShadowMultiplier = SHADOW_MULTIPLIER;
		ctx.directionLightShadowAtlasSize = SHADOW_ATLAS_SIZE;
		ctx.directionLightShadowMinBlockSize = SHADOW_MIN_BLOCK_SIZE;
		ctx.directionLightShadowGridSize = SHADOW_GRID_SIZE;
        ctx.directionLightShadowHizMipLevels = SHADOW_HIZ_MIP_LEVELS;

        ctx.spotLightShadowLodBias = SPOT_SHADOW_LOD_BIAS;
        ctx.spotLightShadowMultiplier = SPOT_SHADOW_MULTIPLIER;
        ctx.spotLightShadowAtlasSize = SPOT_SHADOW_ATLAS_SIZE;
        ctx.spotLightShadowMinBlockSize = SPOT_SHADOW_MIN_BLOCK_SIZE;
        ctx.spotLightShadowGridSize = SPOT_SHADOW_GRID_SIZE;
        ctx.spotLightShadowHizMipLevels = SPOT_SHADOW_HIZ_MIP_LEVELS;

        ctx.pointLightShadowLodBias = POINT_SHADOW_LOD_BIAS;
        ctx.pointLightShadowMultiplier = POINT_SHADOW_MULTIPLIER;
        ctx.pointLightShadowAtlasSize = POINT_SHADOW_ATLAS_SIZE;
        ctx.pointLightShadowMinBlockSize = POINT_SHADOW_MIN_BLOCK_SIZE;
        ctx.pointLightShadowGridSize = POINT_SHADOW_GRID_SIZE;
        ctx.pointLightShadowHizMipLevels = POINT_SHADOW_HIZ_MIP_LEVELS;

        ctx.enableMeshletConeCulling = settings->culling.enableMeshletConeCulling ? 1 : 0;

        ctx.enableGeometryDynamicLod = settings->culling.enableGeometryDynamicLod ? 1 : 0;
        ctx.enableDirectionLightShadowDynamicLod = settings->culling.enableDirectionLightShadowDynamicLod ? 1 : 0;
        ctx.enablePointLightShadowDynamicLod = settings->culling.enablePointLightShadowDynamicLod ? 1 : 0;
        ctx.enableSpotLightShadowDynamicLod = settings->culling.enableSpotLightShadowDynamicLod ? 1 : 0;

        ctx.enableChunkFrustumCulling = settings->culling.enableFrustumCulling && settings->culling.enableChunkFrustumCulling ? 1 : 0;
        ctx.enableModelFrustumCulling = settings->culling.enableFrustumCulling && settings->culling.enableModelFrustumCulling ? 1 : 0;
        ctx.enableMeshFrustumCulling = settings->culling.enableFrustumCulling && settings->culling.enableMeshFrustumCulling ? 1 : 0;
        ctx.enableMeshletFrustumCulling = settings->culling.enableFrustumCulling && settings->culling.enableMeshletFrustumCulling ? 1 : 0;
        ctx.enablePointLightFrustumCulling = settings->culling.enableFrustumCulling && settings->culling.enablePointLightFrustumCulling ? 1 : 0;
        ctx.enableSpotLightFrustumCulling = settings->culling.enableFrustumCulling && settings->culling.enableSpotLightFrustumCulling ? 1 : 0;

        ctx.enableChunkOcclusionCulling = settings->culling.enableOcclusionCulling && settings->culling.enableChunkOcclusionCulling ? 1 : 0;
        ctx.enableModelOcclusionCulling = settings->culling.enableOcclusionCulling && settings->culling.enableModelOcclusionCulling ? 1 : 0;
        ctx.enableMeshOcclusionCulling = settings->culling.enableOcclusionCulling && settings->culling.enableMeshOcclusionCulling ? 1 : 0;
        ctx.enableMeshletOcclusionCulling = settings->culling.enableOcclusionCulling && settings->culling.enableMeshletOcclusionCulling ? 1 : 0;
        ctx.enablePointLightOcclusionCulling = settings->culling.enableFrustumCulling && settings->culling.enablePointLightOcclusionCulling ? 1 : 0;
        ctx.enableSpotLightOcclusionCulling = settings->culling.enableFrustumCulling && settings->culling.enableSpotLightOcclusionCulling ? 1 : 0;

        ctx.enableEmissiveAo = settings->lighting.enableEmissiveAo ? 1 : 0;
        ctx.enablePointLights = settings->lighting.enablePointLights ? 1 : 0;
        ctx.enableSpotLights = settings->lighting.enableSpotLights ? 1 : 0;
        ctx.enableDirectionalLights = settings->lighting.enableDirectionalLights ? 1 : 0;
        ctx.enableReverseZ = settings->lighting.enableReverseZ ? 1u : 0u;

        ctx.globalIndirectCommandCount = drawData->Models.activeTraditionalCount + drawData->Models.activeMeshletCount;
        ctx.globalTraditionalCommandsCount = drawData->Models.activeTraditionalCount;
        ctx.globalMeshletCommandsCount = drawData->Models.activeMeshletCount;

        ctx.mainCameraEntity = scene->GetSceneCameraEntity();
        ctx.activeCameraEntity = settings->debug.useDebugCamera ? scene->GetDebugCameraEntity() : scene->GetSceneCameraEntity();

		ctx.staticChunkCount = drawData->Chunks.chunkCounter.load(std::memory_order_relaxed);
        ctx.modelCount = static_cast<uint32_t>(modelPool->Size());
        ctx.maxMeshCullingBatches = std::max(ctx.modelCount, drawData->Models.maxMeshCullingBatches);
        ctx.totalAllocatedInstances = drawData->Models.totalAllocatedInstances;
        ctx.directionLightCount = static_cast<uint32_t>(directionLightPool->Size());
        ctx.pointLightCount = static_cast<uint32_t>(pointLightPool->Size());
        ctx.spotLightCount = static_cast<uint32_t>(spotLightPool->Size());
        ctx.activeDirectionLightCount = drawData->DirectionLights.cmdTemplate.instanceCount;

        ctx.enableGeometryBvhCulling = !(settings->culling.geometrySpatialAcceleration == SpatialAccelerationType::None) ? 1 : 0;
        ctx.enableDirectionLightBvhCulling = !(settings->culling.directionLightShadowSpatialAcceleration == SpatialAccelerationType::None) ? 1 : 0;
        ctx.enableSpotLightBvhCulling = !(settings->culling.spotLightShadowSpatialAcceleration == SpatialAccelerationType::None) ? 1 : 0;
        ctx.enablePointLightBvhCulling = !(settings->culling.pointLightShadowSpatialAcceleration == SpatialAccelerationType::None) ? 1 : 0;

        ctx.allTransformCount = static_cast<uint32_t>(transformPool->Size());
        ctx.staticTransformCount = static_cast<uint32_t>(transformPool->GetStaticEntities().size());
        ctx.dynamicTransformCount = static_cast<uint32_t>(transformPool->GetDynamicEntities().size());
        ctx.streamTransformCount = static_cast<uint32_t>(transformPool->GetStreamEntities().size());
        ctx.nonStaticTransformCount = ctx.allTransformCount - ctx.staticTransformCount;

        ctx.tileSize = settings->lighting.tileSize;
        ctx.tileCountX = ComputeGroupSize::CalculateDispatchCount(rtGroup->GetWidth(), ctx.tileSize);
        ctx.tileCountY = ComputeGroupSize::CalculateDispatchCount(rtGroup->GetHeight(), ctx.tileSize);
        ctx.maxSlicesPerTile = std::clamp(settings->lighting.maxSlicesPerTile, 1u, 64u);
        ctx.hizMipLevel = std::log2(static_cast<float>(ctx.tileSize));
        ctx.dhbacHizSampleMip = std::min(settings->lighting.dhbacHizSampleMip, static_cast<uint32_t>(ctx.hizMipLevel));

        float tanHalfFov = std::tan(glm::radians(cameraPool->Get(ctx.mainCameraEntity).fov) * 0.5f);
        ctx.sliceScaleFactor = 1.0f / std::log2(1.0f + (2.0f * tanHalfFov / static_cast<float>(ctx.tileCountY)));
        ctx.forwardPlusMaxPointLightIndices = static_cast<uint32_t>(drawData->ForwardPlus.pointLightIndexBuffer.GetElementCount(fIdx));
        ctx.forwardPlusMaxSpotLightIndices = static_cast<uint32_t>(drawData->ForwardPlus.spotLightIndexBuffer.GetElementCount(fIdx));
        if (ForwardPlusDrawGroup::UsesSeparatedTransparentClusters(settings->lighting.forwardPlusTechnique)) {
            ctx.forwardPlusMaxTransparentPointLightIndices = static_cast<uint32_t>(drawData->ForwardPlus.transparentPointLightIndexBuffer.GetElementCount(fIdx));
            ctx.forwardPlusMaxTransparentSpotLightIndices = static_cast<uint32_t>(drawData->ForwardPlus.transparentSpotLightIndexBuffer.GetElementCount(fIdx));
        } else {
            ctx.forwardPlusMaxTransparentPointLightIndices = ctx.forwardPlusMaxPointLightIndices;
            ctx.forwardPlusMaxTransparentSpotLightIndices = ctx.forwardPlusMaxSpotLightIndices;
        }

        const auto& envSettings = settings->environment;
        if (envSettings.enableEnvironment && envSettings.activeEnvironmentId != UINT32_MAX) {
            environmentManager->UpdateEnvironmentProperties(
                envSettings.activeEnvironmentId,
                envSettings.skyTint,
                envSettings.skyRotation,
                envSettings.skyIntensity,
                envSettings.skyExposureEV,
                envSettings.ambientIntensity
            );
        }

        ctx.brdfLutTextureIndex = environmentManager->GetBrdfLutId();
        ctx.activeEnvironmentIndex = envSettings.enableEnvironment ? envSettings.activeEnvironmentId : UINT32_MAX;

        drawData->frameContextBuffer.Write(fIdx , &ctx, sizeof(FrameGlobalContext), 0);

        //Todo: Kiszervezni lambdába innen!
		drawData->CoherentToGpuBufferSync(context.cmd, fIdx);
        ServiceLocator::Get<AnimationManager>()->RecordSync(context.cmd);
        ServiceLocator::Get<ModelManager>()->RecordSync(context.cmd);
        ServiceLocator::Get<MaterialManager>()->RecordSync(context.cmd);
        ServiceLocator::Get<ImageManager>()->RecordSync(context.cmd);
        ServiceLocator::Get<VideoManager>()->RecordSync(context.cmd);
        ServiceLocator::Get<EnvironmentManager>()->RecordSync(context.cmd);
        ServiceLocator::Get<DescriptorManager>()->RecordSync(context.cmd);

    	ServiceLocator::Get<Vk::GpuUploader>()->RecordAcquireBarriers(context.cmd);

        Vk::GlobalBarrierInfo globalBarrier{};

        globalBarrier.srcStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT | VK_PIPELINE_STAGE_2_HOST_BIT |  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        globalBarrier.srcAccess = VK_ACCESS_2_TRANSFER_WRITE_BIT | VK_ACCESS_2_HOST_WRITE_BIT | VK_ACCESS_2_SHADER_WRITE_BIT;

        globalBarrier.dstStage = VK_PIPELINE_STAGE_2_TASK_SHADER_BIT_EXT |
                                 VK_PIPELINE_STAGE_2_MESH_SHADER_BIT_EXT |
                                 VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT |
                                 VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT |
                                 VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT |
                                 VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT;

        globalBarrier.dstAccess = VK_ACCESS_2_SHADER_READ_BIT | VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT | VK_ACCESS_2_MEMORY_READ_BIT;

        Vk::BufferUtils::InsertGlobalBarrier(context.cmd, globalBarrier);
    }
}