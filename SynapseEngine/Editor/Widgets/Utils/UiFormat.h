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
#include <glm/glm.hpp>
#include <string>

namespace Syn::UI
{
    std::string FormatBytes(uint64_t bytes);
    std::string FormatBytesOrDash(uint64_t bytes);
    std::string FormatExactBytes(uint64_t bytes);

    std::string FormatCompactCount(uint64_t value);
    std::string FormatExactCount(uint64_t value);

    std::string FormatPercent(uint64_t part, uint64_t whole);
    std::string FormatPercent(double pct);

    std::string FormatMs(double ms, int precision = 3);
    std::string FormatDuration(float seconds);
    std::string FormatTimecode(float seconds, bool showMs = false);

    std::string FormatSampleRate(uint32_t hz);
    std::string FormatChannels(uint32_t channels, bool verbose = false);
    float LinearToDb(float amplitude);
    std::string FormatDb(float amplitude, bool dbfs = false);

    std::string FormatAspectRatio(uint32_t width, uint32_t height);
    std::string FormatBitrate(int64_t bps);
    std::string FormatVec3Extent(const glm::vec3& min, const glm::vec3& max);
}
