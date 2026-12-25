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

#include "../../../../Includes/Core.glsl"
#include "../../../../Includes/Common/Visibility.glsl"
#include "../../../../Includes/Common/FrameGlobalContext.glsl"
#include "../../../../Includes/Common/Texture.glsl"
#include "../../../../Includes/Common/Material.glsl"
#include "../../../../Includes/Utils/ColorMath.glsl"
#include "../../../../Includes/Utils/MaterialMath.glsl"

layout(location = 0) in vec3 inNormal;
layout(location = 1) in vec4 inTangent;
layout(location = 2) in vec2 inUV;
layout(location = 3) in flat uvec4 inId; // (EntityId, MaterialId, DrawDescriptorIdx, PartialPayload)

layout(location = 0) out vec4 outColorMetallic;
layout(location = 1) out vec4 outNormalRoughness;
layout(location = 2) out vec4 outEmissiveAo;
layout(location = 3) out uint outEntityId;
layout(location = 4) out uvec2 outVisibility;

#include "../../../../Includes/PushConstants/TraditionalMeshletPassPC.glsl"

layout(push_constant) uniform PushConstants {
   TraditionalMeshletPassPC pc;
};

#ifndef ENABLE_ALPHA_TEST
layout(early_fragment_tests) in;
#endif

void main() {
    FrameGlobalContext ctx = GET_FRAME_CONTEXT(pc.frameGlobalContextBufferAddr);
    
    uint entityId          = inId.x;
    uint materialId        = inId.y;
    uint drawDescriptorIdx = inId.z;
    uint finalPayload      = FINALIZE_VIS_PAYLOAD(inId.w, gl_PrimitiveID);

    // 1. Fetch Material
    Material mat = GET_MATERIAL(ctx.materialBufferAddr, materialId);
    vec2 finalUV = inUV * mat.uvScale;

    // 2. Evaluate Albedo & Alpha
    vec4 albedoAlpha = EvaluateAlbedoAlpha(ctx.textureMetadataBufferAddr, mat, finalUV, vec2(0.0), vec2(0.0));

    #ifdef ENABLE_ALPHA_TEST
    if (IS_ALPHA_TESTED(mat) && albedoAlpha.a < ctx.alphaLimitDiscard) {
        discard;
    }
    #endif

    // 3. Evaluate Normals & TBN
    bool frontFacing = IS_DOUBLE_SIDED(mat) ? gl_FrontFacing : true;
    vec3 finalNormal = EvaluateNormal(ctx.textureMetadataBufferAddr, mat, finalUV, inNormal, inTangent, frontFacing, vec2(0.0), vec2(0.0));

    // 4. Evaluate Metalness & Roughness
    vec2 metalRough = EvaluateMetallicRoughness(ctx.textureMetadataBufferAddr, mat, finalUV, vec2(0.0), vec2(0.0));
    float finalMetalness = metalRough.x;
    float finalRoughness = clamp(metalRough.y, 0.04, 1.0);

    // 5. Evaluate Emissive
    vec3 finalEmissive = EvaluateEmissive(ctx.textureMetadataBufferAddr, mat, finalUV, vec2(0.0), vec2(0.0));

    // 6. Evaluate Ambient Occlusion
    float finalAo = EvaluateAO(ctx.textureMetadataBufferAddr, mat, finalUV, vec2(0.0), vec2(0.0));

    // 7. Write Standard Outputs
    outColorMetallic   = vec4(albedoAlpha.rgb, finalMetalness);
    outNormalRoughness = vec4(finalNormal, finalRoughness);
    outEmissiveAo      = vec4(finalEmissive, finalAo);
    outEntityId        = entityId;
    outVisibility      = uvec2(drawDescriptorIdx, finalPayload);
}