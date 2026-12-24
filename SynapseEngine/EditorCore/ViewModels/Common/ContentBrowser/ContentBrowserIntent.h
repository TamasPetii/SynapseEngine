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
#include "ContentBrowserState.h"
#include <string>
#include <variant>

namespace Syn
{
    struct ChangeDirectoryIntent {
        std::string newPath;
    };

    struct SelectEntryIntent {
        std::string path;
    };

    struct SetThumbnailSizeIntent {
        float newSize;
    };

    struct RefreshDirectoryIntent {};

    struct NavigateBackIntent {};
    struct NavigateForwardIntent {};
    struct NavigateUpIntent {};
    struct NavigateHomeIntent {};

    struct SetSearchQueryIntent {
        std::string query;
    };

    struct SetAssetFilterIntent {
        ContentAssetFilter filter;
    };

    struct SetViewModeIntent {
        ContentViewMode mode;
    };

    struct SetSortModeIntent {
        ContentSortMode mode;
    };

    struct ToggleFolderTreeIntent {
        bool visible;
    };

    struct SetShowHiddenFilesIntent {
        bool show;
    };

    struct SetShowFileExtensionsIntent {
        bool show;
    };

    struct SetRecursiveSearchIntent {
        bool recursive;
    };

    struct SetRestrictToProjectRootIntent {
        bool restrictToRoot;
    };

    struct ToggleFolderExpandIntent {
        std::string folderPath;
    };

    struct ExpandAllFoldersIntent {};
    struct CollapseAllFoldersIntent {};

    struct CreateFolderIntent {
        std::string folderName;
    };

    using ContentBrowserIntent = std::variant<
        ChangeDirectoryIntent,
        SelectEntryIntent,
        SetThumbnailSizeIntent,
        RefreshDirectoryIntent,
        NavigateBackIntent,
        NavigateForwardIntent,
        NavigateUpIntent,
        NavigateHomeIntent,
        SetSearchQueryIntent,
        SetAssetFilterIntent,
        SetViewModeIntent,
        SetSortModeIntent,
        ToggleFolderTreeIntent,
        SetShowHiddenFilesIntent,
        SetShowFileExtensionsIntent,
        SetRecursiveSearchIntent,
        SetRestrictToProjectRootIntent,
        ToggleFolderExpandIntent,
        ExpandAllFoldersIntent,
        CollapseAllFoldersIntent,
        CreateFolderIntent
    >;
}
