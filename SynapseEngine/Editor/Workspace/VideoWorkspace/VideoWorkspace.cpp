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

#include "VideoWorkspace.h"
#include "Editor/Manager/EditorIcons.h"
#include "Engine/Scene/SceneNames.h"

#include "Editor/Workspace/Common/ContentBrowser/ContentBrowserView.h"
#include "EditorCore/ViewModels/Common/ContentBrowser/ContentBrowserViewModel.h"

#include "View/VideoHierarchy/VideoHierarchyView.h"
#include "EditorCore/ViewModels/VideoWorkspace/VideoHierarchy/VideoHierarchyViewModel.h"

#include "View/VideoProperties/VideoPropertiesView.h"
#include "EditorCore/ViewModels/VideoWorkspace/VideoProperties/VideoPropertiesViewModel.h"

#include "View/VideoViewport/VideoViewportView.h"
#include "EditorCore/ViewModels/VideoWorkspace/VideoViewport/VideoViewportViewModel.h"

namespace Syn {
    VideoWorkspace::VideoWorkspace(EditorContext* context, IconManager* iconManager, IFileDialogApi* fileDialog, const std::string& assetPath)
        : _context(context), _iconManager(iconManager), _fileDialog(fileDialog), _assetPath(assetPath) {}

    void VideoWorkspace::OnActivate() {
        if (_context && _context->GetApi<ISceneApi>()) {
            _context->GetApi<ISceneApi>()->ActivateScene(SceneNames::Empty);
        }
    }

    void VideoWorkspace::Initialize() {
        using ContentBrowserWin = EditorWindow<ContentBrowserView, ContentBrowserViewModel>;
        AddWindow<ContentBrowserWin>(
            ContentBrowserView{ _iconManager, SYN_ICON_FOLDER_OPEN " Content Browser###Content_Video" },
            ContentBrowserViewModel{ _context->GetApi<IFileSystemApi>(), _assetPath }
        );

        using VideoHierarchyWin = EditorWindow<VideoHierarchyView, VideoHierarchyViewModel>;
        AddWindow<VideoHierarchyWin>(
            VideoHierarchyView{},
            VideoHierarchyViewModel{
                _context->GetApi<IVideoApi>(),
                _fileDialog,
                _assetPath
            }
        );

        using VideoPropertiesWin = EditorWindow<VideoPropertiesView, VideoPropertiesViewModel>;
        AddWindow<VideoPropertiesWin>(
            VideoPropertiesView{},
            VideoPropertiesViewModel{
                _context->GetApi<IVideoApi>()
            }
        );

        using VideoViewportWin = EditorWindow<VideoViewportView, VideoViewportViewModel>;
        AddWindow<VideoViewportWin>(
            VideoViewportView{},
            VideoViewportViewModel{
                _context->GetApi<IVideoApi>()
            }
        );
    }
}
