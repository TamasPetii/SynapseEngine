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
#include "EditorCore/Api/IAnimationApi.h"
#include "EditorCore/Api/IHierarchyApi.h"
#include "EditorCore/Api/IModelApi.h"
#include "EditorCore/Api/IRenderApi.h"
#include "EditorCore/Api/ISelectionApi.h"
#include "EditorCore/Api/ISettingsApi.h"
#include "EditorCore/Api/ITransformApi.h"
#include "EditorCore/ViewModels/IViewModel.h"
#include "ViewportIntent.h"
#include "ViewportState.h"

namespace Syn
{
    struct ViewportApis {
        IRenderApi* renderApi = nullptr;
        ISelectionApi* selectionApi = nullptr;
        ITransformApi* transformApi = nullptr;
        ISettingsApi* settingsApi = nullptr;
        IHierarchyApi* hierarchyApi = nullptr;
        IModelApi* modelApi = nullptr;
        IAnimationApi* animationApi = nullptr;
    };

    class ViewportViewModel : public IViewModel<ViewportState, ViewportIntent>
    {
    public:
        explicit ViewportViewModel(ViewportApis apis, ImGuizmo::MODE defaultGizmoMode = ImGuizmo::WORLD);
        ~ViewportViewModel() override = default;

        const ViewportState& GetState() const override;

        void SyncWithEngine() override;
        void Dispatch(const ViewportIntent& intent) override;

    private:
        void HandlePick(const PickViewportIntent& intent);
        void HandleResize(const ResizeViewportIntent& intent);
        void HandleChangeTarget(const ChangeTargetIntent& intent);
        void HandleGizmoTransform(const ApplyGizmoTransformIntent& intent);
        void HandleSelectionMode(const ChangeSelectionModeIntent& intent);
        void HandleToggleDebugVisibility(const ToggleDebugVisibilityIntent& intent);
        void HandleChangeDebugVisibilityMode(const ChangeDebugVisibilityModeIntent& intent);
        void HandleChangeViewportDisplayMode(const ChangeViewportDisplayModeIntent& intent);
        void UpdateRenderResolution();

    private:
        ViewportApis _apis{};
        ViewportState _state{};
    };
}
