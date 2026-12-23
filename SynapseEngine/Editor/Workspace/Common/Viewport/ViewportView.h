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
#include "Editor/Widgets/New/Core/UiText.h"
#include "Editor/Widgets/New/Core/UiTypes.h"
#include "Editor/Workspace/IView.h"
#include "EditorCore/ViewModels/Common/Viewport/ViewportViewModel.h"
#include <imgui.h>
#include <string>

namespace Syn
{
    struct ViewportConfig {
        UI::UiText title{};
        std::string id{};
        const char* icon = UI::Icon::Gamepad;
        bool enablePicking = true;
        bool enableGizmo = true;
        bool enableMeshSelectionMode = false;
        bool showSimulationToolbar = false;
        bool showSettingsToolbar = true;
    };

    class ViewportView : public IView<ViewportViewModel>
    {
    public:
        explicit ViewportView(ViewportConfig config);
        ~ViewportView() override = default;

        void Draw(ViewportViewModel& vm) override;

    private:
        void DrawSimulationToolbar(ViewportViewModel& vm, const ViewportState& state, ImVec2 startPos, ImVec2 size);
        void DrawSettingsToolbar(ViewportViewModel& vm, const ViewportState& state, ImVec2 startPos, ImVec2 size);
        void DrawGizmoPopup(ViewportViewModel& vm, const ViewportState& state);
        void DrawImagePopup(ViewportViewModel& vm, const ViewportState& state);
        void DrawDebugPopup(ViewportViewModel& vm, const ViewportState& state);

    private:
        ViewportConfig _config{};
        int _bloomMip = 0;
        int _depthMipMax = 0;
        int _depthMipMin = 0;
        int _shadowHzbMaxMip = 0;
        int _shadowHzbMinMip = 0;
        int _spotShadowHzbMaxMip = 0;
        int _spotShadowHzbMinMip = 0;
        int _pointShadowHzbMaxMip = 0;
        int _pointShadowHzbMinMip = 0;
    };
}
