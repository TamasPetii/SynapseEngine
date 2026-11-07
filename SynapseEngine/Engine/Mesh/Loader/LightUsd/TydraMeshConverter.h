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
#include "../IMeshLoader.h"

#include <tydra/render-data.hh>

#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace tf { class Executor; }

namespace Syn
{
    class TydraMaterialConverter;

    // A tydra mesh with GeomSubsets of different materials becomes one RawMesh per material.
    class TydraMeshConverter
    {
    public:
        using MeshRemap = std::vector<std::vector<uint32_t>>; // tydra mesh -> RawMesh indices

        TydraMeshConverter(const lightusd::tydra::RenderScene& scene, TydraMaterialConverter& materials, RawModel& model, bool flipTexcoordV);

        bool Convert(tf::Executor& executor);

        const MeshRemap& GetMeshRemap() const noexcept { return m_meshRemap; }

    private:
        struct Task
        {
            const lightusd::tydra::RenderMesh* srcMesh = nullptr;
            uint32_t rawMeshIndex = 0;
            uint32_t materialIndex = 0;
            bool appendMaterialSuffix = false;
            std::vector<uint32_t> faceIndices;
        };

        struct GeometryEntry
        {
            size_t meshIndex = 0;
            std::vector<uint32_t> faceMaterials;
        };

        bool PrepareMesh(size_t meshIndex);
        bool ReuseIdenticalMesh(size_t meshIndex, uint64_t key, const std::vector<uint32_t>& faceMaterials);
        bool Validate(const lightusd::tydra::RenderMesh& mesh) const;
        uint32_t ResolveBaseMaterial(const lightusd::tydra::RenderMesh& mesh);
        void BuildRawMesh(const Task& task, RawMesh& out) const;

        const lightusd::tydra::RenderScene& m_scene;
        TydraMaterialConverter& m_materials;
        RawModel& m_model;
        bool m_flipTexcoordV = true;

        MeshRemap m_meshRemap;
        std::vector<Task> m_tasks;
        std::unordered_map<uint64_t, std::vector<GeometryEntry>> m_geometryCache;
        size_t m_skippedMeshes = 0;
        size_t m_sharedMeshes = 0;
    };
}
