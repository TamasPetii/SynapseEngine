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
#include <string>
#include <vector>
#include <cstdint>
#include "EditorCore/Types/TextureHandle.h"

namespace Syn {
    enum class TextureViewMode : uint8_t {
        Grid = 0,
        List
    };

    enum class TextureSortMode : uint8_t {
        NameAsc = 0,
        NameDesc,
        IdAsc,
        IdDesc,
        ResolutionDesc,
        MemoryDesc
    };

    struct TextureNode {
        uint32_t id = 0xFFFFFFFF;
        std::string name;
        std::string path;
        TextureHandle handle = InvalidTextureHandle;
        uint32_t width = 0;
        uint32_t height = 0;
        uint32_t mipLevels = 1;
        uint32_t format = 0;
        uint64_t gpuMemoryBytes = 0;
        bool isCompressed = false;
    };

    struct TextureHierarchyState {
        std::vector<TextureNode> filteredNodes;
        uint32_t totalCount = 0;
        uint32_t selectedTexture = 0xFFFFFFFF;
        std::string searchQuery;
        TextureViewMode viewMode = TextureViewMode::Grid;
        TextureSortMode sortMode = TextureSortMode::NameAsc;
        float thumbnailSize = 96.0f;
    };
}
