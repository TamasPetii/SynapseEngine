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

#include "AnimationColliderProcessor.h"
#include "Engine/ServiceLocator.h"
#include <algorithm>
#include <limits>
#include <unordered_map>

#include <meshoptimizer.h>
#include <chrono>
#include <taskflow/taskflow.hpp>
#include <taskflow/algorithm/for_each.hpp>

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/norm.hpp>
#include <glm/gtx/transform.hpp>
#include <glm/gtx/quaternion.hpp>

namespace Syn
{
    constexpr uint32_t MAX_LODS = 4;

    namespace
    {
        struct SharedRange
        {
            uint32_t meshIndex = 0;
            uint32_t vertexOffset = 0;
            uint32_t vertexCount = 0;
        };

        void BuildSharedRanges(const CpuModelData& model, std::vector<SharedRange>& ranges, std::vector<uint32_t>& rangeOfMesh)
        {
            std::unordered_map<uint32_t, uint32_t> rangeByVertexOffset;
            rangeOfMesh.resize(model.globalMeshCount);

            for (uint32_t m = 0; m < model.globalMeshCount; ++m)
            {
                const auto& meshDesc = model.meshDescriptors[m * MAX_LODS];
                auto [it, inserted] = rangeByVertexOffset.try_emplace(meshDesc.vertexOffset, static_cast<uint32_t>(ranges.size()));
                rangeOfMesh[m] = it->second;

                if (inserted)
                    ranges.push_back({ m, meshDesc.vertexOffset, meshDesc.vertexCount });
            }
        }

        glm::vec3 SkinPosition(const VertexSkinData& skin, const glm::vec3& position, const std::vector<TransformNode>& bones)
        {
            glm::mat4 skinMat(0.0f);
            float totalWeight = 0.0f;

            for (int i = 0; i < 4; ++i)
            {
                const uint32_t boneIdx = skin.boneIndices[i];
                const float weight = skin.boneWeights[i];

                if (boneIdx < bones.size() && weight > 0.0f)
                {
                    skinMat += bones[boneIdx].globalTransform * weight;
                    totalWeight += weight;
                }
            }

            if (totalWeight <= 0.0f)
                return position;

            return glm::vec3(skinMat * glm::vec4(position, 1.0f));
        }
    }

    void AnimationColliderProcessor::Process(CookedAnimation& inOutAnimation, const CpuModelData& baseModel)
    {
        tf::Taskflow taskflow;

        for (uint32_t frameIndex = 0; frameIndex < inOutAnimation.frameCount; ++frameIndex)
        {
            taskflow.emplace([&, frameIndex](tf::Subflow& subflow) {
                ComputeFrameColliders(frameIndex, inOutAnimation, baseModel, subflow);
                });
        }

        ServiceLocator::Get<tf::Executor>()->run(taskflow).wait();

        ComputeGlobalAnimationCollider(inOutAnimation);
    }

    void AnimationColliderProcessor::ComputeGlobalAnimationCollider(CookedAnimation& anim)
    {
        glm::vec3 animMin(std::numeric_limits<float>::max());
        glm::vec3 animMax(std::numeric_limits<float>::lowest());

        for (uint32_t f = 0; f < anim.frameCount; ++f)
        {
            const auto& frameCollider = anim.frames[f].globalCollider;
            animMin = glm::min(animMin, frameCollider.aabb.min);
            animMax = glm::max(animMax, frameCollider.aabb.max);
        }

        anim.globalFrameCollider.aabb.min = animMin;
        anim.globalFrameCollider.aabb.max = animMax;
        anim.globalFrameCollider.sphere.center = (animMin + animMax) * 0.5f;

        float maxRadius = 0.0f;
        for (uint32_t f = 0; f < anim.frameCount; ++f)
        {
            const auto& frameCollider = anim.frames[f].globalCollider;

            float dist = glm::length(frameCollider.sphere.center - anim.globalFrameCollider.sphere.center);
            float requiredRadius = dist + frameCollider.sphere.radius;

            if (requiredRadius > maxRadius)
                maxRadius = requiredRadius;
        }

        anim.globalFrameCollider.sphere.radius = maxRadius;
    }

