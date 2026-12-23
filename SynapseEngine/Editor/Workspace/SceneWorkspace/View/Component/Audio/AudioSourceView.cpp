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

#include "AudioSourceView.h"
#include "Editor/Widgets/New/UiWidgets.h"

namespace Syn
{
    void AudioSourceView::Draw(AudioSourceViewModel& vm) {
        AudioSourceState state = vm.GetState();
        if (!state.hasComponent) return;

        UI::PropertyCard({
            .title = keys.inspector.audio_source.card,
            .icon  = UI::Icon::Audio,
        }, [&](UI::PropertyScope& g) {
            g.DragInt({
                .label    = keys.inspector.audio_source.sound_index,
                .value    = static_cast<int>(state.soundIndex),
                .speed    = 1.0f,
                .min      = 0,
                .max      = 10000,
                .onChange = [&](int v) { vm.Dispatch(SetAudioSourceSoundIndexIntent{ static_cast<uint32_t>(v) }); },
            });

            g.Separator();

            g.Checkbox({
                .label    = keys.inspector.audio_source.play,
                .value    = state.play,
                .onChange = [&](bool v) { vm.Dispatch(SetAudioSourcePlayIntent{ v }); },
            });

            g.Checkbox({
                .label    = keys.inspector.audio_source.loop,
                .value    = state.loop,
                .onChange = [&](bool v) { vm.Dispatch(SetAudioSourceLoopIntent{ v }); },
            });

            g.Checkbox({
                .label    = keys.inspector.audio_source.spatialized,
                .value    = state.isSpatialized,
                .onChange = [&](bool v) { vm.Dispatch(SetAudioSourceIsSpatializedIntent{ v }); },
            });

            g.Separator();

            g.DragFloat({
                .label         = keys.inspector.audio_source.volume,
                .value         = state.volume,
                .speed         = 0.01f,
                .min           = 0.0f,
                .max           = 1.0f,
                .format        = "%.2f",
                .onChange      = [&](float v) { vm.Dispatch(SetAudioSourceVolumeIntent{ v, true }); },
                .onDeactivated = [&](float v) { vm.Dispatch(SetAudioSourceVolumeIntent{ v, false }); },
            });

            g.DragFloat({
                .label         = keys.inspector.audio_source.pitch,
                .value         = state.pitch,
                .speed         = 0.01f,
                .min           = 0.1f,
                .max           = 3.0f,
                .format        = "%.2f",
                .onChange      = [&](float v) { vm.Dispatch(SetAudioSourcePitchIntent{ v, true }); },
                .onDeactivated = [&](float v) { vm.Dispatch(SetAudioSourcePitchIntent{ v, false }); },
            });

            g.DragFloat({
                .label         = keys.inspector.audio_source.min_distance,
                .value         = state.minDistance,
                .speed         = 0.1f,
                .min           = 0.0f,
                .max           = 10000.0f,
                .format        = "%.2f",
                .onChange      = [&](float v) { vm.Dispatch(SetAudioSourceMinDistanceIntent{ v, true }); },
                .onDeactivated = [&](float v) { vm.Dispatch(SetAudioSourceMinDistanceIntent{ v, false }); },
            });

            g.DragFloat({
                .label         = keys.inspector.audio_source.max_distance,
                .value         = state.maxDistance,
                .speed         = 0.1f,
                .min           = 0.0f,
                .max           = 10000.0f,
                .format        = "%.2f",
                .onChange      = [&](float v) { vm.Dispatch(SetAudioSourceMaxDistanceIntent{ v, true }); },
                .onDeactivated = [&](float v) { vm.Dispatch(SetAudioSourceMaxDistanceIntent{ v, false }); },
            });
        });
    }
}
