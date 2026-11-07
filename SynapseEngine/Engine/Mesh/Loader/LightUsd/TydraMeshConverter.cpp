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

#include "TydraMeshConverter.h"
#include "TydraMaterialConverter.h"
#include "TydraToRawConverter.h"
#include "Engine/Logger/SynLog.h"

#include <taskflow/taskflow.hpp>
#include <taskflow/algorithm/for_each.hpp>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>
#include <utility>

namespace Syn
{
    namespace
    {
        using TydraMesh = lightusd::tydra::RenderMesh;
        using TydraVertexAttribute = lightusd::tydra::VertexAttribute;
        using AttributeFormat = lightusd::tydra::VertexAttributeFormat;

        constexpr size_t MaxSkipWarnings = 16;
        constexpr float Epsilon = 1.0e-6f;

        bool IsUsable(const TydraVertexAttribute& attr, size_t pointCount, AttributeFormat format)
        {
            return !attr.empty() && attr.vertex_count() == pointCount && attr.format == format && attr.elementSize == 1;
        }

        const TydraVertexAttribute* PrimaryTexcoords(const TydraMesh& mesh)
        {
            if (auto it = mesh.texcoords.find(0); it != mesh.texcoords.end()) {
                return &it->second;
            }
            if (mesh.texcoords.empty()) {
                return nullptr;
            }
            return &std::min_element(mesh.texcoords.begin(), mesh.texcoords.end(),
                [](const auto& a, const auto& b) { return a.first < b.first; })->second;
        }

        template<typename T>
        void HashBytes(uint64_t& h, const std::vector<T>& v)
        {
            const auto* p = reinterpret_cast<const uint8_t*>(v.data());
            const size_t size = v.size() * sizeof(T);
            size_t i = 0;
            for (; i + 8 <= size; i += 8) {
                uint64_t word;
                std::memcpy(&word, p + i, 8);
                h = (h ^ word) * 0x100000001b3ULL;
                h ^= h >> 29;
            }
            for (; i < size; ++i) {
                h = (h ^ p[i]) * 0x100000001b3ULL;
            }
            h = (h ^ size) * 0x100000001b3ULL;
        }

        const std::vector<uint8_t>& UvBytes(const TydraMesh& mesh)
        {
            static const std::vector<uint8_t> empty;
            const TydraVertexAttribute* uvs = PrimaryTexcoords(mesh);
            return uvs ? uvs->data : empty;
        }

        // Everything BuildRawMesh reads, except the materials (compared separately).
        uint64_t HashGeometry(const TydraMesh& mesh, const std::vector<uint32_t>& faceMaterials)
        {
            uint64_t h = 0xcbf29ce484222325ULL ^ (mesh.is_rightHanded ? 1u : 2u) ^ (mesh.doubleSided ? 4u : 8u);
            HashBytes(h, mesh.points);
            HashBytes(h, mesh.faceVertexIndices());
            HashBytes(h, mesh.normals.data);
            HashBytes(h, mesh.tangents.data);
            HashBytes(h, UvBytes(mesh));
            HashBytes(h, faceMaterials);
            return h;
        }

        bool SameGeometry(const TydraMesh& a, const TydraMesh& b)
        {
            return a.is_rightHanded == b.is_rightHanded && a.doubleSided == b.doubleSided
                && a.points == b.points && a.faceVertexIndices() == b.faceVertexIndices()
                && a.normals.data == b.normals.data && a.normals.format == b.normals.format
                && a.tangents.data == b.tangents.data && a.tangents.format == b.tangents.format
                && UvBytes(a) == UvBytes(b);
        }
    }

    TydraMeshConverter::TydraMeshConverter(const lightusd::tydra::RenderScene& scene, TydraMaterialConverter& materials, RawModel& model, bool flipTexcoordV)
        : m_scene(scene)
        , m_materials(materials)
        , m_model(model)
        , m_flipTexcoordV(flipTexcoordV)
    {
    }

