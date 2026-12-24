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

#include "AnimationWorkspace.h"
#include "Editor/Manager/EditorIcons.h"

#include "Editor/Localization/Generated/Keys.h"
#include "Editor/Workspace/Common/ContentBrowser/ContentBrowserView.h"
#include "EditorCore/ViewModels/Common/ContentBrowser/ContentBrowserViewModel.h"

#include "Editor/Workspace/Common/Viewport/ViewportView.h"
#include "EditorCore/ViewModels/Common/Viewport/ViewportViewModel.h"

#include "View/AnimationHierarchy/AnimationHierarchyView.h"
#include "EditorCore/ViewModels/AnimationWorkspace/AnimationHierarchy/AnimationHierarchyViewModel.h"

#include "View/AnimationSequencer/AnimationSequencerView.h"
#include "EditorCore/ViewModels/AnimationWorkspace/AnimationSequencer/AnimationSequencerViewModel.h"

#include "View/AnimationProperties/AnimationPropertiesView.h"
#include "EditorCore/ViewModels/AnimationWorkspace/AnimationProperties/AnimationPropertiesViewModel.h"

#include "Engine/Scene/SceneNames.h"

namespace Syn {

    AnimationWorkspace::AnimationWorkspace(EditorContext* context, IconManager* iconManager, const std::string& assetPath)
        : _context(context), _iconManager(iconManager), _assetPath(assetPath) {}

    void AnimationWorkspace::OnActivate() {
        if (_context && _context->GetApi<ISceneApi>()) {
            _context->GetApi<ISceneApi>()->ActivateScene(SceneNames::AnimationPreview);
        }
    }

    void AnimationWorkspace::Initialize() {

        using ContentBrowserWin = EditorWindow<ContentBrowserView, ContentBrowserViewModel>;
        AddWindow<ContentBrowserWin>(
            ContentBrowserView{ _iconManager, "Content_Animation" },
            ContentBrowserViewModel{ _context->GetApi<IFileSystemApi>(), _assetPath }
        );

        using AnimationHierarchyWin = EditorWindow<AnimationHierarchyView, AnimationHierarchyViewModel>;
        AddWindow<AnimationHierarchyWin>(
            AnimationHierarchyView{},
            AnimationHierarchyViewModel{ 
                _context->GetApi<IAnimationApi>(),
                _context->GetApi<IModelApi>(),
                _context->GetApi<IPreviewApi>()
            }
        );

        using ViewportWin = EditorWindow<ViewportView, ViewportViewModel>;
        AddWindow<ViewportWin>(
            ViewportView({
                .title                 = keys.viewport.title_animation,
                .id                    = "Viewport_Animation",
                .icon                  = UI::Icon::Gamepad,
                .enablePicking         = true,
                .enableGizmo           = true,
                .showSimulationToolbar = false,
                .showSettingsToolbar   = true,
            }),
            ViewportViewModel({
                .renderApi    = _context->GetApi<IRenderApi>(),
                .selectionApi = _context->GetApi<ISelectionApi>(),
                .transformApi = _context->GetApi<ITransformApi>(),
                .settingsApi  = _context->GetApi<ISettingsApi>(),
                .animationApi = _context->GetApi<IAnimationApi>(),
            })
        );

        using AnimationSequencerWin = EditorWindow<AnimationSequencerView, AnimationSequencerViewModel>;
        AddWindow<AnimationSequencerWin>(
            AnimationSequencerView{},
            AnimationSequencerViewModel{
                _context->GetApi<IAnimationApi>()
            }
        );

        using AnimationPropertiesWin = EditorWindow<AnimationPropertiesView, AnimationPropertiesViewModel>;
        AddWindow<AnimationPropertiesWin>(
            AnimationPropertiesView{},
            AnimationPropertiesViewModel{
                _context->GetApi<IAnimationApi>(),
                _context->GetApi<IModelApi>()
            }
        );
    }
}