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
#include "EditorCore/ViewModels/SceneWorkspace/Settings/SettingsViewModel.h"

namespace Syn
{
    class SettingsView : public IView<SettingsViewModel> {
    public:
        void Draw(SettingsViewModel& vm) override;
    private:
        void DrawGlobalPipelineCard(SceneSettings& settings, bool& changed);
        void DrawEnvironmentCard(SceneSettings& settings, bool& changed);
        void DrawCullingCard(SceneSettings& settings, bool& changed);
        void DrawPostProcessingCard(SceneSettings& settings, bool& changed);
        void DrawDebugCard(SceneSettings& settings, bool& changed);
        void DrawForwardPlusHelpContent();
    };
}
