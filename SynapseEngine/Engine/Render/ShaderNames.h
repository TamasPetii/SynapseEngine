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

#pragma once
#include "Engine/SynApi.h"

namespace Syn
{
    struct SYN_API ShaderDefines
    {
        static constexpr const char* EnableAlphaTest = "ENABLE_ALPHA_TEST";
        static constexpr const char* DepthOnly = "DEPTH_ONLY";
        static constexpr const char* BillboardEntityOnly = "BILLBOARD_ENTITY_ONLY";
        static constexpr const char* EnableWorkGraph = "ENABLE_WORK_GRAPH";
        static constexpr const char* UseClusterFrustumPointCulling = "USE_CLUSTER_FRUSTUM_VS_POINT_SPHERE_CULLING";
        static constexpr const char* UseClusterFrustumSpotCulling = "USE_CLUSTER_FRUSTUM_VS_SPOT_SPHERE_CULLING";
        static constexpr const char* UseClusterCollab64Threads = "USE_CLUSTER_COLLAB_64_THREADS";
        static constexpr const char* UseClusterLinearSlicing = "USE_CLUSTER_LINEAR_SLICING";
    };

    struct SYN_API ShaderNames
    {
        static constexpr const char* FullscreenVert = "Engine/Shaders/Passes/Common/Fullscreen.vert";
        static constexpr const char* CompositeFrag = "Engine/Shaders/Passes/Common/Composite.frag";

        static constexpr const char* BillboardVert = "Engine/Shaders/Passes/Billboard/Billboard.vert";
        static constexpr const char* BillboardFrag = "Engine/Shaders/Passes/Billboard/Billboard.frag";

        static constexpr const char* BloomPrefilter = "Engine/Shaders/Passes/PostProcess/Bloom/BloomPrefilter.comp";
        static constexpr const char* BloomUpsample = "Engine/Shaders/Passes/PostProcess/Bloom/BloomUpsample.comp";
        static constexpr const char* BloomDownsample = "Engine/Shaders/Passes/PostProcess/Bloom/BloomDownsample.comp";
        static constexpr const char* BloomComposite = "Engine/Shaders/Passes/PostProcess/Bloom/BloomComposite.comp";
        static constexpr const char* ToneMapping = "Engine/Shaders/Passes/PostProcess/ToneMapping/ToneMapping.comp";

        static constexpr const char* SkyVert = "Engine/Shaders/Passes/PostProcess/Sky/Sky.vert";
        static constexpr const char* SkySphereFrag = "Engine/Shaders/Passes/PostProcess/Sky/SkySphere.frag";
        static constexpr const char* SkyBoxFrag = "Engine/Shaders/Passes/PostProcess/Sky/SkyBox.frag";

        static constexpr const char* SelectionOutlineFrag = "Engine/Shaders/Passes/PostProcess/Outline/SelectionOutline.frag";

        static constexpr const char* StaticSceneAABB = "Engine/Shaders/Passes/Morton/StaticSceneAABB.comp";
        static constexpr const char* MortonGenerator = "Engine/Shaders/Passes/Morton/MortonGenerator.comp";
        static constexpr const char* ChunkBuilder = "Engine/Shaders/Passes/Morton/ChunkBuilder.comp";

        static constexpr const char* HizLinearizeDepth = "Engine/Shaders/Passes/Hiz/HizLinearizeDepth.comp";
        static constexpr const char* HizDownsample = "Engine/Shaders/Passes/Hiz/HizDownsample.comp";
        static constexpr const char* HizCopyComp = "Engine/Shaders/Passes/Hiz/HizCopy.comp";
        static constexpr const char* HizLinearizeSingleDepth = "Engine/Shaders/Passes/Hiz/HizLinearizeSingleDepth.comp";
        static constexpr const char* SpotHizLinearizeSingleDepth = "Engine/Shaders/Passes/Hiz/SpotHizLinearizeSingleDepth.comp";
        static constexpr const char* PointHizLinearizeSingleDepth = "Engine/Shaders/Passes/Hiz/PointHizLinearizeSingleDepth.comp";

