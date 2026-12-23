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
#include "Editor/Widgets/New/Core/UiCallback.h"
#include "Editor/Widgets/New/Core/UiText.h"
#include "Editor/Widgets/New/Core/UiTypes.h"
#include <string_view>

namespace Syn::UI
{
    struct MediaTransportProps {
        std::string_view id{};
        bool isPlaying = false;
        bool isLooping = false;
        bool isMuted = false;
        float volume = 1.0f;
        float playbackSpeed = 1.0f;
        bool showVolume = true;
        bool showStepButtons = true;
        bool showSettingsButton = false;
        UiSpan<std::string_view> leftMetaPills{};

        UiAction onTogglePlay{};
        UiAction onStop{};
        UiAction onStepBackward{};
        UiAction onStepForward{};
        UiFn<void(bool)> onToggleLoop{};
        UiFn<void(bool)> onToggleMute{};
        UiFn<void(float)> onVolumeChange{};
        UiFn<void(float)> onSpeedChange{};
        UiAction onSettingsClick{};
    };

    class MediaTransportBarWidget {
    public:
        static void operator()(const MediaTransportProps& props);
    };

    inline constexpr MediaTransportBarWidget MediaTransportBar{};
}
