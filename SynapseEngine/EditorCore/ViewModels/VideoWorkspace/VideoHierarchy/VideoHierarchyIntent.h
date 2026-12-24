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
#include "VideoHierarchyState.h"
#include <string>
#include <variant>
#include <cstdint>

namespace Syn {
    struct VideoHierarchySelectIntent { uint32_t videoId; };
    struct VideoHierarchyPlayIntent { uint32_t videoId; };
    struct VideoHierarchyPauseIntent { uint32_t videoId; };
    struct VideoHierarchySetSearchIntent { std::string query; };
    struct VideoHierarchyRefreshIntent {};
    struct VideoHierarchySetViewModeIntent { VideoViewMode mode; };
    struct VideoHierarchySetSortModeIntent { VideoSortMode mode; };
    struct VideoHierarchySetThumbnailSizeIntent { float size; };
    struct VideoHierarchyOpenFileDialogIntent {};
    struct VideoHierarchyLoadUrlIntent { std::string url; };

    using VideoHierarchyIntent = std::variant<
        VideoHierarchySelectIntent,
        VideoHierarchyPlayIntent,
        VideoHierarchyPauseIntent,
        VideoHierarchySetSearchIntent,
        VideoHierarchyRefreshIntent,
        VideoHierarchySetViewModeIntent,
        VideoHierarchySetSortModeIntent,
        VideoHierarchySetThumbnailSizeIntent,
        VideoHierarchyOpenFileDialogIntent,
        VideoHierarchyLoadUrlIntent
    >;
}