        static constexpr const char* MeshletTask = "Engine/Shaders/Passes/Shading/Common/Meshlet.task";
        static constexpr const char* MeshletMesh = "Engine/Shaders/Passes/Shading/Common/Meshlet.mesh";
        static constexpr const char* TraditionalVert = "Engine/Shaders/Passes/Shading/Common/Traditional.vert";

        static constexpr const char* OpaqueDeferredFrag = "Engine/Shaders/Passes/Shading/Deferred/GBuffer/OpaqueDeferred.frag";
        
        static constexpr const char* DeferredEmissiveAoVert = "Engine/Shaders/Passes/Shading/Deferred/Lighting/DeferredEmissiveAo.vert";
        static constexpr const char* DeferredEmissiveAoFrag = "Engine/Shaders/Passes/Shading/Deferred/Lighting/DeferredEmissiveAo.frag";
        static constexpr const char* DeferredPointLightVert = "Engine/Shaders/Passes/Shading/Deferred/Lighting/DeferredPointLight.vert";
        static constexpr const char* DeferredPointLightFrag = "Engine/Shaders/Passes/Shading/Deferred/Lighting/DeferredPointLight.frag";
        static constexpr const char* DeferredSpotLightVert = "Engine/Shaders/Passes/Shading/Deferred/Lighting/DeferredSpotLight.vert";
        static constexpr const char* DeferredSpotLightFrag = "Engine/Shaders/Passes/Shading/Deferred/Lighting/DeferredSpotLight.frag";
        static constexpr const char* DeferredDirectionLightVert = "Engine/Shaders/Passes/Shading/Deferred/Lighting/DeferredDirectionLight.vert";
        static constexpr const char* DeferredDirectionLightFrag = "Engine/Shaders/Passes/Shading/Deferred/Lighting/DeferredDirectionLight.frag";

        // Forward+ Cluster Light Culling - Shared Fast Path (<= MAX_FAST_PATH_LIGHTS) & PrefixSum
        static constexpr const char* ClusterPointLightSingleCollab = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/Common/ClusterPointLightSingleCollab.comp";
        static constexpr const char* ClusterPointLightSingleNative = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/Common/ClusterPointLightSingleNative.comp";
        static constexpr const char* ClusterSpotLightSingleCollab = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/Common/ClusterSpotLightSingleCollab.comp";
        static constexpr const char* ClusterSpotLightSingleNative = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/Common/ClusterSpotLightSingleNative.comp";
        static constexpr const char* ClusterPointLightPrefixSum = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/Common/ClusterPointLightPrefixSum.comp";
        static constexpr const char* ClusterSpotLightPrefixSum = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/Common/ClusterSpotLightPrefixSum.comp";

        // Forward+ Cluster Light Culling - Double Culling (Collaborative & Native)
        static constexpr const char* ClusterDoubleCullingCollabDispatchSetup = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/Common/DoubleCulling/ClusterDoubleCullingCollabDispatchSetup.comp";
        static constexpr const char* ClusterPointLightCountCollab = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/Common/DoubleCulling/ClusterPointLightCountCollab.comp";
        static constexpr const char* ClusterSpotLightCountCollab = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/Common/DoubleCulling/ClusterSpotLightCountCollab.comp";
        static constexpr const char* ClusterPointLightWriteCollab = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/Common/DoubleCulling/ClusterPointLightWriteCollab.comp";
        static constexpr const char* ClusterSpotLightWriteCollab = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/Common/DoubleCulling/ClusterSpotLightWriteCollab.comp";
        static constexpr const char* ClusterDoubleCullingDispatchSetup = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/Common/DoubleCulling/ClusterDoubleCullingDispatchSetup.comp";
        static constexpr const char* ClusterPointLightCountNative = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/Common/DoubleCulling/ClusterPointLightCountNative.comp";
        static constexpr const char* ClusterPointLightPrefixSumReset = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/Common/DoubleCulling/ClusterPointLightPrefixSumReset.comp";
        static constexpr const char* ClusterPointLightWriteNative = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/Common/DoubleCulling/ClusterPointLightWriteNative.comp";
        static constexpr const char* ClusterSpotLightCountNative = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/Common/DoubleCulling/ClusterSpotLightCountNative.comp";
        static constexpr const char* ClusterSpotLightPrefixSumReset = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/Common/DoubleCulling/ClusterSpotLightPrefixSumReset.comp";
        static constexpr const char* ClusterSpotLightWriteNative = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/Common/DoubleCulling/ClusterSpotLightWriteNative.comp";

