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
#include "EditorCore/ViewModels/AnimationWorkspace/AnimationHierarchy/AnimationHierarchyViewModel.h"
#include <unordered_map>
#include <string>
#include <vector>

namespace Syn {
    class AnimationHierarchyView : public IView<AnimationHierarchyViewModel> {
    public:
        void Draw(AnimationHierarchyViewModel& vm) override;

    private:
        void DrawAnimationsWindow(AnimationHierarchyViewModel& vm, const AnimationHierarchyState& state);
        void RenderAnimationsTopBar(AnimationHierarchyViewModel& vm, const AnimationHierarchyState& state);
        void RenderAnimationsSettingsPopup(AnimationHierarchyViewModel& vm, const AnimationHierarchyState& state);
        void RenderAnimationGrid(AnimationHierarchyViewModel& vm, const AnimationHierarchyState& state);
        void RenderAnimationList(AnimationHierarchyViewModel& vm, const AnimationHierarchyState& state);
        void DrawAnimationTooltip(const AnimationItem& item) const;
        void DrawAnimationContextMenu(AnimationHierarchyViewModel& vm, const AnimationItem& item) const;

        void DrawSkeletonHierarchyWindow(AnimationHierarchyViewModel& vm, const AnimationHierarchyState& state);
        void RenderNodesTopBar(AnimationHierarchyViewModel& vm, const AnimationHierarchyState& state);
        void RenderNodeRow(AnimationHierarchyViewModel& vm, const AnimationHierarchyState& state,
            const std::vector<AnimationHierarchyNode>& nodes, int rowIndex);
        void DrawNodeTooltip(const AnimationHierarchyState& state, const AnimationHierarchyNode& node) const;
        void DrawNodeContextMenu(AnimationHierarchyViewModel& vm, const AnimationHierarchyNode& node) const;

    private:
        std::unordered_map<std::string, bool> _cardStates;
    };
}
