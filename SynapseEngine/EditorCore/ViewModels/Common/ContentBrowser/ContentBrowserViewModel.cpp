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

#include "ContentBrowserViewModel.h"
#include <algorithm>
#include <cctype>
#include <filesystem>

namespace Syn {
    namespace {
        std::string ToLowerStr(const std::string& s) {
            std::string out = s;
            std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) {
                return static_cast<char>(std::tolower(c));
            });
            return out;
        }

        std::string GetFolderDisplayName(const std::string& normalizedPath) {
            if (normalizedPath.empty()) return "";
            if (normalizedPath.size() == 3 && normalizedPath[1] == ':' && normalizedPath[2] == '/') {
                return normalizedPath.substr(0, 2);
            }
            if (normalizedPath == "/") return "/";
            const size_t pos = normalizedPath.find_last_of('/');
            if (pos == std::string::npos) return normalizedPath;
            return normalizedPath.substr(pos + 1);
        }

        std::string GetRootAnchorPath(const std::string& normalizedPath) {
            if (normalizedPath.size() >= 2 && normalizedPath[1] == ':') {
                return normalizedPath.substr(0, 2) + "/";
            }
            if (!normalizedPath.empty() && normalizedPath[0] == '/') {
                return "/";
            }
            return normalizedPath;
        }
    }

    ContentBrowserViewModel::ContentBrowserViewModel(IFileSystemApi* fileSystemApi, const std::string& initialPath)
        : _fileSystemApi(fileSystemApi)
    {
        const std::string normalized = NormalizePath(initialPath);
        _state.rootPath = normalized;
        _state.currentPath = normalized;

        if (!normalized.empty()) {
            _expandedFolders.insert(normalized);
        }

        LoadCurrentDirectory();
        UpdateNavigationFlags();
        RebuildFolderTree();
    }

    void ContentBrowserViewModel::Dispatch(const ContentBrowserIntent& intent) {
        std::visit([this](auto&& arg) {
            using T = std::decay_t<decltype(arg)>;

            if constexpr (std::is_same_v<T, ChangeDirectoryIntent>) {
                NavigateTo(arg.newPath, true);
            }
            else if constexpr (std::is_same_v<T, SelectEntryIntent>) {
                _state.selectedPath = NormalizePath(arg.path);
            }
            else if constexpr (std::is_same_v<T, SetThumbnailSizeIntent>) {
                _state.thumbnailSize = std::clamp(arg.newSize, 56.0f, 160.0f);
            }
            else if constexpr (std::is_same_v<T, RefreshDirectoryIntent>) {
                _subDirCache.clear();
                _hasChildrenCache.clear();
                LoadCurrentDirectory();
                RebuildFolderTree();
            }
            else if constexpr (std::is_same_v<T, NavigateBackIntent>) {
                if (!_backStack.empty()) {
                    std::string target = _backStack.back();
                    _backStack.pop_back();
                    _forwardStack.push_back(_state.currentPath);
                    NavigateTo(target, false);
                }
            }
            else if constexpr (std::is_same_v<T, NavigateForwardIntent>) {
                if (!_forwardStack.empty()) {
                    std::string target = _forwardStack.back();
                    _forwardStack.pop_back();
                    _backStack.push_back(_state.currentPath);
                    NavigateTo(target, false);
                }
            }
            else if constexpr (std::is_same_v<T, NavigateUpIntent>) {
                if (!_fileSystemApi || !_state.canGoUp) return;
                std::string parent = NormalizePath(_fileSystemApi->GetParentPath(_state.currentPath));
                if (!parent.empty() && !PathsEqual(parent, _state.currentPath)) {
                    NavigateTo(parent, true);
                }
            }
            else if constexpr (std::is_same_v<T, NavigateHomeIntent>) {
                if (!_state.rootPath.empty() && !PathsEqual(_state.currentPath, _state.rootPath)) {
                    NavigateTo(_state.rootPath, true);
                }
            }
            else if constexpr (std::is_same_v<T, SetSearchQueryIntent>) {
                if (_state.searchQuery != arg.query) {
                    _state.searchQuery = arg.query;
                    RebuildFilteredEntries();
                }
            }
            else if constexpr (std::is_same_v<T, SetAssetFilterIntent>) {
                if (_state.assetFilter != arg.filter) {
                    _state.assetFilter = arg.filter;
                    RebuildFilteredEntries();
                }
            }
            else if constexpr (std::is_same_v<T, SetViewModeIntent>) {
                _state.viewMode = arg.mode;
            }
            else if constexpr (std::is_same_v<T, SetSortModeIntent>) {
                if (_state.sortMode != arg.mode) {
                    _state.sortMode = arg.mode;
                    RebuildFilteredEntries();
                }
            }
            else if constexpr (std::is_same_v<T, ToggleFolderTreeIntent>) {
                _state.showFolderTree = arg.visible;
            }
            else if constexpr (std::is_same_v<T, SetShowHiddenFilesIntent>) {
                if (_state.showHiddenFiles != arg.show) {
                    _state.showHiddenFiles = arg.show;
                    _hasChildrenCache.clear();
                    RebuildFilteredEntries();
                    RebuildFolderTree();
                }
            }
            else if constexpr (std::is_same_v<T, SetShowFileExtensionsIntent>) {
                _state.showFileExtensions = arg.show;
            }
            else if constexpr (std::is_same_v<T, SetRecursiveSearchIntent>) {
                if (_state.recursiveSearch != arg.recursive) {
                    _state.recursiveSearch = arg.recursive;
                    if (!_state.searchQuery.empty()) {
                        RebuildFilteredEntries();
                    }
                }
            }
            else if constexpr (std::is_same_v<T, SetRestrictToProjectRootIntent>) {
                if (_state.restrictToProjectRoot != arg.restrictToRoot) {
                    _state.restrictToProjectRoot = arg.restrictToRoot;
                    if (_state.restrictToProjectRoot && !_state.rootPath.empty() &&
                        !IsPathInsideOrEqual(_state.currentPath, _state.rootPath)) {
                        NavigateTo(_state.rootPath, true);
                    } else {
                        UpdateNavigationFlags();
                        RebuildFolderTree();
                    }
                }
            }
            else if constexpr (std::is_same_v<T, ToggleFolderExpandIntent>) {
                const std::string norm = NormalizePath(arg.folderPath);
                if (_expandedFolders.contains(norm)) {
                    _expandedFolders.erase(norm);
                } else {
                    _expandedFolders.insert(norm);
                }
                RebuildFolderTree();
            }
            else if constexpr (std::is_same_v<T, ExpandAllFoldersIntent>) {
                const std::string treeRoot = (!_state.rootPath.empty() && IsPathInsideOrEqual(_state.currentPath, _state.rootPath))
                    ? _state.rootPath
                    : _state.currentPath;
                if (!treeRoot.empty()) {
                    constexpr int kMaxExpandDepth = 4;
                    auto expandRec = [this](auto&& self, const std::string& dir, int depth) -> void {
                        if (depth > kMaxExpandDepth) return;
                        _expandedFolders.insert(dir);
                        const auto& subDirs = GetCachedSubDirectories(dir);
                        for (const auto& sub : subDirs) {
                            if (!_state.showHiddenFiles && sub.isHidden) continue;
                            self(self, NormalizePath(sub.path), depth + 1);
                        }
                    };
                    expandRec(expandRec, treeRoot, 0);
                    RebuildFolderTree();
                }
            }
            else if constexpr (std::is_same_v<T, CollapseAllFoldersIntent>) {
                _expandedFolders.clear();
                if (!_state.rootPath.empty()) {
                    _expandedFolders.insert(_state.rootPath);
                }
                RebuildFolderTree();
            }
            else if constexpr (std::is_same_v<T, CreateFolderIntent>) {
                if (_fileSystemApi && _fileSystemApi->CreateDirectory(_state.currentPath, arg.folderName)) {
                    _subDirCache.clear();
                    _hasChildrenCache.clear();
                    _expandedFolders.insert(_state.currentPath);
                    LoadCurrentDirectory();
                    RebuildFolderTree();
                }
            }
        }, intent);
    }

    ContentAssetFilter ContentBrowserViewModel::ClassifyEntry(const FileEntry& entry) {
        if (entry.isDirectory) return ContentAssetFilter::Folders;

        const std::string& ext = entry.extension;
        if (ext == ".gltf" || ext == ".glb" || ext == ".obj" || ext == ".fbx" ||
            ext == ".usd" || ext == ".usda" || ext == ".usdc" || ext == ".usdz" ||
            ext == ".dae" || ext == ".ply" || ext == ".stl") {
            return ContentAssetFilter::Models;
        }
        if (ext == ".png" || ext == ".jpg" || ext == ".jpeg" || ext == ".tga" ||
            ext == ".bmp" || ext == ".hdr" || ext == ".exr" || ext == ".dds" ||
            ext == ".ktx" || ext == ".ktx2" || ext == ".webp" || ext == ".svg") {
            return ContentAssetFilter::Textures;
        }
        if (ext == ".slang" || ext == ".glsl" || ext == ".hlsl" || ext == ".vert" ||
            ext == ".frag" || ext == ".comp" || ext == ".task" || ext == ".mesh" ||
            ext == ".spv" || ext == ".shader" || ext == ".cpp" || ext == ".h" ||
            ext == ".hpp" || ext == ".c" || ext == ".lua" || ext == ".py") {
            return ContentAssetFilter::Shaders;
        }
        if (ext == ".wav" || ext == ".mp3" || ext == ".ogg" || ext == ".flac") {
            return ContentAssetFilter::Audio;
        }
        if (ext == ".mp4" || ext == ".mkv" || ext == ".webm" || ext == ".avi" || ext == ".mov") {
            return ContentAssetFilter::Video;
        }
        return ContentAssetFilter::Data;
    }

    const char* ContentBrowserViewModel::GetFilterLabel(ContentAssetFilter filter) {
        switch (filter) {
            case ContentAssetFilter::All:      return "All Assets";
            case ContentAssetFilter::Folders:  return "Folders";
            case ContentAssetFilter::Models:   return "Models";
            case ContentAssetFilter::Textures: return "Textures";
            case ContentAssetFilter::Shaders:  return "Shaders & Code";
            case ContentAssetFilter::Audio:    return "Audio";
            case ContentAssetFilter::Video:    return "Video";
            case ContentAssetFilter::Data:     return "Data & Misc";
            default:                           return "All Assets";
        }
    }

    std::string ContentBrowserViewModel::GetEntryTypeLabel(const FileEntry& entry) {
        if (entry.isDirectory) return "Folder";
        switch (ClassifyEntry(entry)) {
            case ContentAssetFilter::Models:   return "3D Model";
            case ContentAssetFilter::Textures: return "Texture";
            case ContentAssetFilter::Shaders:  return "Shader / Code";
            case ContentAssetFilter::Audio:    return "Audio";
            case ContentAssetFilter::Video:    return "Video";
            case ContentAssetFilter::Data:
            default: {
                if (entry.extension == ".json" || entry.extension == ".yaml" || entry.extension == ".yml" ||
                    entry.extension == ".toml" || entry.extension == ".xml" || entry.extension == ".ini") {
                    return "Config / Data";
                }
                if (entry.extension == ".ttf" || entry.extension == ".otf") {
                    return "Font";
                }
                if (entry.extension == ".md" || entry.extension == ".txt") {
                    return "Document";
                }
                return "File";
            }
        }
    }

    void ContentBrowserViewModel::NavigateTo(const std::string& rawPath, bool pushHistory) {
        if (!_fileSystemApi) return;

        const std::string normalized = NormalizePath(rawPath);
        if (normalized.empty() || !_fileSystemApi->IsValidPath(normalized)) return;
        if (_state.restrictToProjectRoot && !_state.rootPath.empty() && !IsPathInsideOrEqual(normalized, _state.rootPath)) {
            return;
        }
        if (PathsEqual(normalized, _state.currentPath)) return;

        if (pushHistory && !_state.currentPath.empty()) {
            _backStack.push_back(_state.currentPath);
            if (_backStack.size() > 64) {
                _backStack.erase(_backStack.begin());
            }
            _forwardStack.clear();
        }

        _state.currentPath = normalized;
        _state.selectedPath.clear();
        ExpandAncestorsOf(_state.currentPath);
        LoadCurrentDirectory();
        UpdateNavigationFlags();
        RebuildFolderTree();
    }

    void ContentBrowserViewModel::LoadCurrentDirectory() {
        if (!_fileSystemApi) return;

        _state.isLoading = true;
        _state.currentEntries = _fileSystemApi->GetEntries(_state.currentPath);
        for (auto& e : _state.currentEntries) {
            e.path = NormalizePath(e.path);
        }
        _state.isLoading = false;

        RebuildFilteredEntries();
    }

    void ContentBrowserViewModel::RebuildFilteredEntries() {
        std::vector<FileEntry> source;
        if (!_state.searchQuery.empty() && _state.recursiveSearch && _fileSystemApi) {
            source = _fileSystemApi->SearchEntriesRecursive(_state.currentPath, _state.searchQuery, _state.showHiddenFiles);
            for (auto& e : source) {
                e.path = NormalizePath(e.path);
            }
        } else {
            source = _state.currentEntries;
        }

        const std::string lowerQuery = ToLowerStr(_state.searchQuery);

        _state.filteredEntries.clear();
        _state.filteredEntries.reserve(source.size());
        _state.totalFolderCount = 0;
        _state.totalFileCount = 0;

        for (const auto& entry : source) {
            if (!_state.showHiddenFiles && entry.isHidden) continue;

            if (_state.assetFilter != ContentAssetFilter::All) {
                if (ClassifyEntry(entry) != _state.assetFilter) continue;
            }

            if (!lowerQuery.empty() && !_state.recursiveSearch) {
                if (ToLowerStr(entry.name).find(lowerQuery) == std::string::npos) continue;
            }

            if (entry.isDirectory) ++_state.totalFolderCount;
            else ++_state.totalFileCount;

            _state.filteredEntries.push_back(entry);
        }

        std::sort(_state.filteredEntries.begin(), _state.filteredEntries.end(), [this](const FileEntry& a, const FileEntry& b) {
            if (a.isDirectory != b.isDirectory) return a.isDirectory > b.isDirectory;

            const std::string la = ToLowerStr(a.name);
            const std::string lb = ToLowerStr(b.name);

            switch (_state.sortMode) {
                case ContentSortMode::NameAsc:
                    return la < lb;
                case ContentSortMode::NameDesc:
                    return la > lb;
                case ContentSortMode::TypeAsc:
                    if (a.extension != b.extension) return a.extension < b.extension;
                    return la < lb;
                case ContentSortMode::TypeDesc:
                    if (a.extension != b.extension) return a.extension > b.extension;
                    return la < lb;
                case ContentSortMode::SizeDesc:
                    if (a.sizeBytes != b.sizeBytes) return a.sizeBytes > b.sizeBytes;
                    return la < lb;
                case ContentSortMode::SizeAsc:
                    if (a.sizeBytes != b.sizeBytes) return a.sizeBytes < b.sizeBytes;
                    return la < lb;
                default:
                    return la < lb;
            }
        });
    }

    void ContentBrowserViewModel::RebuildFolderTree() {
        _state.flatFolderNodes.clear();
        if (!_fileSystemApi || _state.currentPath.empty()) return;

        std::string treeRoot;
        if (!_state.rootPath.empty() && IsPathInsideOrEqual(_state.currentPath, _state.rootPath)) {
            treeRoot = _state.rootPath;
        } else {
            treeRoot = GetRootAnchorPath(_state.currentPath);
        }

        if (treeRoot.empty()) return;
        ExpandAncestorsOf(_state.currentPath);

        auto appendNode = [this](auto&& self, const std::string& dirPath, const std::string& displayName,
                                 int depth, bool isLastSibling, uint32_t continueMask) -> void {
            const bool isExpanded = _expandedFolders.contains(dirPath);
            const bool hasChildren = GetCachedHasSubDirectories(dirPath);

            FolderTreeNode node{};
            node.id = HashPath(dirPath);
            node.name = displayName;
            node.path = dirPath;
            node.depth = depth;
            node.hasChildren = hasChildren;
            node.isExpanded = isExpanded && hasChildren;
            node.isSelected = PathsEqual(dirPath, _state.currentPath);
            node.isLastSibling = isLastSibling;
            node.ancestorContinueMask = continueMask;

            _state.flatFolderNodes.push_back(std::move(node));

            if (isExpanded && hasChildren && depth < 16) {
                const auto& rawSubs = GetCachedSubDirectories(dirPath);
                std::vector<const FileEntry*> visibleSubs;
                visibleSubs.reserve(rawSubs.size());
                for (const auto& sub : rawSubs) {
                    if (!_state.showHiddenFiles && sub.isHidden) continue;
                    visibleSubs.push_back(&sub);
                }

                uint32_t childMask = continueMask;
                if (depth > 0 && depth <= 31 && !isLastSibling) {
                    childMask |= (1u << (depth - 1));
                }

                for (size_t i = 0; i < visibleSubs.size(); ++i) {
                    const FileEntry* sub = visibleSubs[i];
                    const bool subIsLast = (i + 1 == visibleSubs.size());
                    self(self, NormalizePath(sub->path), sub->name, depth + 1, subIsLast, childMask);
                }
            }
        };

        appendNode(appendNode, treeRoot, GetFolderDisplayName(treeRoot), 0, true, 0u);
    }

    void ContentBrowserViewModel::ExpandAncestorsOf(const std::string& path) {
        if (!_fileSystemApi || path.empty()) return;

        std::string cur = NormalizePath(path);
        const std::string stopAt = (!_state.rootPath.empty() && IsPathInsideOrEqual(cur, _state.rootPath))
            ? _state.rootPath
            : GetRootAnchorPath(cur);

        for (int guard = 0; guard < 32 && !cur.empty(); ++guard) {
            if (PathsEqual(cur, stopAt)) {
                _expandedFolders.insert(cur);
                break;
            }
            const std::string parent = NormalizePath(_fileSystemApi->GetParentPath(cur));
            if (parent.empty() || PathsEqual(parent, cur)) break;
            _expandedFolders.insert(parent);
            cur = parent;
        }
    }

    void ContentBrowserViewModel::UpdateNavigationFlags() {
        _state.canGoBack = !_backStack.empty();
        _state.canGoForward = !_forwardStack.empty();

        if (!_fileSystemApi || _state.currentPath.empty()) {
            _state.canGoUp = false;
            return;
        }

        if (_state.restrictToProjectRoot && !_state.rootPath.empty() && PathsEqual(_state.currentPath, _state.rootPath)) {
            _state.canGoUp = false;
            return;
        }

        const std::string parent = NormalizePath(_fileSystemApi->GetParentPath(_state.currentPath));
        _state.canGoUp = !parent.empty() && !PathsEqual(parent, _state.currentPath);
    }

    const std::vector<FileEntry>& ContentBrowserViewModel::GetCachedSubDirectories(const std::string& dirPath) {
        auto it = _subDirCache.find(dirPath);
        if (it != _subDirCache.end()) {
            return it->second;
        }
        std::vector<FileEntry> dirs = _fileSystemApi ? _fileSystemApi->GetSubDirectories(dirPath) : std::vector<FileEntry>{};
        auto [inserted, _] = _subDirCache.emplace(dirPath, std::move(dirs));
        return inserted->second;
    }

    bool ContentBrowserViewModel::GetCachedHasSubDirectories(const std::string& dirPath) {
        auto it = _hasChildrenCache.find(dirPath);
        if (it != _hasChildrenCache.end()) {
            return it->second;
        }
        const bool has = _fileSystemApi && _fileSystemApi->HasSubDirectories(dirPath, _state.showHiddenFiles);
        _hasChildrenCache.emplace(dirPath, has);
        return has;
    }

    std::string ContentBrowserViewModel::NormalizePath(const std::string& rawPath) {
        if (rawPath.empty()) return "";
        std::string p = rawPath;
        std::replace(p.begin(), p.end(), '\\', '/');

        // Strip trailing slashes except root ("/" or "C:/")
        while (p.size() > 1 && p.back() == '/') {
            if (p.size() == 3 && p[1] == ':') break;
            p.pop_back();
        }
        // Ensure bare Windows drive "C:" becomes "C:/"
        if (p.size() == 2 && p[1] == ':') {
            p.push_back('/');
        }
        return p;
    }

    bool ContentBrowserViewModel::IsPathInsideOrEqual(const std::string& path, const std::string& root) {
        if (root.empty() || path.empty()) return false;
#ifdef _WIN32
        const std::string p = ToLowerStr(path);
        const std::string r = ToLowerStr(root);
#else
        const std::string& p = path;
        const std::string& r = root;
#endif
        if (p == r) return true;
        if (p.size() <= r.size()) return false;
        if (p.compare(0, r.size(), r) != 0) return false;
        return r.back() == '/' || p[r.size()] == '/';
    }

    bool ContentBrowserViewModel::PathsEqual(const std::string& a, const std::string& b) {
#ifdef _WIN32
        return ToLowerStr(a) == ToLowerStr(b);
#else
        return a == b;
#endif
    }

    uint64_t ContentBrowserViewModel::HashPath(const std::string& path) {
        // FNV-1a 64-bit hash for stable ImGui TreeRow IDs
        uint64_t hash = 14695981039346656037ULL;
        for (unsigned char c : path) {
            hash ^= static_cast<uint64_t>(c);
            hash *= 1099511628211ULL;
        }
        return hash;
    }
}
