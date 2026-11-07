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

#include "TydraToRawConverter.h"
#include "TydraMaterialConverter.h"
#include "TydraMeshConverter.h"
#include "TydraHierarchyBuilder.h"
#include "Engine/Logger/SynLog.h"

#include <tydra/render-data.hh>

namespace Syn
{
    bool CanAllocateRawIndex(size_t currentSize, const char* label)
    {
        if (currentSize >= static_cast<size_t>(RawInvalidIndex)) {
            Error("LightUSD: {} count exceeds the 32-bit Synapse index limit ({}).", label, RawInvalidIndex - 1);
            return false;
        }
        return true;
    }

    std::optional<RawModel> TydraToRawConverter::Convert(const lightusd::tydra::RenderScene& scene, tf::Executor& executor) const
    {
        RawModel model{};

        TydraMaterialConverter materials(scene, model.materials);
        materials.Convert();

        TydraMeshConverter meshes(scene, materials, model, m_config.flipTexcoordV);
        if (!meshes.Convert(executor)) {
            return std::nullopt;
        }

        TydraHierarchyBuilder hierarchy(scene, meshes.GetMeshRemap(), materials, model);
        if (!hierarchy.Build()) {
            return std::nullopt;
        }

        if (model.materials.empty()) {
            materials.GetDefault();
        }
        return model;
    }
}