        // Forward+ Cluster Light Culling - Radix Sort Pairs
        static constexpr const char* ClusterRadixDispatchSetup = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/Common/RadixSort/ClusterRadixDispatchSetup.comp";
        static constexpr const char* ClusterPointLightEmitPairsCollab = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/Common/RadixSort/ClusterPointLightEmitPairsCollab.comp";
        static constexpr const char* ClusterPointLightEmitPairsNative = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/Common/RadixSort/ClusterPointLightEmitPairsNative.comp";
        static constexpr const char* ClusterPointLightRadixFinalizeSetup = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/Common/RadixSort/ClusterPointLightRadixFinalizeSetup.comp";
        static constexpr const char* ClusterPointLightRadixFinalize = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/Common/RadixSort/ClusterPointLightRadixFinalize.comp";
        static constexpr const char* ClusterSpotLightEmitPairsCollab = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/Common/RadixSort/ClusterSpotLightEmitPairsCollab.comp";
        static constexpr const char* ClusterSpotLightEmitPairsNative = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/Common/RadixSort/ClusterSpotLightEmitPairsNative.comp";
        static constexpr const char* ClusterSpotLightRadixFinalizeSetup = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/Common/RadixSort/ClusterSpotLightRadixFinalizeSetup.comp";
        static constexpr const char* ClusterSpotLightRadixFinalize = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/Common/RadixSort/ClusterSpotLightRadixFinalize.comp";

        // Forward+ Cluster Light Culling - Bitmatrix
        static constexpr const char* ClusterBitmatrixDispatchSetup = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/Common/Bitmatrix/ClusterBitmatrixDispatchSetup.comp";
        static constexpr const char* ClusterPointLightBitmatrixCullCollab = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/Common/Bitmatrix/ClusterPointLightBitmatrixCullCollab.comp";
        static constexpr const char* ClusterPointLightBitmatrixCullNative = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/Common/Bitmatrix/ClusterPointLightBitmatrixCullNative.comp";
        static constexpr const char* ClusterPointLightBitmatrixCompact = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/Common/Bitmatrix/ClusterPointLightBitmatrixCompact.comp";
        static constexpr const char* ClusterSpotLightBitmatrixCullCollab = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/Common/Bitmatrix/ClusterSpotLightBitmatrixCullCollab.comp";
        static constexpr const char* ClusterSpotLightBitmatrixCullNative = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/Common/Bitmatrix/ClusterSpotLightBitmatrixCullNative.comp";
        static constexpr const char* ClusterSpotLightBitmatrixCompact = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/Common/Bitmatrix/ClusterSpotLightBitmatrixCompact.comp";

        // Forward+ Cluster Light Culling - Linked List (UE-style)
        static constexpr const char* ClusterLinkedListDispatchSetup = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/Common/LinkedList/ClusterLinkedListDispatchSetup.comp";
        static constexpr const char* ClusterPointLightLinkedListBuildCollab = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/Common/LinkedList/ClusterPointLightLinkedListBuildCollab.comp";
        static constexpr const char* ClusterPointLightLinkedListBuildNative = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/Common/LinkedList/ClusterPointLightLinkedListBuildNative.comp";
        static constexpr const char* ClusterPointLightLinkedListCompact = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/Common/LinkedList/ClusterPointLightLinkedListCompact.comp";
        static constexpr const char* ClusterSpotLightLinkedListBuildCollab = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/Common/LinkedList/ClusterSpotLightLinkedListBuildCollab.comp";
        static constexpr const char* ClusterSpotLightLinkedListBuildNative = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/Common/LinkedList/ClusterSpotLightLinkedListBuildNative.comp";
        static constexpr const char* ClusterSpotLightLinkedListCompact = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/Common/LinkedList/ClusterSpotLightLinkedListCompact.comp";
        
