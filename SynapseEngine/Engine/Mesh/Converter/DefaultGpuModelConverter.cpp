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

#include "DefaultGpuModelConverter.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <unordered_map>
#include <vector>
#include "Engine/Mesh/Utils/MeshUtils.h"
#include "Engine/Material/MaterialNames.h"

namespace Syn
{
    constexpr uint32_t MAX_LODS = 4;

    namespace
    {
        struct SharedGeometry
        {
            std::array<GpuMeshDescriptor, MAX_LODS> meshDescriptors{};
            std::array<std::vector<GpuMeshletDescriptor>, MAX_LODS> meshlets;
        };

        template<typename TCookedMesh>
        SharedGeometry AppendSharedGeometry(const TCookedMesh& cookedMesh, GpuBatchedModel& result)
        {
            SharedGeometry geometry;
            const uint32_t vertexOffset = static_cast<uint32_t>(result.vertexData.vertexPositions.size());

            for (const auto& v : cookedMesh.vertices)
            {
                GpuVertexPosition pos;
                pos.position = v.position;
                result.vertexData.vertexPositions.push_back(pos);

                GpuVertexAttributes attr;
                attr.normal = v.normal;
                attr.tangent = v.tangent;
                attr.uv_x = v.uv.x;
                attr.uv_y = v.uv.y;
                result.vertexData.vertexAttributes.push_back(attr);
            }

            GpuMeshDescriptor lastValidMeshDesc{};
            for (uint32_t lodLevel = 0; lodLevel < MAX_LODS; ++lodLevel)
            {
                if (lodLevel < cookedMesh.lods.size())
                {
                    const auto& lodData = cookedMesh.lods[lodLevel];

                    GpuMeshDescriptor meshDesc{};
                    meshDesc.vertexOffset = vertexOffset;
                    meshDesc.vertexCount = static_cast<uint32_t>(cookedMesh.vertices.size());
                    meshDesc.indexOffset = static_cast<uint32_t>(result.indexedData.indices.size());
                    meshDesc.indexCount = static_cast<uint32_t>(lodData.indices.size());
                    meshDesc.materialIndex = cookedMesh.materialIndex;
                    lastValidMeshDesc = meshDesc;

                    for (uint32_t idx : lodData.indices) {
                        result.indexedData.indices.push_back(idx + vertexOffset);
                    }

                    auto& meshlets = geometry.meshlets[lodLevel];
                    meshlets.reserve(lodData.meshlets.size());
                    for (const auto& cookedMeshlet : lodData.meshlets)
                    {
                        GpuMeshletDescriptor meshletDesc{};
                        meshletDesc.vertexIndicesOffset = static_cast<uint32_t>(result.meshletData.vertexIndices.size());
                        meshletDesc.vertexCount = static_cast<uint8_t>(cookedMeshlet.vertexCount);
                        meshletDesc.triangleIndicesOffset = static_cast<uint32_t>(result.meshletData.triangleIndices.size());
                        meshletDesc.triangleCount = static_cast<uint8_t>(cookedMeshlet.triangleCount);
                        meshlets.push_back(meshletDesc);

                        for (uint32_t i = 0; i < cookedMeshlet.vertexCount; ++i) {
                            result.meshletData.vertexIndices.push_back(lodData.meshletVertexIndices[cookedMeshlet.vertexOffset + i] + vertexOffset);
                        }
                        for (uint32_t i = 0; i < cookedMeshlet.triangleCount * 3u; ++i) {
                            result.meshletData.triangleIndices.push_back(lodData.meshletTriangleIndices[cookedMeshlet.triangleOffset + i]);
                        }
                    }
                }
                geometry.meshDescriptors[lodLevel] = lastValidMeshDesc;
            }
            return geometry;
        }
    }

