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
#include "Engine/Serialization/Schema/Schema.h"
#include "Engine/Scene/Settings/CullingSettings.h"
#include "Engine/Scene/Settings/LightingSettings.h"
#include "Engine/Scene/Settings/PostProcessSettings.h"
#include "Engine/Scene/Settings/DebugSettings.h"
#include "Engine/Scene/Settings/EnvironmentSettings.h"
#include "Engine/Scene/Settings/SceneSettings.h"
#include <type_traits>

namespace Syn
{
    template <>
    struct Schema<CullingSettings>
    {
        static constexpr bool exists = true;

        template <typename Archive, typename U>
        static void Invoke(Archive& ar, const char* name, U& val)
        {
            ScopedArchiveObject obj(ar, name);
            auto& settings = const_cast<std::remove_const_t<U>&>(val);

            // Hardware Devices
            ar.Property("geometryCullingDevice", settings.geometryCullingDevice);
            ar.Property("spotLightCullingDevice", settings.spotLightCullingDevice);
            ar.Property("pointLightCullingDevice", settings.pointLightCullingDevice);
            ar.Property("directionLightShadowCullingDevice", settings.directionLightShadowCullingDevice);
            ar.Property("spotLightShadowCullingDevice", settings.spotLightShadowCullingDevice);
            ar.Property("pointLightShadowCullingDevice", settings.pointLightShadowCullingDevice);

            // Acceleration & Framework Flags
            ar.Property("geometrySpatialAcceleration", settings.geometrySpatialAcceleration);
            ar.Property("directionLightShadowSpatialAcceleration", settings.directionLightShadowSpatialAcceleration);
            ar.Property("spotLightShadowSpatialAcceleration", settings.spotLightShadowSpatialAcceleration);
            ar.Property("pointLightShadowSpatialAcceleration", settings.pointLightShadowSpatialAcceleration);
            
            ar.Property("enableHiz", settings.enableHiz);
            ar.Property("enableMeshletConeCulling", settings.enableMeshletConeCulling);
            ar.Property("enableGeometryDynamicLod", settings.enableGeometryDynamicLod);
            ar.Property("enableDirectionLightShadowDynamicLod", settings.enableDirectionLightShadowDynamicLod);
            ar.Property("enablePointLightShadowDynamicLod", settings.enablePointLightShadowDynamicLod);
            ar.Property("enableSpotLightShadowDynamicLod", settings.enableSpotLightShadowDynamicLod);

            // Frustum Culling Toggles
            ar.Property("enableFrustumCulling", settings.enableFrustumCulling);
            ar.Property("enableChunkFrustumCulling", settings.enableChunkFrustumCulling);
            ar.Property("enableModelFrustumCulling", settings.enableModelFrustumCulling);
            ar.Property("enableMeshFrustumCulling", settings.enableMeshFrustumCulling);
            ar.Property("enableMeshletFrustumCulling", settings.enableMeshletFrustumCulling);
            ar.Property("enablePointLightFrustumCulling", settings.enablePointLightFrustumCulling);
            ar.Property("enableSpotLightFrustumCulling", settings.enableSpotLightFrustumCulling);

            // Occlusion Culling Toggles
            ar.Property("enableOcclusionCulling", settings.enableOcclusionCulling);
            ar.Property("enableChunkOcclusionCulling", settings.enableChunkOcclusionCulling);
            ar.Property("enableModelOcclusionCulling", settings.enableModelOcclusionCulling);
            ar.Property("enableMeshOcclusionCulling", settings.enableMeshOcclusionCulling);
            ar.Property("enableMeshletOcclusionCulling", settings.enableMeshletOcclusionCulling);
            ar.Property("enablePointLightOcclusionCulling", settings.enablePointLightOcclusionCulling);
            ar.Property("enableSpotLightOcclusionCulling", settings.enableSpotLightOcclusionCulling);
        }
    };

    template <>
    struct Schema<LightingSettings>
    {
        static constexpr bool exists = true;