        static constexpr const char* TileSetupDHBAC = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/DHBAC/TileSetup.comp";
        static constexpr const char* ClusterSetupDHBAC = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/DHBAC/ClusterSetup.comp";
        static constexpr const char* ClusterSetupDHAC = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/DHAC/ClusterSetup.comp";

        static constexpr const char* ClusterSetupVFC = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/VFC/ClusterSetup.comp";

        static constexpr const char* TileSetupDBAC = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/DBAC/TileSetup.comp";
        static constexpr const char* ClusterSetupDBAC = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/DBAC/ClusterSetup.comp";

        static constexpr const char* ClusterSetupDBC = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/DBC/ClusterSetup.comp";
        static constexpr const char* ClusterSetupDBBC = "Engine/Shaders/Passes/Shading/ForwardPlus/Techniques/DBBC/ClusterSetup.comp";

        static constexpr const char* PreDepthFrag = "Engine/Shaders/Passes/Shading/ForwardPlus/DepthPrepass/PreDepth.frag";
        static constexpr const char* MeshletPreDepthMesh = "Engine/Shaders/Passes/Shading/ForwardPlus/DepthPrepass/MeshletPreDepth.mesh";
        static constexpr const char* TraditionalPreDepthVert = "Engine/Shaders/Passes/Shading/ForwardPlus/DepthPrepass/TraditionalPreDepth.vert";

        static constexpr const char* OpaqueForwardFrag = "Engine/Shaders/Passes/Shading/ForwardPlus/Lighting/OpaqueForward.frag";
        static constexpr const char* OpaqueForwardVisibilityComp = "Engine/Shaders/Passes/Shading/ForwardPlus/Lighting/OpaqueForwardVisibility.comp";

        static constexpr const char* TransparentCompositeFrag = "Engine/Shaders/Passes/Shading/Wboit/TransparentComposite.frag";
        static constexpr const char* TransparentForwardFrag = "Engine/Shaders/Passes/Shading/Wboit/TransparentForward.frag";

        static constexpr const char* WireframePhysicsVert = "Engine/Shaders/Passes/Wireframe/WireframePhysics.vert";
        static constexpr const char* WireframeSetup = "Engine/Shaders/Passes/Wireframe/WireframeSetup.comp";
        static constexpr const char* WireframeMeshVert = "Engine/Shaders/Passes/Wireframe/WireframeMesh.vert";
        static constexpr const char* WireframeMeshletMesh = "Engine/Shaders/Passes/Wireframe/WireframeMeshlet.mesh";
        static constexpr const char* WireframeFrag = "Engine/Shaders/Passes/Wireframe/Wireframe.frag";
        static constexpr const char* WireframeDebugVert = "Engine/Shaders/Passes/Wireframe/WireframeDebug.vert";
        static constexpr const char* WireframeClusterVert = "Engine/Shaders/Passes/Wireframe/WireframeCluster.vert";

        static constexpr const char* DebugVisibilityFrag = "Engine/Shaders/Passes/Shading/Visibility/DebugVisibility.frag";
        static constexpr const char* SsaoComp = "Engine/Shaders/Passes/PostProcess/Ssao/Ssao.comp";
        static constexpr const char* HbaoComp = "Engine/Shaders/Passes/PostProcess/Ssao/Hbao.comp";
        static constexpr const char* SsaoBlurComp = "Engine/Shaders/Passes/PostProcess/Ssao/SsaoBlur.comp";