    bool TydraMeshConverter::Convert(tf::Executor& executor)
    {
        m_meshRemap.assign(m_scene.meshes.size(), {});
        for (size_t i = 0; i < m_scene.meshes.size(); ++i) {
            if (!PrepareMesh(i)) {
                return false;
            }
        }

        m_geometryCache.clear();

        if (m_skippedMeshes > 0) {
            Warning("LightUSD: {} of {} meshes were skipped.", m_skippedMeshes, m_scene.meshes.size());
        }
        if (m_sharedMeshes > 0) {
            Info("LightUSD: {} of {} meshes are identical copies (flattened instances) and share geometry.", m_sharedMeshes, m_scene.meshes.size());
        }
        if (m_tasks.empty()) {
            return true;
        }

        // m_model.meshes is fully sized here and each task writes its own slot.
        tf::Taskflow taskflow;
        taskflow.for_each_index(size_t{ 0 }, m_tasks.size(), size_t{ 1 },
            [this](size_t i) { BuildRawMesh(m_tasks[i], m_model.meshes[m_tasks[i].rawMeshIndex]); },
            tf::GuidedPartitioner(1));
        executor.run(taskflow).wait();
        return true;
    }

    bool TydraMeshConverter::Validate(const TydraMesh& mesh) const
    {
        const auto& indices = mesh.faceVertexIndices();
        const auto& counts = mesh.faceVertexCounts();

        const char* reason = nullptr;
        if (mesh.points.empty() || indices.empty() || counts.empty()) {
            reason = "empty geometry";
        }
        else if (!mesh.is_single_indexable) {
            reason = "face-varying attributes could not be unified";
        }
        else if (indices.size() != counts.size() * 3 || std::any_of(counts.begin(), counts.end(), [](uint32_t c) { return c != 3; })) {
            reason = "non-triangle faces after triangulation";
        }

        if (reason && m_skippedMeshes < MaxSkipWarnings) {
            Warning("LightUSD: mesh '{}' skipped: {}.", mesh.prim_name, reason);
        }
        return reason == nullptr;
    }

    uint32_t TydraMeshConverter::ResolveBaseMaterial(const TydraMesh& mesh)
    {
        if (m_materials.HasSceneMaterial(mesh.material_id)) {
            return m_materials.Resolve(mesh.material_id);
        }
        if (mesh.has_authored_displayColor || std::abs(mesh.displayOpacity - 1.0f) > Epsilon) {
            return m_materials.GetOrCreateDisplay(glm::vec4(mesh.displayColor[0], mesh.displayColor[1], mesh.displayColor[2], mesh.displayOpacity));
        }
        return m_materials.GetDefault();
    }

    bool TydraMeshConverter::PrepareMesh(size_t meshIndex)
    {
        const TydraMesh& mesh = m_scene.meshes[meshIndex];
        if (!Validate(mesh)) {
            ++m_skippedMeshes;
            return true;
        }

        const uint32_t baseMaterial = ResolveBaseMaterial(mesh);

        bool hasBackfaceMaterial = mesh.backface_material_id >= 0;
        for (const auto& [_, subset] : mesh.material_subsetMap) {
            hasBackfaceMaterial |= subset.backface_material_id >= 0;
        }
        if (hasBackfaceMaterial) {
            Warning("LightUSD: mesh '{}' has a separate backface material; using the front material double-sided.", mesh.prim_name);
        }

        const size_t faceCount = mesh.faceVertexCounts().size();
        std::vector<uint32_t> faceMaterials(faceCount, baseMaterial);
        for (const auto& [_, subset] : mesh.material_subsetMap) {
            const uint32_t subsetMaterial = m_materials.HasSceneMaterial(subset.material_id) ? m_materials.Resolve(subset.material_id) : baseMaterial;
            for (int face : subset.indices()) {
                if (!IsValidIndex(face, faceMaterials)) {
                    Warning("LightUSD: GeomSubset in mesh '{}' references invalid face {}.", mesh.prim_name, face);
                    continue;
                }
                faceMaterials[static_cast<size_t>(face)] = subsetMaterial;
            }
        }

        const uint64_t geometryKey = HashGeometry(mesh, faceMaterials);
        if (ReuseIdenticalMesh(meshIndex, geometryKey, faceMaterials)) {
            return true;
        }

        std::map<uint32_t, std::vector<uint32_t>> facesPerMaterial;
        for (size_t face = 0; face < faceCount; ++face) {
            facesPerMaterial[faceMaterials[face]].push_back(static_cast<uint32_t>(face));
        }

        const bool appendSuffix = facesPerMaterial.size() > 1;
        for (auto& [materialIndex, faces] : facesPerMaterial) {
            if (!CanAllocateRawIndex(m_model.meshes.size(), "mesh")) {
                return false;
            }
            if (mesh.doubleSided || hasBackfaceMaterial) {
                m_materials.MarkDoubleSided(materialIndex);
            }

            const uint32_t rawMeshIndex = static_cast<uint32_t>(m_model.meshes.size());
            m_model.meshes.emplace_back();
            m_meshRemap[meshIndex].push_back(rawMeshIndex);

            m_tasks.push_back(Task{
                .srcMesh = &mesh,
                .rawMeshIndex = rawMeshIndex,
                .materialIndex = materialIndex,
                .appendMaterialSuffix = appendSuffix,
                .faceIndices = std::move(faces)
                });
        }

        m_geometryCache[geometryKey].push_back(GeometryEntry{ meshIndex, std::move(faceMaterials) });
        return true;
    }

