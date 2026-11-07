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
#include "LightUsdLoader.h"

#include <cstddef>
#include <cstdint>
#include <optional>

namespace lightusd::tydra { class RenderScene; }
namespace tf { class Executor; }

namespace Syn
{
    inline constexpr uint32_t RawInvalidIndex = UINT32_MAX;

    template<typename TContainer>
    bool IsValidIndex(int64_t index, const TContainer& container) noexcept
    {
        return index >= 0 && static_cast<size_t>(index) < container.size();
    }

    bool CanAllocateRawIndex(size_t currentSize, const char* label);

    class TydraToRawConverter
    {
    public:
        explicit TydraToRawConverter(const UsdImportConfig& config) : m_config(config) {}

        std::optional<RawModel> Convert(const lightusd::tydra::RenderScene& scene, tf::Executor& executor) const;

    private:
        const UsdImportConfig& m_config;
    };
}