        static constexpr const char* InfiniteGridFrag = "Engine/Shaders/Passes/PostProcess/InfiniteGrid/InfiniteGrid.frag";

        static constexpr const char* GeometryCullingCommandResetComp = "Engine/Shaders/Passes/Culling/Geometry/GeometryCullingCommandReset.comp";
        static constexpr const char* GeometryMeshCullingComp = "Engine/Shaders/Passes/Culling/Geometry/GeometryMeshCulling.comp";
        static constexpr const char* GeometryModelCullingComp = "Engine/Shaders/Passes/Culling/Geometry/GeometryModelCulling.comp";
        static constexpr const char* GeometryStaticChunkCullingComp = "Engine/Shaders/Passes/Culling/Geometry/GeometryStaticChunkCulling.comp";
        static constexpr const char* GeometryStaticModelCullingComp = "Engine/Shaders/Passes/Culling/Geometry/GeometryStaticModelCulling.comp";
        static constexpr const char* GeometryMortonChunkCullingComp = "Engine/Shaders/Passes/Culling/Geometry/GeometryMortonChunkCulling.comp";
        static constexpr const char* GeometryMortonModelCullingComp = "Engine/Shaders/Passes/Culling/Geometry/GeometryMortonModelCulling.comp";

        static constexpr const char* DirectionLightShadowFrag = "Engine/Shaders/Passes/Shadow/DirectionLight/DirectionLightShadow.frag";
        static constexpr const char* DirectionLightShadowTransparentFrag = "Engine/Shaders/Passes/Shadow/DirectionLight/DirectionLightShadowTransparent.frag";
        static constexpr const char* DirectionLightShadowTraditionalVert = "Engine/Shaders/Passes/Shadow/DirectionLight/DirectionLightShadowTraditional.vert";
        static constexpr const char* DirectionLightShadowMeshletTask = "Engine/Shaders/Passes/Shadow/DirectionLight/DirectionLightShadowMeshlet.task";
        static constexpr const char* DirectionLightShadowMeshletMesh = "Engine/Shaders/Passes/Shadow/DirectionLight/DirectionLightShadowMeshlet.mesh";

        static constexpr const char* DirectionLightShadowCullingCommandResetComp = "Engine/Shaders/Passes/Culling/DirectionLight/DirectionLightShadowCullingCommandReset.comp";
        static constexpr const char* DirectionLightShadowMeshCullingComp = "Engine/Shaders/Passes/Culling/DirectionLight/DirectionLightShadowMeshCulling.comp";
        static constexpr const char* DirectionLightShadowModelCullingComp = "Engine/Shaders/Passes/Culling/DirectionLight/DirectionLightShadowModelCulling.comp";
        static constexpr const char* DirectionLightShadowStaticChunkCullingComp = "Engine/Shaders/Passes/Culling/DirectionLight/DirectionLightShadowStaticChunkCulling.comp";
        static constexpr const char* DirectionLightShadowStaticModelCullingComp = "Engine/Shaders/Passes/Culling/DirectionLight/DirectionLightShadowStaticModelCulling.comp";
        static constexpr const char* DirectionLightShadowMortonChunkCullingComp = "Engine/Shaders/Passes/Culling/DirectionLight/DirectionLightShadowMortonChunkCulling.comp";
        static constexpr const char* DirectionLightShadowMortonModelCullingComp = "Engine/Shaders/Passes/Culling/DirectionLight/DirectionLightShadowMortonModelCulling.comp";

