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

#include "SegmentedTabs.h"
#include <algorithm>

namespace Syn::UI
{
    float SegmentedTabsBase::ComputeTabWidth(size_t count) {
        if (count == 0) return 0.0f;

        const float totalSpacing = ImGui::GetStyle().ItemSpacing.x * static_cast<float>(count - 1);
        return std::max(24.0f, (ImGui::GetContentRegionAvail().x - totalSpacing) / static_cast<float>(count));
    }
}
