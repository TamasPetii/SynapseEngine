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
#include "EditorCore/ViewModels/AnimationWorkspace/AnimationSequencer/AnimationSequencerViewModel.h"
#include <cstdint>
#include <vector>

namespace Syn {
    class AnimationSequencerView : public IView<AnimationSequencerViewModel> {
    public:
        void Draw(AnimationSequencerViewModel& vm) override;

    private:
        struct FlatTimelineRow {
            uint32_t trackIndex = 0;
            AnimationChannelType channel = AnimationChannelType::None; // None = bone group header
        };

        void RenderTransportBar(AnimationSequencerViewModel& vm, const AnimationSequencerState& state);
        void RenderTimelineArea(AnimationSequencerViewModel& vm, const AnimationSequencerState& state, float height);
        void RenderRangeScrollbar(const AnimationSequencerState& state, float leftX, float width, float y, float height);
        void ResetViewRange(const AnimationSequencerState& state);

        float FrameToX(float frame, float timelineLeft, float timelineWidth) const;
        float XToFrame(float x, float timelineLeft, float timelineWidth) const;

    private:
        bool _cardState = true;
        uint32_t _lastAnimationId = INVALID_ANIMATION_ID;

        float _leftPaneWidth = 210.0f;
        float _viewStartFrame = 0.0f;
        float _viewEndFrame = 100.0f;
        float _scrollY = 0.0f;

        bool _isScrubbing = false;
        bool _isPanning = false;
        float _panStartMouseX = 0.0f;
        float _panStartViewStart = 0.0f;
        float _panStartViewEnd = 0.0f;

        // Interactive keyframe drag state
        bool _isDraggingKey = false;
        AnimationKeyframeSelection _dragKey{};
        int32_t _dragPreviewFrame = 0;

        // Bottom range scrollbar drag state
        int _rangeDragMode = 0; // 0 = none, 1 = pan body, 2 = left grip, 3 = right grip
        float _rangeDragStartMouseX = 0.0f;
        float _rangeDragStartViewStart = 0.0f;
        float _rangeDragStartViewEnd = 0.0f;

        // Context menu target
        int32_t _ctxTrackIndex = -1;
        AnimationChannelType _ctxChannel = AnimationChannelType::None;
        int32_t _ctxKeyIndex = -1;
        int32_t _ctxFrame = 0;
    };
}
