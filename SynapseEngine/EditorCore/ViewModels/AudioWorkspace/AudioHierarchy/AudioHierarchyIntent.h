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
#include "AudioHierarchyState.h"
#include <string>
#include <variant>
#include <cstdint>

namespace Syn {
    struct AudioHierarchySelectIntent { uint32_t audioId; };
    struct AudioHierarchyPlayIntent { uint32_t audioId; };
    struct AudioHierarchySetSearchIntent { std::string query; };
    struct AudioHierarchyRefreshIntent {};
    struct AudioHierarchySetViewModeIntent { AudioViewMode mode; };
    struct AudioHierarchySetSortModeIntent { AudioSortMode mode; };
    struct AudioHierarchySetThumbnailSizeIntent { float size; };

    using AudioHierarchyIntent = std::variant<
        AudioHierarchySelectIntent,
        AudioHierarchyPlayIntent,
        AudioHierarchySetSearchIntent,
        AudioHierarchyRefreshIntent,
        AudioHierarchySetViewModeIntent,
        AudioHierarchySetSortModeIntent,
        AudioHierarchySetThumbnailSizeIntent
    >;
}