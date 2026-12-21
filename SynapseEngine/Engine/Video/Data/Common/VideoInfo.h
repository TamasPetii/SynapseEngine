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
#include "Engine/SynApi.h"
#include <cstdint>
#include <string>
#include <vector>
#include <vulkan/vulkan.h>

namespace Syn
{
    struct SYN_API VideoInfo {
        uint32_t width = 0;
        uint32_t height = 0;
        double frameRate = 0.0;
        int64_t duration = 0;          // AV_TIME_BASE (microseconds)
        double timeBase = 0.0;         // stream time_base in seconds per PTS tick
        int64_t bitRate = 0;           // bits per second
        std::string codecName;
        bool isNetworkStream = false;
        VkFormat format = VK_FORMAT_UNDEFINED;
        std::vector<uint8_t> extradata;
    };
}