        template <typename Archive, typename U>
        static void Invoke(Archive& ar, const char* name, U& val)
        {
            ScopedArchiveObject obj(ar, name);
            auto& settings = const_cast<std::remove_const_t<U>&>(val);

            ar.Property("renderResolution", settings.renderResolution);
            ar.Property("viewportDisplayMode", settings.viewportDisplayMode);
            ar.Property("pipelineType", settings.pipelineType);
            ar.Property("forwardPlusOpaqueShadingMode", settings.forwardPlusOpaqueShadingMode);
            ar.Property("forwardPlusTechnique", settings.forwardPlusTechnique);
            ar.Property("msaaSamples", settings.msaaSamples);
            ar.Property("clusterSlicingMode", settings.clusterSlicingMode);
            ar.Property("tileSize", settings.tileSize);
            ar.Property("maxSlicesPerTile", settings.maxSlicesPerTile);
            ar.Property("dhbacHizSampleMip", settings.dhbacHizSampleMip);
            ar.Property("ambientStrength", settings.ambientStrength);
            ar.Property("emissiveStrength", settings.emissiveStrength);

            // Lighting Features Toggles (Shared)
            ar.Property("enableReverseZ", settings.enableReverseZ);
            ar.Property("enableEmissiveAo", settings.enableEmissiveAo);
            ar.Property("enablePointLights", settings.enablePointLights);
            ar.Property("enableSpotLights", settings.enableSpotLights);
            ar.Property("enableDirectionalLights", settings.enableDirectionalLights);

            // Forward+ Clustering Toggles
            ar.Property("enableForwardPlusOpaqueClustering", settings.enableForwardPlusOpaqueClustering);
            ar.Property("enableForwardPlusTransparentClustering", settings.enableForwardPlusTransparentClustering);
        }
    };

    template <>
    struct Schema<PostProcessSettings>
    {
        static constexpr bool exists = true;

        template <typename Archive, typename U>
        static void Invoke(Archive& ar, const char* name, U& val)
        {
            ScopedArchiveObject obj(ar, name);
            auto& settings = const_cast<std::remove_const_t<U>&>(val);

            // Tone Mapping
            ar.Property("enableToneMapping", settings.enableToneMapping);
            ar.Property("toneMappingAlgorithm", settings.toneMappingAlgorithm);
            ar.Property("exposure", settings.exposure);
            ar.Property("gamma", settings.gamma);

            // Bloom
            ar.Property("enableBloom", settings.enableBloom);
            ar.Property("bloomThreshold", settings.bloomThreshold);
            ar.Property("bloomKnee", settings.bloomKnee);
            ar.Property("bloomMaxMipLevels", settings.bloomMaxMipLevels);
            ar.Property("bloomScatter", settings.bloomScatter);
            ar.Property("bloomFilterRadius", settings.bloomFilterRadius);
            ar.Property("bloomStrength", settings.bloomStrength);

            // Ambient Occlusion
            ar.Property("enableSsao", settings.enableSsao);
            ar.Property("enableSsaoLight", settings.enableSsaoLight);
            ar.Property("aoAlgorithm", settings.aoAlgorithm);
            ar.Property("aoRadius", settings.aoRadius);
            ar.Property("aoIntensity", settings.aoIntensity);
            ar.Property("maxOcclusionDistance", settings.maxOcclusionDistance);
            ar.Property("depthSharpness", settings.depthSharpness);
            ar.Property("bias", settings.bias);
            ar.Property("sampleCount", settings.sampleCount);
            ar.Property("hbaoDirections", settings.hbaoDirections);
            ar.Property("hbaoSteps", settings.hbaoSteps);
            ar.Property("hbaoBias", settings.hbaoBias);
            ar.Property("hbaoMaxRadiusPixels", settings.hbaoMaxRadiusPixels);
        }
    };

    template <>
    struct Schema<DebugSettings>
    {
        static constexpr bool exists = true;

