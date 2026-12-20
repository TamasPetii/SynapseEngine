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

#include "TextureHierarchyViewModel.h"
#include <algorithm>
#include <cctype>

namespace Syn {
    namespace {
        std::string ToLowerStr(std::string_view input) {
            std::string out(input);
            std::transform(out.begin(), out.end(), out.begin(),
                [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return out;
        }
    }

    TextureHierarchyViewModel::TextureHierarchyViewModel(ITextureApi* textureApi)
        : _textureApi(textureApi)
    {}

    void TextureHierarchyViewModel::SyncWithEngine() {
        if (!_textureApi) return;

        const uint64_t currentVersion = _textureApi->GetVersion();
        const uint32_t currentSelection = _textureApi->GetSelectedTexture();

        if (currentVersion != _lastEngineVersion || _isDirty) {
            RebuildList();
            _lastEngineVersion = currentVersion;
            _isDirty = false;
        }

        if (_state.selectedTexture != currentSelection) {
            _state.selectedTexture = currentSelection;
        }
    }

    void TextureHierarchyViewModel::Dispatch(const TextureHierarchyIntent& intent) {
        std::visit([this](auto&& arg) {
            using T = std::decay_t<decltype(arg)>;

            if constexpr (std::is_same_v<T, TextureSelectIntent>) {
                if (_textureApi) {
                    _textureApi->SetSelectedTexture(arg.textureId);
                    _state.selectedTexture = arg.textureId;
                }
            }
            else if constexpr (std::is_same_v<T, TextureSetSearchQueryIntent>) {
                if (_state.searchQuery != arg.query) {
                    _state.searchQuery = arg.query;
                    _isDirty = true;
                }
            }
            else if constexpr (std::is_same_v<T, TextureRefreshIntent>) {
                _isDirty = true;
            }
            else if constexpr (std::is_same_v<T, TextureSetViewModeIntent>) {
                _state.viewMode = arg.mode;
            }
            else if constexpr (std::is_same_v<T, TextureSetThumbnailSizeIntent>) {
                _state.thumbnailSize = std::clamp(arg.size, 56.0f, 160.0f);
            }
            else if constexpr (std::is_same_v<T, TextureSetSortModeIntent>) {
                if (_state.sortMode != arg.mode) {
                    _state.sortMode = arg.mode;
                    _isDirty = true;
                }
            }
        }, intent);
    }

    void TextureHierarchyViewModel::RebuildList() {
        if (!_textureApi) return;

        _state.filteredNodes.clear();
        const auto allTextures = _textureApi->GetAllTextures();
        _state.totalCount = static_cast<uint32_t>(allTextures.size());

        const std::string searchLower = ToLowerStr(_state.searchQuery);

        for (const auto& tex : allTextures) {
            if (!searchLower.empty()) {
                const std::string nameLower = ToLowerStr(tex.name);
                const std::string pathLower = ToLowerStr(tex.path);
                if (nameLower.find(searchLower) == std::string::npos &&
                    pathLower.find(searchLower) == std::string::npos) {
                    continue;
                }
            }

            TextureNode node;
            node.id = tex.id;
            node.name = tex.name;
            node.path = tex.path;
            node.handle = tex.handle;
            node.width = tex.width;
            node.height = tex.height;
            node.mipLevels = tex.mipLevels;
            node.format = tex.format;
            node.gpuMemoryBytes = tex.gpuMemoryBytes;
            node.isCompressed = tex.isCompressed;
            _state.filteredNodes.push_back(std::move(node));
        }

        std::sort(_state.filteredNodes.begin(), _state.filteredNodes.end(),
            [mode = _state.sortMode](const TextureNode& a, const TextureNode& b) {
                switch (mode) {
                    case TextureSortMode::NameAsc:
                        return ToLowerStr(a.name) < ToLowerStr(b.name);
                    case TextureSortMode::NameDesc:
                        return ToLowerStr(a.name) > ToLowerStr(b.name);
                    case TextureSortMode::IdAsc:
                        return a.id < b.id;
                    case TextureSortMode::IdDesc:
                        return a.id > b.id;
                    case TextureSortMode::ResolutionDesc: {
                        const uint64_t pixA = static_cast<uint64_t>(a.width) * a.height;
                        const uint64_t pixB = static_cast<uint64_t>(b.width) * b.height;
                        return (pixA != pixB) ? (pixA > pixB) : (ToLowerStr(a.name) < ToLowerStr(b.name));
                    }
                    case TextureSortMode::MemoryDesc:
                        return (a.gpuMemoryBytes != b.gpuMemoryBytes)
                            ? (a.gpuMemoryBytes > b.gpuMemoryBytes)
                            : (ToLowerStr(a.name) < ToLowerStr(b.name));
                    default:
                        return a.id < b.id;
                }
            });
    }
}
