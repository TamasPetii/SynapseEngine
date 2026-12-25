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

#ifndef SYN_INCLUDES_UTILS_MATERIAL_MATH_GLSL
#define SYN_INCLUDES_UTILS_MATERIAL_MATH_GLSL

#include "../Common/Texture.glsl"
#include "../Common/Material.glsl"

uint ResolveSampler(uint64_t textureMetadataBufferAddr, uint packedTexData, uint texID) {
    uint sampID = UNPACK_SAMPLER_ID(packedTexData);
    if (sampID == INVALID_SAMPLER_INDEX) {
        uint meta = GET_TEXTURE_METADATA(textureMetadataBufferAddr, texID);
        return UnpackTextureMetadataSampler(meta);
    }
    return sampID;
}

vec4 SampleMaterialTexture2D(uint texID, uint sampID, vec2 uv, vec2 dUVdx, vec2 dUVdy) {
#ifdef SYN_COMPUTE_SHADER
    return SampleTexture2DGrad(texID, sampID, uv, dUVdx, dUVdy);
#else
    return SampleTexture2D(texID, sampID, uv);
#endif
}

vec4 SampleMaterialVideoTexture2D(uint texID, uint sampID, vec2 uv, vec2 dUVdx, vec2 dUVdy) {
#ifdef SYN_COMPUTE_SHADER
    return SampleVideoTexture2DGrad(texID, sampID, uv, dUVdx, dUVdy);
#else
    return SampleVideoTexture2D(texID, sampID, uv);
#endif
}

vec4 EvaluateAlbedoAlpha(uint64_t textureMetadataBufferAddr, const Material mat, vec2 uv, vec2 dUVdx, vec2 dUVdy) {
    vec4 finalColor = mat.color;
    
    if (HAS_ALBEDO_TEX(mat)) {
        uint texID = UNPACK_TEXTURE_ID(mat.albedoTexture);
        uint sampID = ResolveSampler(textureMetadataBufferAddr, mat.albedoTexture, texID);
        finalColor *= SampleMaterialTexture2D(texID, sampID, uv, dUVdx, dUVdy);
    }

    if (HAS_VIDEO_TEX(mat)) {
        uint texID = UNPACK_TEXTURE_ID(mat.videoTexture);
        uint sampID = UNPACK_SAMPLER_ID(mat.videoTexture);
        if (sampID == INVALID_SAMPLER_INDEX) {
            sampID = SAMPLER_LINEAR_CLAMP_EDGE;
        }
        finalColor *= SampleMaterialVideoTexture2D(texID, sampID, uv, dUVdx, dUVdy);
    }

    if (HAS_OPACITY_TEX(mat)) { 
        uint texID = UNPACK_TEXTURE_ID(mat.opacityTexture);
        uint sampID = ResolveSampler(textureMetadataBufferAddr, mat.opacityTexture, texID);
        
        float opacityMask = SampleMaterialTexture2D(texID, sampID, uv, dUVdx, dUVdy).r;
        finalColor.a = opacityMask;
    }

    return finalColor;
}

vec3 EvaluateNormal(uint64_t textureMetadataBufferAddr, Material mat, vec2 uv, vec3 vertexNormal, vec4 vertexTangent, bool isFrontFacing, vec2 dUVdx, vec2 dUVdy) {
    vec3 normal = normalize(vertexNormal);
    
    if (!isFrontFacing) {
        normal = -normal;
    }

    if (!HAS_NORMAL_TEX(mat)) {
        return normal;
    }

    uint texID = UNPACK_TEXTURE_ID(mat.normalTexture);
    uint meta = GET_TEXTURE_METADATA(textureMetadataBufferAddr, texID);
    
    uint defaultSamplerID;
    bool invertNormal;
    UnpackTextureMetadata(meta, defaultSamplerID, invertNormal);

    uint sampID = UNPACK_SAMPLER_ID(mat.normalTexture);
    if (sampID == INVALID_SAMPLER_INDEX) {
        sampID = defaultSamplerID;
    }

    vec3 tangent = normalize(vertexTangent.xyz);
    tangent = normalize(tangent - normal * dot(normal, tangent));

    vec3 bitangent = cross(normal, tangent) * vertexTangent.w;
    mat3 TBN = mat3(tangent, bitangent, normal);

    vec3 tangentSpaceNormal;
    tangentSpaceNormal.xy = SampleMaterialTexture2D(texID, sampID, uv, dUVdx, dUVdy).xy * 2.0 - 1.0;
    tangentSpaceNormal.z = sqrt(max(1.0 - dot(tangentSpaceNormal.xy, tangentSpaceNormal.xy), 0.0));
    tangentSpaceNormal.y *= invertNormal ? -1.0 : 1.0;

    return normalize(TBN * tangentSpaceNormal);
}

vec2 EvaluateMetallicRoughness(uint64_t textureMetadataBufferAddr, Material mat, vec2 uv, vec2 dUVdx, vec2 dUVdy) {
    float metalness = mat.metalness;
    float roughness = mat.roughness;
    
    if (HAS_METALNESS_TEX(mat)) {
        uint texID = UNPACK_TEXTURE_ID(mat.metalnessTexture);
        uint sampID = ResolveSampler(textureMetadataBufferAddr, mat.metalnessTexture, texID);
        metalness *= SampleMaterialTexture2D(texID, sampID, uv, dUVdx, dUVdy).r;
    }

    if (HAS_ROUGHNESS_TEX(mat)) {
        uint texID = UNPACK_TEXTURE_ID(mat.roughnessTexture);
        uint sampID = ResolveSampler(textureMetadataBufferAddr, mat.roughnessTexture, texID);
        roughness *= SampleMaterialTexture2D(texID, sampID, uv, dUVdx, dUVdy).r;
    }

    if (HAS_METALLIC_ROUGHNESS_TEX(mat)) {
        uint texID = UNPACK_TEXTURE_ID(mat.metallicRoughnessTexture);
        uint sampID = ResolveSampler(textureMetadataBufferAddr, mat.metallicRoughnessTexture, texID);
        vec4 mrSample = SampleMaterialTexture2D(texID, sampID, uv, dUVdx, dUVdy);
        roughness *= mrSample.g;
        metalness *= mrSample.b;
    }

    return vec2(metalness, roughness);
}