        template <typename Archive, typename U>
        static void Invoke(Archive& ar, const char* name, U& val)
        {
            ScopedArchiveObject obj(ar, name);
            auto& settings = const_cast<std::remove_const_t<U>&>(val);

            ar.Property("useDebugCamera", settings.useDebugCamera);
            ar.Property("enableTransparentPicking", settings.enableTransparentPicking);
            ar.Property("enableDebugVisibility", settings.enableDebugVisibility);
            ar.Property("debugVisibilityMode", settings.debugVisibilityMode);

            // Geometry Wireframes
            ar.Property("enableWireframeMeshAabb", settings.enableWireframeMeshAabb);
            ar.Property("enableWireframeMeshSphere", settings.enableWireframeMeshSphere);
            ar.Property("enableWireframeMeshletAabb", settings.enableWireframeMeshletAabb);
            ar.Property("enableWireframeMeshletSphere", settings.enableWireframeMeshletSphere);
            ar.Property("enableWireframeMeshletCone", settings.enableWireframeMeshletCone);
            ar.Property("enableStaticChunkAabbWireframe", settings.enableStaticChunkAabbWireframe);
            ar.Property("enableMortonChunkAabbWireframe", settings.enableMortonChunkAabbWireframe);

            // Light Wireframes
            ar.Property("enablePointLightSphereWireframe", settings.enablePointLightSphereWireframe);
            ar.Property("enablePointLightAabbWireframe", settings.enablePointLightAabbWireframe);
            ar.Property("enableSpotLightSphereWireframe", settings.enableSpotLightSphereWireframe);
            ar.Property("enableSpotLightAabbWireframe", settings.enableSpotLightAabbWireframe);
            ar.Property("enableSpotLightConeWireframe", settings.enableSpotLightConeWireframe);
            ar.Property("enableSpotLightPyramidWireframe", settings.enableSpotLightPyramidWireframe);

            // Forward+ Cluster Wireframes
            ar.Property("enableForwardPlusOpaqueClusterWireframe", settings.enableForwardPlusOpaqueClusterWireframe);
            ar.Property("enableForwardPlusTransparentClusterWireframe", settings.enableForwardPlusTransparentClusterWireframe);

            // Physics Colliders
            ar.Property("enablePhysicsWireframe", settings.enablePhysicsWireframe);

            // Billboards
            ar.Property("enableBillboardCameras", settings.enableBillboardCameras);
            ar.Property("enableBillboardPointLights", settings.enableBillboardPointLights);
            ar.Property("enableBillboardSpotLights", settings.enableBillboardSpotLights);
            ar.Property("enableBillboardDirectionalLights", settings.enableBillboardDirectionalLights);

            // Selection Outlines
            ar.Property("enableSelectedOutline", settings.enableSelectedOutline);
            ar.Property("enableSelectedHierarchyOutline", settings.enableSelectedHierarchyOutline);
            ar.Property("outlinePrimaryColor", settings.outlinePrimaryColor);
            ar.Property("outlineSecondaryColor", settings.outlineSecondaryColor);
            ar.Property("outlineThickness", settings.outlineThickness);

            // Infinite Grid
            ar.Property("enableInfiniteGrid", settings.enableInfiniteGrid);
            ar.Property("gridScale", settings.gridScale);
            ar.Property("fadeDistance", settings.fadeDistance);
            ar.Property("gridThickness", settings.gridThickness);
            ar.Property("axisThickness", settings.axisThickness);
            ar.Property("gridShowXZ", settings.gridShowXZ);
            ar.Property("gridShowXY", settings.gridShowXY);
            ar.Property("gridShowYZ", settings.gridShowYZ);
            ar.Property("gridShowAxisX", settings.gridShowAxisX);
            ar.Property("gridShowAxisY", settings.gridShowAxisY);
            ar.Property("gridShowAxisZ", settings.gridShowAxisZ);
            ar.Property("gridColor", settings.gridColor);
            ar.Property("axisXColor", settings.axisXColor);
            ar.Property("axisYColor", settings.axisYColor);
            ar.Property("axisZColor", settings.axisZColor);
        }
    };

    template <>
    struct Schema<EnvironmentSettings>
    {
        static constexpr bool exists = true;

        template <typename Archive, typename U>
        static void Invoke(Archive& ar, const char* name, U& val)
        {
            ScopedArchiveObject obj(ar, name);
            auto& settings = const_cast<std::remove_const_t<U>&>(val);

            ar.Property("enableEnvironment", settings.enableEnvironment);
            ar.Property("enableSky", settings.enableSky);
            ar.Property("skyMode", settings.skyMode);
            ar.Property("skyTint", settings.skyTint);
            ar.Property("skyRotation", settings.skyRotation);
            ar.Property("skyIntensity", settings.skyIntensity);
            ar.Property("skyExposureEV", settings.skyExposureEV);
            ar.Property("ambientIntensity", settings.ambientIntensity);
        }
    };

    template <>
    struct Schema<SceneSettings>
    {
        static constexpr bool exists = true;

        template <typename Archive, typename U>
        static void Invoke(Archive& ar, const char* name, U& val)
        {
            ScopedArchiveObject obj(ar, name);
            auto& settings = const_cast<std::remove_const_t<U>&>(val);

            ar.Property("Culling", settings.culling);
            ar.Property("Lighting", settings.lighting);
            ar.Property("PostProcess", settings.postProcess);
            ar.Property("Debug", settings.debug);
            ar.Property("Environment", settings.environment);
        }
    };
}