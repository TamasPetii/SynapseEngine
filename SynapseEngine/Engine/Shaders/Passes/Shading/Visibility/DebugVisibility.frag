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
#extension GL_EXT_shader_explicit_arithmetic_types_int64 : require

#include "../../../Includes/Core.glsl"
#include "../../../Includes/Common/Visibility.glsl"
#include "../../../Includes/Utils/VisibilityResolve.glsl"
#include "../../../Includes/Utils/ColorMath.glsl"
#include "../../../Includes/Common/FrameGlobalContext.glsl" 
#include "../../../Includes/Common/Model.glsl"
#include "../../../Includes/Common/Camera.glsl"
#include "../../../Includes/Common/Transform.glsl"
#include "../../../Includes/Common/Material.glsl"
#include "../../../Includes/Common/Cluster.glsl"
#include "../../../Includes/Utils/ClusterMath.glsl"

layout(location = 0) in vec2 inUV;
layout(location = 0) out vec4 outColor;

layout(set = 2, binding = 0) uniform usampler2D entityIndexTexture;
layout(set = 2, binding = 1) uniform usampler2D visibilityTexture;

#include "../../../Includes/PushConstants/DebugVisibilityPC.glsl"

layout(push_constant) uniform PushConstants { 
    DebugVisibilityPC pc;
};

