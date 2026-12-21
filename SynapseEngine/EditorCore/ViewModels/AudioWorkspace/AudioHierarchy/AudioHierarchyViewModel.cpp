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

#include "AudioHierarchyViewModel.h"
#include "Editor/Manager/EditorIcons.h"
#include "Engine/Manager/PreviewManager.h"
#include <algorithm>
#include <cctype>

namespace Syn {
    namespace {
        std::string ToLowerStr(const std::string& s) {
            std::string out = s;
            std::transform(out.begin(), out.end(), out.begin(),
                [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return out;
        }
    }

    AudioHierarchyViewModel::AudioHierarchyViewModel(IAudioApi* audioApi, IPreviewApi* previewApi)
        : _audioApi(audioApi), _previewApi(previewApi)
    {}

    void AudioHierarchyViewModel::SyncWithEngine() {
        if (!_audioApi) return;

        if (_previewApi) {
            _state.atlasHandle = _previewApi->GetAtlasHandle();
        }

        const uint64_t currentVersion = _audioApi->GetVersion();
        const uint32_t currentSelection = _audioApi->GetSelected();

        if (currentVersion != _lastEngineVersion || _isDirty) {
            RebuildList();
            _lastEngineVersion = currentVersion;
            _isDirty = false;
        }

        if (_previewApi) {
            for (auto& node : _state.filteredNodes) {
                if (_previewApi->HasPreview(PreviewResourceType::Audio, node.id)) {
                    node.hasPreview = true;
                    _previewApi->GetPreviewUVs(PreviewResourceType::Audio, node.id, node.uv0, node.uv1);
                }
            }
        }

        if (_state.selectedAudioId != currentSelection) {
            _state.selectedAudioId = currentSelection;
        }
    }

    void AudioHierarchyViewModel::Dispatch(const AudioHierarchyIntent& intent) {
        std::visit([this](auto&& arg) {
            using T = std::decay_t<decltype(arg)>;

            if constexpr (std::is_same_v<T, AudioHierarchySelectIntent>) {
                if (_audioApi) {
                    _audioApi->SetSelected(arg.audioId);
                }
            }
            else if constexpr (std::is_same_v<T, AudioHierarchyPlayIntent>) {
                if (_audioApi && arg.audioId != INVALID_AUDIO_ID) {
                    _audioApi->SetSelected(arg.audioId);
                    _audioApi->Stop();
                    _audioApi->Play();
                }
            }
            else if constexpr (std::is_same_v<T, AudioHierarchySetSearchIntent>) {
                if (_state.searchQuery != arg.query) {
                    _state.searchQuery = arg.query;
                    _isDirty = true;
                }
            }
            else if constexpr (std::is_same_v<T, AudioHierarchyRefreshIntent>) {
                _isDirty = true;
            }
            else if constexpr (std::is_same_v<T, AudioHierarchySetViewModeIntent>) {
                _state.viewMode = arg.mode;
            }
            else if constexpr (std::is_same_v<T, AudioHierarchySetSortModeIntent>) {
                if (_state.sortMode != arg.mode) {
                    _state.sortMode = arg.mode;
                    _isDirty = true;
                }
            }
            else if constexpr (std::is_same_v<T, AudioHierarchySetThumbnailSizeIntent>) {
                _state.thumbnailSize = std::clamp(arg.size, 56.0f, 160.0f);
            }
        }, intent);
    }

    void AudioHierarchyViewModel::RebuildList() {
        if (!_audioApi) return;

        _state.filteredNodes.clear();
        auto allAudios = _audioApi->GetAllAudios();

        const std::string searchLower = ToLowerStr(_state.searchQuery);

        for (const auto& audio : allAudios) {
            const std::string nameLower = ToLowerStr(audio.name);
            const std::string pathLower = ToLowerStr(audio.path);
            const std::string extLower = ToLowerStr(audio.extension);

            if (searchLower.empty() ||
                nameLower.find(searchLower) != std::string::npos ||
                pathLower.find(searchLower) != std::string::npos ||
                extLower.find(searchLower) != std::string::npos)
            {
                AudioHierarchyNode node;
                node.id = audio.id;
                node.name = audio.name;
                node.path = audio.path;
                node.extension = audio.extension;
                node.icon = SYN_ICON_AUDIO;
                node.channels = audio.channels;
                node.sampleRate = audio.sampleRate;
                node.durationSeconds = audio.durationSeconds;
                node.memoryBytes = audio.memoryBytes;
                _state.filteredNodes.push_back(std::move(node));
            }
        }

        std::sort(_state.filteredNodes.begin(), _state.filteredNodes.end(),
            [mode = _state.sortMode](const AudioHierarchyNode& a, const AudioHierarchyNode& b) {
                switch (mode) {
                    case AudioSortMode::NameAsc:        return ToLowerStr(a.name) < ToLowerStr(b.name);
                    case AudioSortMode::NameDesc:       return ToLowerStr(a.name) > ToLowerStr(b.name);
                    case AudioSortMode::DurationDesc:
                        if (a.durationSeconds != b.durationSeconds) return a.durationSeconds > b.durationSeconds;
                        return ToLowerStr(a.name) < ToLowerStr(b.name);
                    case AudioSortMode::SampleRateDesc:
                        if (a.sampleRate != b.sampleRate) return a.sampleRate > b.sampleRate;
                        return ToLowerStr(a.name) < ToLowerStr(b.name);
                    case AudioSortMode::MemoryDesc:
                        if (a.memoryBytes != b.memoryBytes) return a.memoryBytes > b.memoryBytes;
                        return ToLowerStr(a.name) < ToLowerStr(b.name);
                    case AudioSortMode::IdAsc:          return a.id < b.id;
                    case AudioSortMode::IdDesc:         return a.id > b.id;
                    default:                            return a.id < b.id;
                }
            });
    }
}