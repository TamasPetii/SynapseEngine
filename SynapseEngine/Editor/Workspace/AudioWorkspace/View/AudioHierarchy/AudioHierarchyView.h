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
#include "EditorCore/ViewModels/AudioWorkspace/AudioHierarchy/AudioHierarchyViewModel.h"
#include <unordered_map>
#include <string>

namespace Syn {
    class AudioHierarchyView : public IView<AudioHierarchyViewModel> {
    public:
        void Draw(AudioHierarchyViewModel& vm) override;
    private:
        void RenderTopBar(AudioHierarchyViewModel& vm, const AudioHierarchyState& state);
        void RenderSettingsPopup(AudioHierarchyViewModel& vm, const AudioHierarchyState& state);
        void RenderAudioGrid(AudioHierarchyViewModel& vm, const AudioHierarchyState& state);
        void RenderAudioList(AudioHierarchyViewModel& vm, const AudioHierarchyState& state);
        void DrawAudioTooltip(const AudioHierarchyNode& node) const;
        void DrawAudioContextMenu(AudioHierarchyViewModel& vm, const AudioHierarchyNode& node) const;
    private:
        std::unordered_map<std::string, bool> _cardStates;
    };
}