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
#include <cstdint>
#include <string>
#include <vector>
#include "EditorCore/Types/FileEntry.h"

namespace Syn {
    enum class ContentViewMode : uint8_t {
        Grid = 0,
        List
    };

    enum class ContentSortMode : uint8_t {
        NameAsc = 0,
        NameDesc,
        TypeAsc,
        TypeDesc,
        SizeDesc,
        SizeAsc
    };

    enum class ContentAssetFilter : uint8_t {
        All = 0,
        Folders,
        Models,
        Textures,
        Shaders,
        Audio,
        Video,
        Data
    };

    struct FolderTreeNode {
        uint64_t id = 0;
        std::string name;
        std::string path;
        int depth = 0;
        bool hasChildren = false;
        bool isExpanded = false;
        bool isSelected = false;
        bool isLastSibling = true;
        uint32_t ancestorContinueMask = 0;
    };

    struct ContentBrowserState {
        std::string rootPath;
        std::string currentPath;
        std::string selectedPath;

        std::vector<FileEntry> currentEntries;
        std::vector<FileEntry> filteredEntries;
        std::vector<FolderTreeNode> flatFolderNodes;

        bool canGoBack = false;
        bool canGoForward = false;
        bool canGoUp = false;

        std::string searchQuery;
        ContentAssetFilter assetFilter = ContentAssetFilter::All;
        ContentViewMode viewMode = ContentViewMode::Grid;
        ContentSortMode sortMode = ContentSortMode::NameAsc;

        float thumbnailSize = 92.0f;
        bool showFolderTree = true;
        bool showHiddenFiles = false;
        bool showFileExtensions = true;
        bool recursiveSearch = false;
        bool restrictToProjectRoot = true;

        uint32_t totalFolderCount = 0;
        uint32_t totalFileCount = 0;
        bool isLoading = false;
    };
}