        static constexpr const char* DirectionLightShadowWorkGraphModelCullingComp = "Engine/Shaders/Passes/Culling/DirectionLight/DirectionLightShadowWorkGraphModelCulling.comp";
        static constexpr const char* DirectionLightShadowWorkGraphStaticChunkCullingComp = "Engine/Shaders/Passes/Culling/DirectionLight/DirectionLightShadowWorkGraphStaticChunkCulling.comp";
        static constexpr const char* DirectionLightShadowWorkGraphStaticModelCullingComp = "Engine/Shaders/Passes/Culling/DirectionLight/DirectionLightShadowWorkGraphStaticModelCulling.comp";
        static constexpr const char* DirectionLightShadowWorkGraphMortonChunkCullingComp = "Engine/Shaders/Passes/Culling/DirectionLight/DirectionLightShadowWorkGraphMortonChunkCulling.comp";
        static constexpr const char* DirectionLightShadowWorkGraphMortonModelCullingComp = "Engine/Shaders/Passes/Culling/DirectionLight/DirectionLightShadowWorkGraphMortonModelCulling.comp";
        static constexpr const char* DirectionLightShadowWorkGraphMeshCullingComp = "Engine/Shaders/Passes/Culling/DirectionLight/DirectionLightShadowWorkGraphMeshCulling.comp";

        static constexpr const char* DirectionLightShadowAnimatedExtractionComp = "Engine/Shaders/Passes/Culling/DirectionLight/DirectionLightShadowAnimatedExtraction.comp";

        static constexpr const char* SpotLightCulling = "Engine/Shaders/Passes/Culling/SpotLight/SpotLightCulling.comp";
        static constexpr const char* SpotLightShadowFrag = "Engine/Shaders/Passes/Shadow/SpotLight/SpotLightShadow.frag";
        static constexpr const char* SpotLightShadowTransparentFrag = "Engine/Shaders/Passes/Shadow/SpotLight/SpotLightShadowTransparent.frag";
        static constexpr const char* SpotLightShadowTraditionalVert = "Engine/Shaders/Passes/Shadow/SpotLight/SpotLightShadowTraditional.vert";
        static constexpr const char* SpotLightShadowMeshletTask = "Engine/Shaders/Passes/Shadow/SpotLight/SpotLightShadowMeshlet.task";
        static constexpr const char* SpotLightShadowMeshletMesh = "Engine/Shaders/Passes/Shadow/SpotLight/SpotLightShadowMeshlet.mesh";

        static constexpr const char* SpotLightShadowAtlasAllocatorComp = "Engine/Shaders/Passes/Culling/SpotLight/SpotLightShadowAtlasAllocator.comp";
        static constexpr const char* SpotLightShadowCullingCommandResetComp = "Engine/Shaders/Passes/Culling/SpotLight/SpotLightShadowCullingCommandReset.comp";
        static constexpr const char* SpotLightShadowModelCullingComp = "Engine/Shaders/Passes/Culling/SpotLight/SpotLightShadowModelCulling.comp";
        static constexpr const char* SpotLightShadowMeshCullingComp = "Engine/Shaders/Passes/Culling/SpotLight/SpotLightShadowMeshCulling.comp";
        static constexpr const char* SpotLightShadowFinalizeSetupComp = "Engine/Shaders/Passes/Culling/SpotLight/SpotLightShadowFinalizeSetup.comp";
        static constexpr const char* SpotLightShadowFinalizeComp = "Engine/Shaders/Passes/Culling/SpotLight/SpotLightShadowFinalize.comp";
        static constexpr const char* SpotLightShadowMortonChunkCullingComp = "Engine/Shaders/Passes/Culling/SpotLight/SpotLightShadowMortonChunkCulling.comp";
        static constexpr const char* SpotLightShadowMortonModelCullingComp = "Engine/Shaders/Passes/Culling/SpotLight/SpotLightShadowMortonModelCulling.comp";
        static constexpr const char* SpotLightShadowStaticChunkCullingComp = "Engine/Shaders/Passes/Culling/SpotLight/SpotLightShadowStaticChunkCulling.comp";
        static constexpr const char* SpotLightShadowStaticModelCullingComp = "Engine/Shaders/Passes/Culling/SpotLight/SpotLightShadowStaticModelCulling.comp";