    GpuBatchedModel DefaultGpuModelConverter::Convert(const CookedModel& cookedModel) const
    {
        GpuBatchedModel result;
        result.globalCollider.center = cookedModel.globalCollider.sphere.center;
        result.globalCollider.radius = cookedModel.globalCollider.sphere.radius;
        result.globalCollider.aabbMin = cookedModel.globalCollider.aabb.min;
        result.globalCollider.aabbMax = cookedModel.globalCollider.aabb.max;
        result.materials = cookedModel.materials;

        if (result.materials.empty()) {
            MaterialInfo defaultRef{};
            defaultRef.name = MaterialNames::EngineDefault;
            result.materials.push_back(defaultRef);
        }

        const uint32_t globalNodeOffset = static_cast<uint32_t>(result.nodeTransforms.size());

        for (const auto& node : cookedModel.nodeTransforms) {
            GpuNodeTransform gpuNode{};
            gpuNode.transform = node.globalTransform;
            gpuNode.transformIT = node.globalTransformIT;
            result.nodeTransforms.push_back(gpuNode);
        }

        if (result.indexedData.lodDescriptors.empty()) {
            for (uint32_t i = 0; i < MAX_LODS; ++i) {
                GpuMeshLodDescriptor desc{};
                result.indexedData.lodDescriptors.push_back(desc);
            }
        }

        // Vertices, indices and meshlet index data are shared per cooked mesh.
        std::unordered_map<uint32_t, SharedGeometry> geometryCache;
        uint64_t drawnVertexCount = 0;
        uint64_t drawnIndexCount = 0;

        for (const auto& instanceDesc : cookedModel.meshNodeDescriptors)
        {
            if (instanceDesc.meshIndex == UINT32_MAX) {
                continue;
            }

            const auto& cookedMesh = cookedModel.meshes[instanceDesc.meshIndex];
            const glm::mat4& nodeTransform = cookedModel.nodeTransforms[instanceDesc.nodeIndex].globalTransform;
            const glm::mat4& nodeTransformIT = cookedModel.nodeTransforms[instanceDesc.nodeIndex].globalTransformIT;

            auto [cacheIt, inserted] = geometryCache.try_emplace(instanceDesc.meshIndex);
            if (inserted) {
                cacheIt->second = AppendSharedGeometry(cookedMesh, result);
            }
            const SharedGeometry& geometry = cacheIt->second;
            drawnVertexCount += cookedMesh.vertices.size();

            GpuMeshCollider localMeshCollider{};
            localMeshCollider.center = cookedMesh.collider.sphere.center;
            localMeshCollider.radius = cookedMesh.collider.sphere.radius;
            localMeshCollider.aabbMin = cookedMesh.collider.aabb.min;
            localMeshCollider.aabbMax = cookedMesh.collider.aabb.max;
            result.indexedData.meshColliders.push_back(MeshUtils::TransformCollider(localMeshCollider, nodeTransform));

            GpuMeshletDrawDescriptor lastValidMeshletDrawDesc{};
            for (uint32_t lodLevel = 0; lodLevel < MAX_LODS; ++lodLevel)
            {
                result.indexedData.meshDescriptors.push_back(geometry.meshDescriptors[lodLevel]);

                if (lodLevel < cookedMesh.lods.size())
                {
                    const auto& lodData = cookedMesh.lods[lodLevel];
                    drawnIndexCount += lodData.indices.size();
                    if (lodLevel == 0) {
                        result.globalLod0IndexCount += static_cast<uint32_t>(lodData.indices.size());
                    }

                    GpuMeshletDrawDescriptor meshletDrawDesc{};
                    meshletDrawDesc.meshletOffset = static_cast<uint32_t>(result.meshletData.meshletDescriptors.size());
                    meshletDrawDesc.meshletCount = static_cast<uint32_t>(lodData.meshlets.size());
                    meshletDrawDesc.materialIndex = cookedMesh.materialIndex;
                    lastValidMeshletDrawDesc = meshletDrawDesc;

                    // Meshlet colliders are stored in model space, so descriptor + collider stay per node.
                    const auto& sharedMeshlets = geometry.meshlets[lodLevel];
                    for (size_t i = 0; i < lodData.meshlets.size(); ++i)
                    {
                        const auto& cookedMeshlet = lodData.meshlets[i];
                        result.meshletData.meshletDescriptors.push_back(sharedMeshlets[i]);

                        GpuMeshletCollider colliderDesc{};
                        colliderDesc.center = cookedMeshlet.collider.sphere.center;
                        colliderDesc.radius = cookedMeshlet.collider.sphere.radius;
                        colliderDesc.aabbMax = cookedMeshlet.collider.aabb.max;
                        colliderDesc.aabbMin = cookedMeshlet.collider.aabb.min;
                        colliderDesc.axis = cookedMeshlet.collider.cone.axis;
                        colliderDesc.cutoff = cookedMeshlet.collider.cone.cutoff;
                        colliderDesc.apex = cookedMeshlet.collider.cone.apex;
                        result.meshletData.meshletColliders.push_back(MeshUtils::TransformCollider(colliderDesc, nodeTransform, nodeTransformIT));
                    }
                }
                result.meshletData.drawDescriptors.push_back(lastValidMeshletDrawDesc);
            }

            for (uint32_t i = 0; i < MAX_LODS; ++i) {
                result.indexedData.lodDescriptors[i].meshCount++;
                result.indexedData.lodDescriptors[i].indexCount = static_cast<uint32_t>(drawnIndexCount);
            }

            result.meshNodeIndices.push_back(globalNodeOffset + instanceDesc.nodeIndex);
        }

        auto saturate = [](uint64_t v) { return static_cast<uint32_t>(std::min<uint64_t>(v, UINT32_MAX)); };
        result.globalVertexCount = saturate(drawnVertexCount);
        result.globalIndexCount = saturate(drawnIndexCount);
        result.globalAverageLodIndexCount = saturate(drawnIndexCount / MAX_LODS);
        result.globalMeshCount = static_cast<uint32_t>(result.indexedData.meshDescriptors.size() / MAX_LODS);
        result.meshNodeDescriptors = cookedModel.meshNodeDescriptors;

        return result;
    }
}