void main() {
    FrameGlobalContext ctx = GET_FRAME_CONTEXT(pc.frameGlobalContextBufferAddr);

    ivec2 texCoords = ivec2(gl_FragCoord.xy);
    uint entityId = texelFetch(entityIndexTexture, texCoords, 0).r;
    uvec2 visData = texelFetch(visibilityTexture, texCoords, 0).xy;

    if (entityId == INVALID_INDEX) {
        outColor = vec4(0.05, 0.05, 0.05, 1.0);
        return;
    }

    ResolvedVisibility vis;
    bool resolvedOk = ResolveVisibilityPixel(ctx, entityId, visData, vis);
    uint pipeFlag = resolvedOk ? vis.isMeshletPipeline : VIS_PIPELINE_TRADITIONAL;
    uint lodIdx   = resolvedOk ? vis.lodIndex : 0u;
    uint meshIdx  = resolvedOk ? vis.meshIndex : 0u;

    switch (pc.debugMode) {
        case DEBUG_MODE_ENTITY_ID: {
            outColor = vec4(idToColor(entityId), 1.0);
            break;
        }

        case DEBUG_MODE_PIPELINE_TYPE: {
            outColor = (pipeFlag == VIS_PIPELINE_MESH_SHADER) ? vec4(0.1, 0.8, 0.2, 1.0) : vec4(0.8, 0.1, 0.1, 1.0);
            break;
        }

        case DEBUG_MODE_LOD_LEVEL: {
            float lodG = 1.0 - (float(lodIdx) * 0.25);
            outColor = vec4(vec3(lodG), 1.0);
            break;
        }

        case DEBUG_MODE_MESH_INDEX: {
            outColor = vec4(idToColor(entityId ^ hash(meshIdx)), 1.0);
            break;
        }

        case DEBUG_MODE_MESHLET_INDEX: {
            if (resolvedOk && pipeFlag == VIS_PIPELINE_MESH_SHADER) {
                uint combinedHash = entityId ^ hash(vis.meshIndex) ^ hash(vis.localMeshletIndex);
                outColor = vec4(idToColor(combinedHash), 1.0);
            } else {
                outColor = vec4(0.1, 0.1, 0.1, 1.0);
            }
            break;
        }

        case DEBUG_MODE_TRIANGLE_INDEX: {
            outColor = vec4(idToColor(entityId ^ hash(vis.meshIndex) ^ hash(vis.localTriangleIndex)), 1.0);
            break;
        }

        case DEBUG_MODE_ALL_COMBINED: {
            if (!resolvedOk || pipeFlag == VIS_PIPELINE_TRADITIONAL) {
                outColor = vec4(getDebugColor(entityId, meshIdx, lodIdx, gl_FragCoord.xy), 1.0);
            } else {
                outColor = vec4(getMeshletLodColor(entityId, vis.globalMeshletIndex ^ hash(vis.meshIndex), lodIdx), 1.0);
            }
            break;
        }
        
        case DEBUG_MODE_MATERIAL_TYPE: {
            uint modelDenseIndex = GET_SPARSE_INDEX(ctx.modelSparseMapBufferAddr, entityId);
            
            if (modelDenseIndex == INVALID_INDEX || !resolvedOk) {
                outColor = vec4(1.0, 0.0, 1.0, 1.0);
                break;
            }

            ModelComponent comp = GET_MODEL_COMP(ctx.modelBufferAddr, modelDenseIndex);

            uint materialId = GET_MATERIAL_INDEX(ctx.materialLookupBufferAddr, comp.materialOffset + meshIdx);
            Material mat = GET_MATERIAL(ctx.materialBufferAddr, materialId);
            
            uint matType = 0; 
            if (IS_TRANSPARENT(mat) && IS_DOUBLE_SIDED(mat))       matType = 3;
            else if (IS_TRANSPARENT(mat) && !IS_DOUBLE_SIDED(mat)) matType = 2;
            else if (!IS_TRANSPARENT(mat) && IS_DOUBLE_SIDED(mat)) matType = 1;

            vec2 baseColor = MAT_TYPE_COLORS[matType % 4];
            
            float hashMod = (float(hash(materialId) & 0xFF) / 255.0) * 0.4 - 0.2;
            outColor = vec4(clamp(baseColor + hashMod, 0.0, 1.0), 0.2, 1.0);

            break;
        }

        case DEBUG_MODE_CLUSTER_SLICES: {
            uint tileX = uint(gl_FragCoord.x) / ctx.tileSize;
            uint tileY = uint(gl_FragCoord.y) / ctx.tileSize;
            uint tileIndex = tileY * ctx.tileCountX + tileX;
            TileData tile = GET_TILE_DATA(ctx.forwardPlusTileGridListBufferAddr, tileIndex);
            uint activeClusterCount = GetTileActiveClusterCount(tile.sliceCount, tile.sliceMask);
            
            float heat = float(activeClusterCount) / 16.0; 
            vec3 heatColor = GetHeatmapColor(heat);
            
            if (int(gl_FragCoord.x) % int(ctx.tileSize) == 0 || int(gl_FragCoord.y) % int(ctx.tileSize) == 0) {
                heatColor = vec3(1.0); 
            }
            
            outColor = vec4(heatColor, 1.0);
            break;
        }
        
        case DEBUG_MODE_CLUSTER_LIGHTS: {
            uint tileX = uint(gl_FragCoord.x) / ctx.tileSize;
            uint tileY = uint(gl_FragCoord.y) / ctx.tileSize;
            uint tileIndex = tileY * ctx.tileCountX + tileX;
            TileData tile = GET_TILE_DATA(ctx.forwardPlusTileGridListBufferAddr, tileIndex);
            uint activeClusterCount = GetTileActiveClusterCount(tile.sliceCount, tile.sliceMask);
            
            uint totalLights = 0;
            for(uint s = 0; s < activeClusterCount; ++s) {
                uint clusterIndex = tile.clusterBaseOffset + s;
                ClusterData cluster = GET_CLUSTER_DATA(ctx.forwardPlusClusterListBufferAddr, clusterIndex);
                totalLights += (cluster.pointLightCount + cluster.spotLightCount);
            }
            
            float heat = float(totalLights) / 64.0; 
            vec3 heatColor = GetHeatmapColor(heat);
            
            if (int(gl_FragCoord.x) % int(ctx.tileSize) == 0 || int(gl_FragCoord.y) % int(ctx.tileSize) == 0) {
                heatColor = vec3(1.0); 
            }
            
            outColor = vec4(heatColor, 1.0);
            break;   
        }
    }
}
