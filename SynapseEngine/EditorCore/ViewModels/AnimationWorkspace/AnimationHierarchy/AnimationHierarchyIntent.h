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
#include "AnimationHierarchyState.h"
#include <string>
#include <variant>
#include <cstdint>

namespace Syn {
    struct AnimationHierarchySelectIntent {
        uint32_t animationId;
        int32_t descriptorIndex;
    };

    struct AnimationHierarchyToggleExpandIntent {
        uint32_t animationId;
        int32_t descriptorIndex;
        bool expand;
    };

    struct AnimationHierarchyExpandAllNodesIntent {};
    struct AnimationHierarchyCollapseAllNodesIntent {};

    struct AnimationHierarchySetSearchIntent {
        std::string query;
    };

    struct AnimationHierarchySetNodeSearchIntent {
        std::string query;
    };

    struct AnimationHierarchySetViewModeIntent {
        AnimationViewMode mode;
    };

    struct AnimationHierarchySetThumbnailSizeIntent {
        float size;
    };

    struct AnimationHierarchySetSortModeIntent {
        AnimationSortMode mode;
    };

    struct AnimationHierarchyRefreshIntent {};

    using AnimationHierarchyIntent = std::variant<
        AnimationHierarchySelectIntent,
        AnimationHierarchyToggleExpandIntent,
        AnimationHierarchyExpandAllNodesIntent,
        AnimationHierarchyCollapseAllNodesIntent,
        AnimationHierarchySetSearchIntent,
        AnimationHierarchySetNodeSearchIntent,
        AnimationHierarchySetViewModeIntent,
        AnimationHierarchySetThumbnailSizeIntent,
        AnimationHierarchySetSortModeIntent,
        AnimationHierarchyRefreshIntent
    >;
}
