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
#include "EditorCore/ViewModels/VideoWorkspace/VideoHierarchy/VideoHierarchyViewModel.h"
#include <unordered_map>
#include <string>

namespace Syn {
    class VideoHierarchyView : public IView<VideoHierarchyViewModel> {
    public:
        void Draw(VideoHierarchyViewModel& vm) override;

    private:
        void RenderTopBar(VideoHierarchyViewModel& vm, const VideoHierarchyState& state);
        void RenderLoadMenuPopup(VideoHierarchyViewModel& vm);
        void RenderUrlModal(VideoHierarchyViewModel& vm);
        void RenderSettingsPopup(VideoHierarchyViewModel& vm, const VideoHierarchyState& state);
        void RenderVideoGrid(VideoHierarchyViewModel& vm, const VideoHierarchyState& state);
        void RenderVideoList(VideoHierarchyViewModel& vm, const VideoHierarchyState& state);
        void DrawVideoTooltip(const VideoHierarchyNode& node) const;
        void DrawVideoContextMenu(VideoHierarchyViewModel& vm, const VideoHierarchyNode& node) const;

    private:
        std::unordered_map<std::string, bool> _cardStates;
        bool _openUrlPopupNextFrame = false;
        char _urlBuffer[512] = "";
    };
}
