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

#include "AudioPropertiesViewModel.h"

namespace Syn {
    AudioPropertiesViewModel::AudioPropertiesViewModel(IAudioApi* audioApi)
        : _audioApi(audioApi)
    {}

    void AudioPropertiesViewModel::SyncWithEngine() {
        if (!_audioApi) return;

        const uint32_t selectedId = _audioApi->GetSelected();
        const uint64_t version = _audioApi->GetVersion();

        if (_forceRefresh || selectedId != _lastSelectedId || version != _lastEngineVersion) {
            _lastSelectedId = selectedId;
            _lastEngineVersion = version;
            _forceRefresh = false;
            RefreshMetadata();
        }
    }

    void AudioPropertiesViewModel::Dispatch(const AudioPropertiesIntent& intent) {
        std::visit([this](auto&& arg) {
            using T = std::decay_t<decltype(arg)>;
            if constexpr (std::is_same_v<T, AudioPropertiesRefreshIntent>) {
                _forceRefresh = true;
            }
        }, intent);
    }

    void AudioPropertiesViewModel::RefreshMetadata() {
        _state = {};
        if (!_audioApi || _lastSelectedId == INVALID_AUDIO_ID) return;

        AudioMetadata meta;
        if (!_audioApi->GetAudioMetadata(_lastSelectedId, meta)) return;

        _state.hasSelection = true;
        _state.selectedAudioId = _lastSelectedId;
        _state.metadata = std::move(meta);
        _state.cpuData = _audioApi->GetAudioCpuData(_lastSelectedId);
    }
}