        static constexpr const char* PointLightCulling = "Engine/Shaders/Passes/Culling/PointLight/PointLightCulling.comp";
        static constexpr const char* PointLightShadowFrag = "Engine/Shaders/Passes/Shadow/PointLight/PointLightShadow.frag";
        static constexpr const char* PointLightShadowTransparentFrag = "Engine/Shaders/Passes/Shadow/PointLight/PointLightShadowTransparent.frag";
        static constexpr const char* PointLightShadowTraditionalVert = "Engine/Shaders/Passes/Shadow/PointLight/PointLightShadowTraditional.vert";
        static constexpr const char* PointLightShadowMeshletTask = "Engine/Shaders/Passes/Shadow/PointLight/PointLightShadowMeshlet.task";
        static constexpr const char* PointLightShadowMeshletMesh = "Engine/Shaders/Passes/Shadow/PointLight/PointLightShadowMeshlet.mesh";

        static constexpr const char* PointLightShadowAtlasAllocatorComp = "Engine/Shaders/Passes/Culling/PointLight/PointLightShadowAtlasAllocator.comp";
        static constexpr const char* PointLightShadowCullingCommandResetComp = "Engine/Shaders/Passes/Culling/PointLight/PointLightShadowCullingCommandReset.comp";
        static constexpr const char* PointLightShadowModelCullingComp = "Engine/Shaders/Passes/Culling/PointLight/PointLightShadowModelCulling.comp";
        static constexpr const char* PointLightShadowMeshCullingComp = "Engine/Shaders/Passes/Culling/PointLight/PointLightShadowMeshCulling.comp";
        static constexpr const char* PointLightShadowFinalizeSetupComp = "Engine/Shaders/Passes/Culling/PointLight/PointLightShadowFinalizeSetup.comp";
        static constexpr const char* PointLightShadowFinalizeComp = "Engine/Shaders/Passes/Culling/PointLight/PointLightShadowFinalize.comp";
        static constexpr const char* PointLightShadowMortonChunkCullingComp = "Engine/Shaders/Passes/Culling/PointLight/PointLightShadowMortonChunkCulling.comp";
        static constexpr const char* PointLightShadowMortonModelCullingComp = "Engine/Shaders/Passes/Culling/PointLight/PointLightShadowMortonModelCulling.comp";
        static constexpr const char* PointLightShadowStaticChunkCullingComp = "Engine/Shaders/Passes/Culling/PointLight/PointLightShadowStaticChunkCulling.comp";
        static constexpr const char* PointLightShadowStaticModelCullingComp = "Engine/Shaders/Passes/Culling/PointLight/PointLightShadowStaticModelCulling.comp";

        static constexpr const char* MaterialPreviewVert = "Engine/Shaders/Passes/Preview/MaterialPreview.vert";
        static constexpr const char* MaterialPreviewFrag = "Engine/Shaders/Passes/Preview/MaterialPreview.frag";

        static constexpr const char* ModelPreviewVert = "Engine/Shaders/Passes/Preview/ModelPreview.vert";
        static constexpr const char* ModelPreviewFrag = "Engine/Shaders/Passes/Preview/ModelPreview.frag";

        static constexpr const char* AnimationPreviewVert = "Engine/Shaders/Passes/Preview/AnimationPreview.vert";
        static constexpr const char* AnimationPreviewFrag = "Engine/Shaders/Passes/Preview/AnimationPreview.frag";

        static constexpr const char* YuvToRgbComp = "Engine/Shaders/Passes/Video/YuvToRgb.comp";

        static constexpr const char* EquirectangularToCube = "Engine/Shaders/Passes/Environment/EquirectangularToCube.comp";
        static constexpr const char* CubemapDownsample = "Engine/Shaders/Passes/Environment/CubemapDownsample.comp";
        static constexpr const char* IrradianceConvolution = "Engine/Shaders/Passes/Environment/IrradianceConvolution.comp";
        static constexpr const char* PrefilterConvolution = "Engine/Shaders/Passes/Environment/PrefilterConvolution.comp";
        static constexpr const char* BrdfLut = "Engine/Shaders/Passes/Environment/BrdfLut.comp";
    }; 
}