vec3 EvaluateEmissive(uint64_t textureMetadataBufferAddr, Material mat, vec2 uv, vec2 dUVdx, vec2 dUVdy) {
    vec3 emissive = mat.emissiveColor * mat.emissiveIntensity;
    
    if (HAS_EMISSIVE_TEX(mat)) {
        uint texID = UNPACK_TEXTURE_ID(mat.emissiveTexture);
        uint sampID = ResolveSampler(textureMetadataBufferAddr, mat.emissiveTexture, texID);
        emissive *= SampleMaterialTexture2D(texID, sampID, uv, dUVdx, dUVdy).rgb;
    }
    return emissive;
}

float EvaluateAO(uint64_t textureMetadataBufferAddr, Material mat, vec2 uv, vec2 dUVdx, vec2 dUVdy) {
    float ao = mat.aoStrength;
    
    if (HAS_AO_TEX(mat)) {
        uint texID = UNPACK_TEXTURE_ID(mat.ambientOcclusionTexture);
        uint sampID = ResolveSampler(textureMetadataBufferAddr, mat.ambientOcclusionTexture, texID);
        ao *= SampleMaterialTexture2D(texID, sampID, uv, dUVdx, dUVdy).r;
    }
    return ao;
}

void EvaluateClearcoat(
    uint64_t textureMetadataBufferAddr, 
    Material mat, 
    vec2 uv, 
    vec3 vertexNormal, 
    vec4 vertexTangent, 
    bool isFrontFacing,
    out float outFactor, 
    out float outRoughness, 
    out vec3 outNormal,
    vec2 dUVdx,
    vec2 dUVdy
) {
    outFactor = mat.clearcoatFactor;
    outRoughness = mat.clearcoatRoughness;
    
    if (HAS_CLEARCOAT_TEX(mat)) {
        uint texID = UNPACK_TEXTURE_ID(mat.clearcoatTexture);
        uint sampID = ResolveSampler(textureMetadataBufferAddr, mat.clearcoatTexture, texID);
        outFactor *= SampleMaterialTexture2D(texID, sampID, uv, dUVdx, dUVdy).r;
    }

    if (HAS_CLEARCOAT_ROUGHNESS_TEX(mat)) {
        uint texID = UNPACK_TEXTURE_ID(mat.clearcoatRoughnessTexture);
        uint sampID = ResolveSampler(textureMetadataBufferAddr, mat.clearcoatRoughnessTexture, texID);
        outRoughness *= SampleMaterialTexture2D(texID, sampID, uv, dUVdx, dUVdy).g;
    }

    vec3 geomNormal = normalize(vertexNormal);
    if (!isFrontFacing) geomNormal = -geomNormal;

    if (HAS_CLEARCOAT_NORMAL_TEX(mat)) {
        uint texID = UNPACK_TEXTURE_ID(mat.clearcoatNormalTexture);
        uint sampID = ResolveSampler(textureMetadataBufferAddr, mat.clearcoatNormalTexture, texID);
        
        vec3 tangent = normalize(vertexTangent.xyz);
        tangent = normalize(tangent - geomNormal * dot(geomNormal, tangent));
        vec3 bitangent = cross(geomNormal, tangent) * vertexTangent.w;
        mat3 TBN = mat3(tangent, bitangent, geomNormal);

        vec3 tangentSpaceNormal;
        tangentSpaceNormal.xy = SampleMaterialTexture2D(texID, sampID, uv, dUVdx, dUVdy).xy * 2.0 - 1.0;
        tangentSpaceNormal.z = sqrt(max(1.0 - dot(tangentSpaceNormal.xy, tangentSpaceNormal.xy), 0.0));
        
        outNormal = normalize(TBN * tangentSpaceNormal);
    } else {
        outNormal = geomNormal;
    }
}

void EvaluateSpecular(
    uint64_t textureMetadataBufferAddr, 
    Material mat, 
    vec2 uv, 
    out float outSpecularFactor, 
    out vec3 outSpecularColor,
    vec2 dUVdx,
    vec2 dUVdy
) {
    outSpecularFactor = mat.specularFactor;
    outSpecularColor = mat.specularColor;

    if (HAS_SPECULAR_TEX(mat)) {
        uint texID = UNPACK_TEXTURE_ID(mat.specularTexture);
        uint sampID = ResolveSampler(textureMetadataBufferAddr, mat.specularTexture, texID);
        outSpecularFactor *= SampleMaterialTexture2D(texID, sampID, uv, dUVdx, dUVdy).a; 
    }

    if (HAS_SPECULAR_COLOR_TEX(mat)) {
        uint texID = UNPACK_TEXTURE_ID(mat.specularColorTexture);
        uint sampID = ResolveSampler(textureMetadataBufferAddr, mat.specularColorTexture, texID);
        outSpecularColor *= SampleMaterialTexture2D(texID, sampID, uv, dUVdx, dUVdy).rgb;
    }
}

#endif
