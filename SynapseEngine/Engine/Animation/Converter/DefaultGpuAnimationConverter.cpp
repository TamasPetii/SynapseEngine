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

#include "DefaultGpuAnimationConverter.h"
#include <algorithm>

namespace Syn
{
    constexpr uint32_t MAX_LODS = 4;

    namespace
    {
        GpuMeshCollider ToGpuCollider(const CookedMeshCollisionData& collider)
        {
            GpuMeshCollider result{};
            result.center = collider.sphere.center;
            result.radius = collider.sphere.radius;
            result.aabbMin = collider.aabb.min;
            result.aabbMax = collider.aabb.max;
            return result;
        }

        GpuMeshletCollider ToGpuCollider(const CookedMeshletCollisionData& collider)
        {
            GpuMeshletCollider result{};
            result.center = collider.sphere.center;
            result.radius = collider.sphere.radius;
            result.aabbMin = collider.aabb.min;
            result.aabbMax = collider.aabb.max;
            result.apex = collider.cone.apex;
            result.axis = collider.cone.axis;
            result.cutoff = collider.cone.cutoff;
            return result;
        }
    }

    GpuBatchedAnimation DefaultGpuAnimationConverter::Convert(const CookedAnimation& cookedAnimation, const CpuModelData& baseModel) const
    {
        GpuBatchedAnimation result;

        result.descriptor.frameCount = cookedAnimation.frameCount;
        result.descriptor.nodeCount = cookedAnimation.nodeCount;
        result.descriptor.durationInSeconds = cookedAnimation.durationInSeconds;
        result.descriptor.sampleRate = cookedAnimation.sampleRate;

        result.globalCollider = ToGpuCollider(cookedAnimation.globalFrameCollider);

        result.tracks = cookedAnimation.tracks;
        result.nodes = cookedAnimation.nodes;

        const uint32_t gpuMeshCount = baseModel.globalMeshCount;
        const uint32_t meshletCount = static_cast<uint32_t>(baseModel.meshletDescriptors.size());

        result.vertexSkinData.assign(baseModel.vertices.size(), VertexSkinData{});
        for (uint32_t m = 0; m < gpuMeshCount && m < cookedAnimation.meshSkins.size(); ++m)
        {
            const auto& meshDesc = baseModel.meshDescriptors[m * MAX_LODS];
            const auto& skinVertices = cookedAnimation.meshSkins[m].vertices;
            const size_t count = std::min<size_t>(meshDesc.vertexCount, skinVertices.size());
            std::copy_n(skinVertices.begin(), count, result.vertexSkinData.begin() + meshDesc.vertexOffset);
        }

        result.nodeTransforms.reserve(static_cast<size_t>(cookedAnimation.frameCount) * cookedAnimation.nodeCount);
        result.frameGlobalColliders.reserve(cookedAnimation.frameCount);
        result.frameMeshColliders.reserve(static_cast<size_t>(cookedAnimation.frameCount) * gpuMeshCount);
        result.frameMeshletColliders.reserve(static_cast<size_t>(cookedAnimation.frameCount) * meshletCount);

        for (uint32_t f = 0; f < cookedAnimation.frameCount; ++f)
        {
            const CookedAnimationFrame& cookedFrame = cookedAnimation.frames[f];

            for (const auto& transform : cookedFrame.bakedNodeTransforms)
            {
                GpuNodeTransform gpuNode{};
                gpuNode.transform = transform.globalTransform;
                gpuNode.transformIT = transform.globalTransformIT;
                result.nodeTransforms.push_back(gpuNode);
            }

            result.frameGlobalColliders.push_back(ToGpuCollider(cookedFrame.globalCollider));

            for (uint32_t m = 0; m < gpuMeshCount; ++m) {
                result.frameMeshColliders.push_back(ToGpuCollider(cookedFrame.meshes[m].collider));
            }

            const size_t frameMeshletBase = result.frameMeshletColliders.size();
            result.frameMeshletColliders.resize(frameMeshletBase + meshletCount);

            for (uint32_t m = 0; m < gpuMeshCount; ++m)
            {
                const CookedAnimationFrameMesh& animMesh = cookedFrame.meshes[m];

                for (uint32_t lodLevel = 0; lodLevel < MAX_LODS && lodLevel < animMesh.lods.size(); ++lodLevel)
                {
                    const uint32_t lodDescIndex = m * MAX_LODS + lodLevel;
                    if (lodDescIndex >= baseModel.meshletDrawDescriptors.size())
                        break;

                    const uint32_t meshletOffset = baseModel.meshletDrawDescriptors[lodDescIndex].meshletOffset;
                    const auto& meshlets = animMesh.lods[lodLevel].meshlets;

                    for (uint32_t ml = 0; ml < meshlets.size() && meshletOffset + ml < meshletCount; ++ml) {
                        result.frameMeshletColliders[frameMeshletBase + meshletOffset + ml] = ToGpuCollider(meshlets[ml].collider);
                    }
                }
            }
        }

        result.descriptor.globalVertexCount = static_cast<uint32_t>(result.vertexSkinData.size());
        result.descriptor.globalMeshCount = gpuMeshCount;
        result.descriptor.globalMeshletCount = meshletCount;

        return result;
    }
}
