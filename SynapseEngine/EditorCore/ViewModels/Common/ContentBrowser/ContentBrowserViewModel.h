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
#include "EditorCore/ViewModels/IViewModel.h"
#include "ContentBrowserState.h"
#include "ContentBrowserIntent.h"
#include "EditorCore/Api/IFileSystemApi.h"
#include <unordered_map>
#include <unordered_set>

namespace Syn {
    class ContentBrowserViewModel : public IViewModel<ContentBrowserState, ContentBrowserIntent> {
    public:
        ContentBrowserViewModel(IFileSystemApi* fileSystemApi, const std::string& initialPath);

        const ContentBrowserState& GetState() const override { return _state; }
        void SyncWithEngine() override {}
        void Dispatch(const ContentBrowserIntent& intent) override;

        static ContentAssetFilter ClassifyEntry(const FileEntry& entry);
        static const char* GetFilterLabel(ContentAssetFilter filter);
        static std::string GetEntryTypeLabel(const FileEntry& entry);

    private:
        void NavigateTo(const std::string& rawPath, bool pushHistory);
        void LoadCurrentDirectory();
        void RebuildFilteredEntries();
        void RebuildFolderTree();
        void ExpandAncestorsOf(const std::string& path);
        void UpdateNavigationFlags();

        const std::vector<FileEntry>& GetCachedSubDirectories(const std::string& dirPath);
        bool GetCachedHasSubDirectories(const std::string& dirPath);

        static std::string NormalizePath(const std::string& rawPath);
        static bool IsPathInsideOrEqual(const std::string& path, const std::string& root);
        static bool PathsEqual(const std::string& a, const std::string& b);
        static uint64_t HashPath(const std::string& path);

    private:
        IFileSystemApi* _fileSystemApi = nullptr;
        ContentBrowserState _state;

        std::vector<std::string> _backStack;
        std::vector<std::string> _forwardStack;

        std::unordered_set<std::string> _expandedFolders;
        std::unordered_map<std::string, std::vector<FileEntry>> _subDirCache;
        std::unordered_map<std::string, bool> _hasChildrenCache;
    };
}
