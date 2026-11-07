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

#include "TydraHierarchyBuilder.h"
#include "TydraMaterialConverter.h"
#include "TydraToRawConverter.h"
#include "Engine/Logger/SynLog.h"

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtc/matrix_transform.hpp>

#include <cmath>
#include <queue>
#include <utility>

namespace Syn
{
    namespace
    {
        template<typename T>
        std::string DisplayName(const T& src, const std::string& fallback)
        {
            if (!src.display_name.empty()) return src.display_name;
            if (!src.prim_name.empty()) return src.prim_name;
            return fallback;
        }

        // USD stores row-vector matrices, glm column-vector column-major: the memory layout is identical.
        glm::mat4 ToGlm(const lightusd::value::matrix4d& mat)
        {
            glm::mat4 result(1.0f);
            for (int col = 0; col < 4; ++col) {
                for (int row = 0; row < 4; ++row) {
                    result[col][row] = static_cast<float>(mat.m[col][row]);
                }
            }
            return result;
        }

        glm::mat4 BuildStageBasis(const lightusd::tydra::RenderScene& scene)
        {
            const float metersPerUnit = scene.meta.metersPerUnit > 0.0 ? static_cast<float>(scene.meta.metersPerUnit) : 1.0f;

            glm::mat4 basis = glm::scale(glm::mat4(1.0f), glm::vec3(metersPerUnit));
            if (scene.meta.upAxis == "Z") {
                basis = glm::rotate(glm::mat4(1.0f), glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f)) * basis;
            }
            else if (scene.meta.upAxis == "X") {
                basis = glm::rotate(glm::mat4(1.0f), glm::radians(90.0f), glm::vec3(0.0f, 0.0f, 1.0f)) * basis;
            }
            return basis;
        }