    void AnimationColliderProcessor::ComputeFrameColliders(uint32_t frameIndex, CookedAnimation& anim, const CpuModelData& model, tf::Subflow& subflow)
    {
        CookedAnimationFrame& currentFrame = anim.frames[frameIndex];
        currentFrame.meshes.resize(model.globalMeshCount);

        std::vector<SharedRange> ranges;
        std::vector<uint32_t> rangeOfMesh;
        BuildSharedRanges(model, ranges, rangeOfMesh);

        std::vector<glm::vec3> deformedPositions(model.vertices.size());

        tf::GuidedPartitioner partitioner(1);

        subflow.for_each_index(size_t(0), ranges.size(), size_t(1),
            [&](size_t r) {
                const SharedRange& range = ranges[r];
                const uint32_t m = range.meshIndex;
                const auto& skinVertices = anim.meshSkins[m].vertices;
                const uint32_t vertexCount = std::min<uint32_t>(range.vertexCount, static_cast<uint32_t>(skinVertices.size()));

                CookedAnimationFrameMesh& frameMesh = currentFrame.meshes[m];

                glm::vec3 mMin(std::numeric_limits<float>::max());
                glm::vec3 mMax(std::numeric_limits<float>::lowest());

                for (uint32_t v = 0; v < vertexCount; ++v)
                {
                    const uint32_t vertexIndex = range.vertexOffset + v;
                    const glm::vec3 animPos = SkinPosition(skinVertices[v], model.vertices[vertexIndex], currentFrame.bakedNodeTransforms);
                    deformedPositions[vertexIndex] = animPos;

                    mMin = glm::min(mMin, animPos);
                    mMax = glm::max(mMax, animPos);
                }

                frameMesh.collider.aabb.min = mMin;
                frameMesh.collider.aabb.max = mMax;
                frameMesh.collider.sphere.center = (mMin + mMax) * 0.5f;

                float maxRadiusSq = 0.0f;
                for (uint32_t v = 0; v < vertexCount; ++v) {
                    maxRadiusSq = std::max(maxRadiusSq, glm::length2(deformedPositions[range.vertexOffset + v] - frameMesh.collider.sphere.center));
                }
                frameMesh.collider.sphere.radius = std::sqrt(maxRadiusSq);

                frameMesh.lods.resize(MAX_LODS);

                for (uint32_t l = 0; l < MAX_LODS; ++l)
                {
                    const uint32_t lodDescIndex = m * MAX_LODS + l;
                    if (lodDescIndex >= model.meshletDrawDescriptors.size())
                        continue;

                    const auto& drawDesc = model.meshletDrawDescriptors[lodDescIndex];
                    CookedAnimationFrameLod& frameLod = frameMesh.lods[l];

                    // Missing LODs repeat the last valid LOD's meshlet range.
                    if (l > 0 && drawDesc.meshletOffset == model.meshletDrawDescriptors[lodDescIndex - 1].meshletOffset) {
                        frameLod = frameMesh.lods[l - 1];
                        continue;
                    }

                    frameLod.meshlets.resize(drawDesc.meshletCount);

                    for (uint32_t ml = 0; ml < drawDesc.meshletCount; ++ml)
                    {
                        const uint32_t globalMeshletIdx = drawDesc.meshletOffset + ml;
                        const auto& meshletDesc = model.meshletDescriptors[globalMeshletIdx];
                        CookedAnimationFrameMeshlet& frameMeshlet = frameLod.meshlets[ml];

                        const uint32_t* mVertices = &model.meshletVertexIndices[meshletDesc.vertexIndicesOffset];
                        const uint8_t* mTriangles = &model.meshletTriangleIndices[meshletDesc.triangleIndicesOffset];

                        meshopt_Bounds bounds = meshopt_computeMeshletBounds(
                            mVertices,
                            mTriangles,
                            meshletDesc.triangleCount,
                            &deformedPositions[0].x,
                            deformedPositions.size(),
                            sizeof(glm::vec3)
                        );

                        frameMeshlet.collider.sphere.center = glm::vec3(bounds.center[0], bounds.center[1], bounds.center[2]);
                        frameMeshlet.collider.sphere.radius = bounds.radius;
                        frameMeshlet.collider.cone.apex = glm::vec3(bounds.cone_apex[0], bounds.cone_apex[1], bounds.cone_apex[2]);
                        frameMeshlet.collider.cone.axis = glm::vec3(bounds.cone_axis[0], bounds.cone_axis[1], bounds.cone_axis[2]);
                        frameMeshlet.collider.cone.cutoff = bounds.cone_cutoff;

                        glm::vec3 mlMin(std::numeric_limits<float>::max());
                        glm::vec3 mlMax(std::numeric_limits<float>::lowest());

                        for (uint32_t i = 0; i < meshletDesc.vertexCount; ++i) {
                            mlMin = glm::min(mlMin, deformedPositions[mVertices[i]]);
                            mlMax = glm::max(mlMax, deformedPositions[mVertices[i]]);
                        }

                        frameMeshlet.collider.aabb.min = mlMin;
                        frameMeshlet.collider.aabb.max = mlMax;
                    }
                }
            },
            partitioner
        );

        subflow.join();

        for (uint32_t m = 0; m < model.globalMeshCount; ++m) {
            const uint32_t sourceMesh = ranges[rangeOfMesh[m]].meshIndex;
            if (sourceMesh != m)
                currentFrame.meshes[m] = currentFrame.meshes[sourceMesh];
        }

        glm::vec3 globalMin(std::numeric_limits<float>::max());
        glm::vec3 globalMax(std::numeric_limits<float>::lowest());

        for (const auto& range : ranges) {
            const auto& collider = currentFrame.meshes[range.meshIndex].collider;
            globalMin = glm::min(globalMin, collider.aabb.min);
            globalMax = glm::max(globalMax, collider.aabb.max);
        }

        currentFrame.globalCollider.aabb.min = globalMin;
        currentFrame.globalCollider.aabb.max = globalMax;
        currentFrame.globalCollider.sphere.center = (globalMin + globalMax) * 0.5f;

        float globalMaxRadius = 0.0f;
        for (const auto& range : ranges) {
            const auto& collider = currentFrame.meshes[range.meshIndex].collider;
            float dist = glm::length(collider.sphere.center - currentFrame.globalCollider.sphere.center);
            globalMaxRadius = std::max(globalMaxRadius, dist + collider.sphere.radius);
        }

        currentFrame.globalCollider.sphere.radius = globalMaxRadius;
    }
}
