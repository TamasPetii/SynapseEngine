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
#include <cstdint>
#include <imgui.h>
#include <string>
#include <string_view>
#include <utility>

namespace Syn::UI
{
    struct RangeScrollbarProps {
        std::string_view id{};
        float leftX = 0.0f;
        float width = 100.0f;
        float y = 0.0f;
        float height = 18.0f;

        float fullMin = 0.0f;
        float fullMax = 1.0f;
        float viewStart = 0.0f;
        float viewEnd = 1.0f;
        float minSpan = 0.05f;
        std::string centerLabel{};

        UiFn<void(float newStart, float newEnd)> onChange{};
    };

    struct PlayheadOverlayProps {
        float x = 0.0f;
        float clipMinX = 0.0f;
        float clipMaxX = 0.0f;
        float topY = 0.0f;
        float botY = 0.0f;
    };

    struct WaveformCanvasProps {
        std::string_view id{};
        float height = 160.0f;
        float duration = 1.0f;
        float currentTime = 0.0f;
        float viewStart = 0.0f;
        float viewEnd = 1.0f;
        bool stereoSplit = false;
        bool showLevelMeter = true;
        bool showDbGuides = true;

        float liveLevelLeft = 0.0f;
        float liveLevelRight = 0.0f;
        float peakHoldLeft = 0.0f;
        float peakHoldRight = 0.0f;

        UiFn<std::pair<float, float>(float t0, float t1, int channelFilter)> sampleRange{};
        UiFn<void(float newStart, float newEnd)> onViewRangeChange{};
        UiFn<void(float time)> onSeek{};
        UiAction onDoubleClick{};
    };

    struct VideoStageProps {
        std::string_view id{};
        float height = 180.0f;
        ImTextureID frame = 0;
        uint32_t width = 0;
        uint32_t heightPx = 0;
        double frameRate = 0.0;
        uint64_t decodedFrameIndex = 0;

        float currentTime = 0.0f;
        float duration = 0.0f;
        bool fillViewport = false;
        bool showSafeGuides = false;
        bool showFrameHud = true;
        bool canSeek = true;
        UiText decodingText{};

        UiFn<void(float time)> onSeek{};
        UiAction onDoubleClick{};
    };

    class RangeScrollbarWidget {
    public:
        static bool operator()(const RangeScrollbarProps& props);

    private:
        struct DragState {
            int mode = 0;
            float startMouseX = 0.0f;
            float startViewStart = 0.0f;
            float startViewEnd = 0.0f;
        };

        static DragState& GetDragState(std::string_view id);
    };

    class PlayheadOverlayWidget {
    public:
        static void operator()(const PlayheadOverlayProps& props);
    };

    class WaveformCanvasWidget {
    public:
        static void operator()(const WaveformCanvasProps& props);

    private:
        struct InteractionState {
            bool isScrubbing = false;
            bool isPanning = false;
            float panStartMouseX = 0.0f;
            float panStartViewStart = 0.0f;
            float panStartViewEnd = 1.0f;
        };

        static InteractionState& GetState(std::string_view id);
        static void RenderLevelMeter(const WaveformCanvasProps& props, float leftX, float width, float topY, float height, float rulerH);
    };

    class VideoStageWidget {
    public:
        static void operator()(const VideoStageProps& props);

    private:
        static bool& GetScrubState(std::string_view id);
        static void RenderScrubber(const VideoStageProps& props, float leftX, float width, float topY, float height);
    };

    inline constexpr RangeScrollbarWidget RangeScrollbar{};
    inline constexpr PlayheadOverlayWidget PlayheadOverlay{};
    inline constexpr WaveformCanvasWidget WaveformCanvas{};
    inline constexpr VideoStageWidget VideoStage{};
}
