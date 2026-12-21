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
#include "Editor/Workspace/IView.h"
#include "EditorCore/ViewModels/VideoWorkspace/VideoViewport/VideoViewportViewModel.h"
#include <cstdint>

namespace Syn {
    enum class VideoDisplayFitMode : uint8_t {
        AspectFit,
        FillViewport
    };

    class VideoViewportView : public IView<VideoViewportViewModel> {
    public:
        void Draw(VideoViewportViewModel& vm) override;

    private:
        void RenderHeaderBar(VideoViewportViewModel& vm, const VideoViewportState& state);
        void RenderSettingsPopup();
        void RenderVideoStage(VideoViewportViewModel& vm, const VideoViewportState& state, float height);
        void RenderScrubberBar(VideoViewportViewModel& vm, const VideoViewportState& state, float leftX, float width, float topY, float height);

    private:
        bool _cardState = true;
        uint32_t _lastVideoId = INVALID_VIDEO_ID;

        VideoDisplayFitMode _fitMode = VideoDisplayFitMode::AspectFit;
        bool _showSafeGuides = false;
        bool _showFrameHud = true;
        float _skipStepSeconds = 5.0f;

        bool _isScrubbing = false;
    };
}
