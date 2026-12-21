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
#include <string>
#include "EditorCore/Api/IAudioApi.h"
#include "Engine/Audio/Data/Cpu/CpuAudioData.h"

namespace Syn {
    struct AudioViewportState {
        uint32_t activeAudioId = INVALID_AUDIO_ID;
        std::string audioName;
        std::string extension;
        const CpuAudioData* currentAudioData = nullptr;

        bool isPlaying = false;
        float currentTime = 0.0f;
        float duration = 0.0f;

        float volume = 1.0f;
        bool isMuted = false;
        float playbackSpeed = 1.0f;
        bool isLooping = false;

        // Real-time instantaneous meter levels (0.0 .. 1.0 linear RMS/peak around playhead)
        float liveLevelLeft = 0.0f;
        float liveLevelRight = 0.0f;
        float peakHoldLeft = 0.0f;
        float peakHoldRight = 0.0f;
    };
}