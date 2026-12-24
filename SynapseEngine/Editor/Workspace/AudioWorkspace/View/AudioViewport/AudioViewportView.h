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
#include "EditorCore/ViewModels/AudioWorkspace/AudioViewport/AudioViewportViewModel.h"
#include <cstdint>

namespace Syn
{
    enum class WaveformDisplayMode : uint8_t {
        Mirrored,
        StereoSplit
    };

    class AudioViewportView : public IView<AudioViewportViewModel>
    {
    public:
        void Draw(AudioViewportViewModel& vm) override;

    private:
        void DrawSettingsPopup(const AudioViewportState& state);
        void ResetViewRange(const AudioViewportState& state);

    private:
        uint32_t _lastAudioId = INVALID_AUDIO_ID;
        float _viewStartTime = 0.0f;
        float _viewEndTime = 1.0f;

        WaveformDisplayMode _displayMode = WaveformDisplayMode::Mirrored;
        bool _showLevelMeter = true;
        bool _showDbGuides = true;
        float _skipStepSeconds = 5.0f;
    };
}
