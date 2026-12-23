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
#include <string>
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

    struct MediaPlayerHeaderProps {
        std::string_view id{};
        bool hasMedia = false;
        const char* mediaIcon = Icon::None;
        UiText title{};
        UiText emptyTitle{};
        UiSpan<std::string> metaPills{};

        std::string_view timecode{};
        bool isPlaying = false;
        bool isLooping = false;
        float playbackSpeed = 1.0f;
        bool disablePlaybackOptionsWhenEmpty = false;

        bool showVolume = false;
        bool isMuted = false;
        float volume = 1.0f;

        bool fitActive = false;
        bool disableFitWhenEmpty = false;

        UiText jumpStartTip{};
        UiText skipBackTip{};
        UiText playTip{};
        UiText pauseTip{};
        UiText stopTip{};
        UiText skipForwardTip{};
        UiText endActionTip{};
        UiText loopOnTip{};
        UiText loopOffTip{};
        UiText speedTip{};
        UiText fitTip{};
        UiText settingsTip{};

        UiAction onJumpStart{};
        UiAction onSkipBack{};
        UiAction onTogglePlay{};
        UiAction onStop{};
        UiAction onSkipForward{};
        UiAction onEndAction{};
        UiAction onToggleLoop{};
        UiFn<void(float)> onSpeedChange{};
        UiAction onToggleMute{};
        UiFn<void(float)> onVolumeChange{};
        UiAction onFitClick{};
        UiAction onSettingsClick{};
    };

    class MediaTransportBarWidget {
    public:
        static void operator()(const MediaTransportProps& props);
    };

    class MediaPlayerHeaderWidget {
    public:
        static void operator()(const MediaPlayerHeaderProps& props);
    };

    inline constexpr MediaTransportBarWidget MediaTransportBar{};
    inline constexpr MediaPlayerHeaderWidget MediaPlayerHeader{};
}
