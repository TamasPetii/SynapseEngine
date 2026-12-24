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

#include "SelectionApiImpl.h"

namespace Syn {
    EntityID SelectionApiImpl::GetSelectedEntity() const {
        auto scene = _sceneManager->GetActiveScene();
        return scene ? scene->GetSelectedEntity() : NULL_ENTITY;
    }

    void SelectionApiImpl::SetSelectedEntity(EntityID entity) {
        if (auto scene = _sceneManager->GetActiveScene()) {
            scene->SetSelectedEntity(entity);
        }
    }

    uint32_t SelectionApiImpl::GetSelectedMeshIndex() const {
        auto scene = _sceneManager->GetActiveScene();
        return scene ? scene->GetSelectedMeshIndex() : UINT32_MAX;
    }

    void SelectionApiImpl::SetSelectedMeshIndex(uint32_t meshIndex) {
        if (auto scene = _sceneManager->GetActiveScene()) {
            scene->SetSelectedMeshIndex(meshIndex);
        }
    }
}