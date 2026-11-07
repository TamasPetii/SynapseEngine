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
#include "TydraMeshConverter.h"

#include <tydra/render-data.hh>
#include <glm/glm.hpp>

#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace Syn
{
    class TydraMaterialConverter;

    class TydraHierarchyBuilder
    {
    public:
        TydraHierarchyBuilder(const lightusd::tydra::RenderScene& scene, const TydraMeshConverter::MeshRemap& meshRemap,
            TydraMaterialConverter& materials, RawModel& model);

        bool Build();

    private:
        bool BuildNodeTree();
        bool AppendOrphanInstances();

        bool AppendTransformNode(const glm::mat4& globalTransform, uint32_t parentNodeIndex, uint32_t& outNodeIndex);
        void AppendMeshDescriptors(const std::string& name, const std::vector<uint32_t>& meshIndices, uint32_t nodeIndex, uint32_t parentNodeIndex);

        bool ResolveInstanceMeshes(const lightusd::tydra::RenderInstance& instance, std::vector<uint32_t>& outMeshes);
        uint32_t ResolveInstanceMaterial(const lightusd::tydra::RenderInstance& instance, uint32_t meshMaterial);
        bool GetOrCreateMaterialVariant(uint32_t srcMeshIndex, uint32_t materialIndex, uint32_t& outMeshIndex);

        uint32_t FindNearestParentNode(std::string_view path) const;

        const lightusd::tydra::RenderScene& m_scene;
        const TydraMeshConverter::MeshRemap& m_meshRemap;
        TydraMaterialConverter& m_materials;
        RawModel& m_model;

        glm::mat4 m_stageBasis{ 1.0f };
        std::vector<bool> m_consumedInstances;
        std::unordered_map<std::string, uint32_t> m_pathToNode;
        std::unordered_map<uint64_t, uint32_t> m_materialVariants;
    };
}