        // Tiny threshold on purpose: centimetre scenes scaled by 0.01 have det ~1e-6.
        bool TryInverse(const glm::mat4& mat, glm::mat4& outInverse)
        {
            const float det = glm::determinant(mat);
            if (!std::isfinite(det) || std::abs(det) <= 1.0e-12f) {
                return false;
            }
            outInverse = glm::inverse(mat);
            return true;
        }
    }

    TydraHierarchyBuilder::TydraHierarchyBuilder(const lightusd::tydra::RenderScene& scene, const TydraMeshConverter::MeshRemap& meshRemap,
        TydraMaterialConverter& materials, RawModel& model)
        : m_scene(scene)
        , m_meshRemap(meshRemap)
        , m_materials(materials)
        , m_model(model)
    {
    }

    bool TydraHierarchyBuilder::Build()
    {
        m_stageBasis = BuildStageBasis(m_scene);
        m_consumedInstances.assign(m_scene.instances.size(), false);
        m_pathToNode.reserve(1024);
        return BuildNodeTree() && AppendOrphanInstances();
    }

    bool TydraHierarchyBuilder::BuildNodeTree()
    {
        struct QueueEntry
        {
            const lightusd::tydra::Node* node;
            uint32_t parentNodeIndex;
        };

        std::queue<QueueEntry> queue;
        for (const auto& root : m_scene.nodes) {
            queue.push(QueueEntry{ &root, RawInvalidIndex });
        }

        std::vector<uint32_t> nodeMeshes;
        while (!queue.empty()) {
            const QueueEntry entry = queue.front();
            queue.pop();
            const auto& src = *entry.node;

            uint32_t nodeIndex = RawInvalidIndex;
            if (!AppendTransformNode(m_stageBasis * ToGlm(src.global_matrix), entry.parentNodeIndex, nodeIndex)) {
                return false;
            }
            if (!src.abs_path.empty()) {
                m_pathToNode[src.abs_path] = nodeIndex;
            }

            nodeMeshes.clear();
            if (src.is_instance && IsValidIndex(src.instance_id, m_scene.instances)) {
                const size_t instanceIndex = static_cast<size_t>(src.instance_id);
                m_consumedInstances[instanceIndex] = true;
                if (!ResolveInstanceMeshes(m_scene.instances[instanceIndex], nodeMeshes)) {
                    return false;
                }
            }
            else if (src.nodeType == lightusd::tydra::NodeType::Mesh && IsValidIndex(src.id, m_meshRemap)) {
                nodeMeshes = m_meshRemap[static_cast<size_t>(src.id)];
            }

            AppendMeshDescriptors(DisplayName(src, "Node_" + std::to_string(nodeIndex)), nodeMeshes, nodeIndex, entry.parentNodeIndex);

            for (const auto& child : src.children) {
                queue.push(QueueEntry{ &child, nodeIndex });
            }
        }
        return true;
    }

    // Instances that Tydra lists without a node in the tree.
    bool TydraHierarchyBuilder::AppendOrphanInstances()
    {
        std::vector<uint32_t> instanceMeshes;
        for (size_t i = 0; i < m_scene.instances.size(); ++i) {
            const auto& instance = m_scene.instances[i];
            if (m_consumedInstances[i] || !instance.visible) {
                continue;
            }

            const uint32_t parentNodeIndex = FindNearestParentNode(instance.abs_path);
            uint32_t nodeIndex = RawInvalidIndex;
            if (!AppendTransformNode(m_stageBasis * ToGlm(instance.global_matrix), parentNodeIndex, nodeIndex)) {
                return false;
            }
            if (!instance.abs_path.empty()) {
                m_pathToNode[instance.abs_path] = nodeIndex;
            }
            if (!ResolveInstanceMeshes(instance, instanceMeshes)) {
                return false;
            }

            AppendMeshDescriptors(DisplayName(instance, "Instance_" + std::to_string(nodeIndex)), instanceMeshes, nodeIndex, parentNodeIndex);
        }
        return true;
    }

    bool TydraHierarchyBuilder::AppendTransformNode(const glm::mat4& globalTransform, uint32_t parentNodeIndex, uint32_t& outNodeIndex)
    {
        if (!CanAllocateRawIndex(m_model.nodeTransforms.size(), "node")) {
            return false;
        }

        TransformNode node{};
        node.globalTransform = globalTransform;

        glm::mat4 globalInverse(1.0f);
        if (TryInverse(globalTransform, globalInverse)) {
            node.globalTransformIT = glm::transpose(globalInverse);
        }
        else {
            Warning("LightUSD: singular global transform, using identity inverse-transpose.");
            node.globalTransformIT = glm::mat4(1.0f);
        }

        node.localTransform = globalTransform;
        if (parentNodeIndex != RawInvalidIndex && parentNodeIndex < m_model.nodeTransforms.size()) {
            glm::mat4 parentInverse(1.0f);
            if (TryInverse(m_model.nodeTransforms[parentNodeIndex].globalTransform, parentInverse)) {
                node.localTransform = parentInverse * globalTransform;
            }
        }

        outNodeIndex = static_cast<uint32_t>(m_model.nodeTransforms.size());
        m_model.nodeTransforms.push_back(node);
        return true;
    }

    void TydraHierarchyBuilder::AppendMeshDescriptors(const std::string& name, const std::vector<uint32_t>& meshIndices, uint32_t nodeIndex, uint32_t parentNodeIndex)
    {
        if (meshIndices.empty()) {
            m_model.meshNodeDescriptors.push_back(MeshInstanceDescriptor{
                .name = name,
                .meshIndex = RawInvalidIndex,
                .nodeIndex = nodeIndex,
                .parentNodeIndex = parentNodeIndex,
                .vertexCount = 0,
                .indexCount = 0
                });
            return;
        }

        for (size_t i = 0; i < meshIndices.size(); ++i) {
            const RawMesh& mesh = m_model.meshes[meshIndices[i]];
            m_model.meshNodeDescriptors.push_back(MeshInstanceDescriptor{
                .name = meshIndices.size() > 1 ? (name + "_" + std::to_string(i)) : name,
                .meshIndex = meshIndices[i],
                .nodeIndex = nodeIndex,
                .parentNodeIndex = parentNodeIndex,
                .vertexCount = static_cast<uint32_t>(mesh.vertices.size()),
                .indexCount = static_cast<uint32_t>(mesh.indices.size())
                });
        }
    }

    bool TydraHierarchyBuilder::ResolveInstanceMeshes(const lightusd::tydra::RenderInstance& instance, std::vector<uint32_t>& outMeshes)
    {
        outMeshes.clear();
        if (!instance.visible || !IsValidIndex(instance.mesh_id, m_meshRemap)) {
            return true;
        }

        for (uint32_t srcMeshIndex : m_meshRemap[static_cast<size_t>(instance.mesh_id)]) {
            const uint32_t meshMaterial = m_model.meshes[srcMeshIndex].materialIndex;
            const uint32_t targetMaterial = ResolveInstanceMaterial(instance, meshMaterial);

            uint32_t resolved = srcMeshIndex;
            if (targetMaterial != meshMaterial && !GetOrCreateMaterialVariant(srcMeshIndex, targetMaterial, resolved)) {
                return false;
            }
            outMeshes.push_back(resolved);
        }
        return true;
    }

    uint32_t TydraHierarchyBuilder::ResolveInstanceMaterial(const lightusd::tydra::RenderInstance& instance, uint32_t meshMaterial)
    {
        if (m_materials.HasSceneMaterial(instance.material_id)) {
            return m_materials.Resolve(instance.material_id);
        }
        if (!m_materials.IsFallback(meshMaterial) || !(instance.has_display_color || instance.has_display_opacity)) {
            return meshMaterial;
        }

        glm::vec4 color = m_materials.Get(meshMaterial).color;
        if (instance.has_display_color) {
            color = glm::vec4(instance.display_color[0], instance.display_color[1], instance.display_color[2], color.a);
        }
        if (instance.has_display_opacity) {
            color.a = instance.display_opacity;
        }
        return m_materials.GetOrCreateDisplay(color);
    }

    // RawMesh owns its material, so a per-instance material override needs a geometry copy.
    bool TydraHierarchyBuilder::GetOrCreateMaterialVariant(uint32_t srcMeshIndex, uint32_t materialIndex, uint32_t& outMeshIndex)
    {
        const uint64_t key = (static_cast<uint64_t>(srcMeshIndex) << 32) | materialIndex;
        if (auto it = m_materialVariants.find(key); it != m_materialVariants.end()) {
            outMeshIndex = it->second;
            return true;
        }
        if (!CanAllocateRawIndex(m_model.meshes.size(), "mesh variant")) {
            return false;
        }

        RawMesh variant = m_model.meshes[srcMeshIndex];
        variant.materialIndex = materialIndex;
        variant.name += "_matOverride_" + std::to_string(materialIndex);

        outMeshIndex = static_cast<uint32_t>(m_model.meshes.size());
        m_model.meshes.push_back(std::move(variant));
        m_materialVariants.emplace(key, outMeshIndex);
        return true;
    }

    uint32_t TydraHierarchyBuilder::FindNearestParentNode(std::string_view path) const
    {
        while (!path.empty()) {
            const size_t slash = path.find_last_of('/');
            if (slash == std::string_view::npos) {
                break;
            }
            path = (slash == 0) ? std::string_view("/") : path.substr(0, slash);
            if (auto it = m_pathToNode.find(std::string(path)); it != m_pathToNode.end()) {
                return it->second;
            }
            if (path == "/") {
                break;
            }
        }
        return RawInvalidIndex;
    }
}
