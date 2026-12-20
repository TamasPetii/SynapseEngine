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
#include "Editor/Workspace/IView.h"
#include "EditorCore/ViewModels/ModelWorkspace/ModelHierarchy/ModelHierarchyViewModel.h"
#include <unordered_map>
#include <string>
#include <vector>

namespace Syn {
    class ModelHierarchyView : public IView<ModelHierarchyViewModel> {
    public:
        void Draw(ModelHierarchyViewModel& vm) override;

    private:
        void DrawModelsWindow(ModelHierarchyViewModel& vm, const ModelHierarchyState& state);
        void RenderModelsTopBar(ModelHierarchyViewModel& vm, const ModelHierarchyState& state);
        void RenderModelsSettingsPopup(ModelHierarchyViewModel& vm, const ModelHierarchyState& state);
        void RenderModelGrid(ModelHierarchyViewModel& vm, const ModelHierarchyState& state);
        void RenderModelList(ModelHierarchyViewModel& vm, const ModelHierarchyState& state);
        void DrawModelTooltip(const ModelNode& node) const;
        void DrawModelContextMenu(ModelHierarchyViewModel& vm, const ModelNode& node) const;

        void DrawInternalHierarchyWindow(ModelHierarchyViewModel& vm, const ModelHierarchyState& state);
        void RenderNodesTopBar(ModelHierarchyViewModel& vm, const ModelHierarchyState& state);
        void RenderNodeRow(ModelHierarchyViewModel& vm, const ModelHierarchyState& state,
            const std::vector<ModelHierarchyNode>& nodes, int rowIndex);
        void DrawNodeTooltip(const ModelHierarchyNode& node) const;
        void DrawNodeContextMenu(ModelHierarchyViewModel& vm, const ModelHierarchyState& state,
            const ModelHierarchyNode& node) const;

    private:
        std::unordered_map<std::string, bool> _cardStates;
    };
}