    // Tydra flattens instanceable prims into one RenderMesh per instance; identical ones share RawMeshes.
    bool TydraMeshConverter::ReuseIdenticalMesh(size_t meshIndex, uint64_t key, const std::vector<uint32_t>& faceMaterials)
    {
        const auto it = m_geometryCache.find(key);
        if (it == m_geometryCache.end()) {
            return false;
        }
        const TydraMesh& mesh = m_scene.meshes[meshIndex];
        for (const GeometryEntry& entry : it->second) {
            if (entry.faceMaterials == faceMaterials && SameGeometry(m_scene.meshes[entry.meshIndex], mesh)) {
                m_meshRemap[meshIndex] = m_meshRemap[entry.meshIndex];
                ++m_sharedMeshes;
                return true;
            }
        }
        return false;
    }

    void TydraMeshConverter::BuildRawMesh(const Task& task, RawMesh& out) const
    {
        const TydraMesh& src = *task.srcMesh;

        out.name = !src.display_name.empty() ? src.display_name : (!src.prim_name.empty() ? src.prim_name : "USDMesh");
        if (task.appendMaterialSuffix) {
            out.name += "_mat_" + std::to_string(task.materialIndex);
        }

        const size_t pointCount = src.points.size();
        const bool hasNormals = IsUsable(src.normals, pointCount, AttributeFormat::Vec3);
        const bool hasTangents = IsUsable(src.tangents, pointCount, AttributeFormat::Vec3);
        const TydraVertexAttribute* uvs = PrimaryTexcoords(src);
        const bool hasUVs = uvs && IsUsable(*uvs, pointCount, AttributeFormat::Vec2);

        out.materialIndex = task.materialIndex;
        out.hasNormals = hasNormals;
        out.hasTangents = hasTangents;
        out.indices.reserve(task.faceIndices.size() * 3);
        out.vertices.reserve(std::min(pointCount, task.faceIndices.size() * 3));

        std::vector<uint32_t> vertexRemap(pointCount, UINT32_MAX);
        const auto& srcIndices = src.faceVertexIndices();

        auto emitVertex = [&](uint32_t srcIndex) -> uint32_t {
            if (srcIndex >= pointCount) {
                return 0u;
            }
            uint32_t& mapped = vertexRemap[srcIndex];
            if (mapped != UINT32_MAX) {
                return mapped;
            }

            Vertex v{};
            v.position = glm::vec3(src.points[srcIndex][0], src.points[srcIndex][1], src.points[srcIndex][2]);
            if (hasNormals) {
                std::memcpy(&v.normal[0], src.normals.data.data() + srcIndex * src.normals.stride_bytes(), sizeof(float) * 3);
            }
            if (hasTangents) {
                std::memcpy(&v.tangent[0], src.tangents.data.data() + srcIndex * src.tangents.stride_bytes(), sizeof(float) * 3);
            }
            if (hasUVs) {
                std::memcpy(&v.uv[0], uvs->data.data() + srcIndex * uvs->stride_bytes(), sizeof(float) * 2);
                if (m_flipTexcoordV) {
                    v.uv[1] = 1.0f - v.uv[1];
                }
            }

            mapped = static_cast<uint32_t>(out.vertices.size());
            out.vertices.push_back(v);
            return mapped;
        };

        for (uint32_t face : task.faceIndices) {
            const size_t base = static_cast<size_t>(face) * 3;
            if (base + 2 >= srcIndices.size()) {
                break;
            }

            uint32_t i0 = srcIndices[base + 0];
            uint32_t i1 = srcIndices[base + 1];
            uint32_t i2 = srcIndices[base + 2];
            if (!src.is_rightHanded) {
                std::swap(i1, i2);
            }

            out.indices.push_back(emitVertex(i0));
            out.indices.push_back(emitVertex(i1));
            out.indices.push_back(emitVertex(i2));
        }
    }
}
