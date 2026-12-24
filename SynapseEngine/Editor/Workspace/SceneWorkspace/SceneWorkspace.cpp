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

#include "SceneWorkspace.h"
#include "Editor/Manager/EditorIcons.h"

#include "Editor/Localization/Generated/Keys.h"
#include "Editor/Workspace/Common/ContentBrowser/ContentBrowserView.h"
#include "EditorCore/ViewModels/Common/ContentBrowser/ContentBrowserViewModel.h"

#include "Editor/Workspace/Common/Viewport/ViewportView.h"
#include "EditorCore/ViewModels/Common/Viewport/ViewportViewModel.h"

#include "View/Component/ComponentView.h"
#include "EditorCore/ViewModels/SceneWorkspace/Component/ComponentViewModel.h"

#include "View/Settings/SettingsView.h"
#include "EditorCore/ViewModels/SceneWorkspace/Settings/SettingsViewModel.h"

#include "View/Hierarchy/HierarchyView.h"
#include "EditorCore/ViewModels/SceneWorkspace/Hierarchy/HierarchyViewModel.h"

#include "View/Benchmark/BenchmarkView.h"
#include "EditorCore/ViewModels/SceneWorkspace/Benchmark/BenchmarkViewModel.h"

#include "View/Logger/LoggerView.h"
#include "EditorCore/ViewModels/SceneWorkspace/Logger/LoggerViewModel.h"

#include "View/Statistics/StatisticsView.h"
#include "EditorCore/ViewModels/SceneWorkspace/Statistics/StatisticsViewModel.h"

#include "View/Memory/MemoryView.h"
#include "EditorCore/ViewModels/SceneWorkspace/Memory/MemoryViewModel.h"

#include "Engine/Scene/SceneNames.h"

namespace Syn {

    SceneWorkspace::SceneWorkspace(EditorContext* context, IconManager* iconManager, const std::string& assetPath)
        : _context(context), _iconManager(iconManager), _assetPath(assetPath) {}

    void SceneWorkspace::OnActivate() {
        if (_context && _context->GetApi<ISceneApi>()) {
            _context->GetApi<ISceneApi>()->ActivateScene(SceneNames::Main);
        }
        if (_context && _context->GetApi<ISelectionApi>()) {
            _context->GetApi<ISelectionApi>()->SetSelectedMeshIndex(UINT32_MAX);
        }
    }

    void SceneWorkspace::Initialize()
    {
        using ContentBrowserWin = EditorWindow<ContentBrowserView, ContentBrowserViewModel>;
        AddWindow<ContentBrowserWin>(
            ContentBrowserView{ _iconManager, "Content_Scene" },
            ContentBrowserViewModel{ _context->GetApi<IFileSystemApi>(), _assetPath }
        );

        using ComponentWin = EditorWindow<ComponentView, ComponentViewModel>;
        AddWindow<ComponentWin>(
            ComponentView{},
            ComponentViewModel{
                _context->GetApi<ISelectionApi>(),
                _context->GetApi<ITagApi>(),
                _context->GetApi<ITransformApi>(),
                _context->GetApi<IHierarchyApi>(),
                _context->GetApi<IDirectionLightApi>(),
                _context->GetApi<IPointLightApi>(),
                _context->GetApi<ISpotLightApi>(),
                _context->GetApi<ICameraApi>(),
                _context->GetApi<IBoxColliderApi>(),
                _context->GetApi<ISphereColliderApi>(),
                _context->GetApi<ICapsuleColliderApi>(),
                _context->GetApi<IConvexColliderApi>(),
                _context->GetApi<IMeshColliderApi>(),
                _context->GetApi<IRigidBodyApi>(),
                _context->GetApi<IModelComponentApi>(),
                _context->GetApi<IAnimationCompApi>(),
                _context->GetApi<IMaterialOverrideApi>(),
                _context->GetApi<IPipelineOverrideApi>(),
				_context->GetApi<IAudioSourceApi>(),
                _context->GetApi<IAudioListenerApi>()
            }
        );

        using ViewportWin = EditorWindow<ViewportView, ViewportViewModel>;
        AddWindow<ViewportWin>(
            ViewportView({
                .title                 = keys.viewport.title_scene,
                .id                    = "Viewport_Scene",
                .icon                  = UI::Icon::Gamepad,
                .enablePicking         = true,
                .enableGizmo           = true,
                .showSimulationToolbar = true,
                .showSettingsToolbar   = true,
            }),
            ViewportViewModel({
                .renderApi    = _context->GetApi<IRenderApi>(),
                .selectionApi = _context->GetApi<ISelectionApi>(),
                .transformApi = _context->GetApi<ITransformApi>(),
                .settingsApi  = _context->GetApi<ISettingsApi>(),
                .hierarchyApi = _context->GetApi<IHierarchyApi>(),
            })
        );

        using SettingsWin = EditorWindow<SettingsView, SettingsViewModel>;
        AddWindow<SettingsWin>(
            SettingsView{},
            SettingsViewModel{ _context->GetApi<ISettingsApi>() }
        );

        using HierarchyWin = EditorWindow<HierarchyView, HierarchyViewModel>;
        AddWindow<HierarchyWin>(
            HierarchyView{},
            HierarchyViewModel{
                _context->GetApi<IHierarchyApi>(),
                _context->GetApi<ISelectionApi>(),
                _context->GetApi<ITagApi>()
            }
        );

        using BenchmarkWin = EditorWindow<BenchmarkView, BenchmarkViewModel>;
        AddWindow<BenchmarkWin>(
            BenchmarkView{},
            BenchmarkViewModel{}
        );

        using StatisticsWin = EditorWindow<StatisticsView, StatisticsViewModel>;
        AddWindow<StatisticsWin>(
            StatisticsView{},
            StatisticsViewModel{}
        );

        using MemoryWin = EditorWindow<MemoryView, MemoryViewModel>;
        AddWindow<MemoryWin>(
            MemoryView{},
            MemoryViewModel{}
        );

        using LoggerWin = EditorWindow<LoggerView, LoggerViewModel>;
        AddWindow<LoggerWin>(
            LoggerView{},
            LoggerViewModel{
                _context->GetApi<ILoggerApi>()
            }
        );
    }

}