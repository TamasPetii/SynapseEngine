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

#include "AudioApiImpl.h"
#include "Engine/Audio/Engine/IAudioEngine.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>

namespace Syn {
    namespace {
        std::string ExtractUpperExtension(const std::filesystem::path& p) {
            std::string ext = p.extension().string();
            if (!ext.empty() && ext[0] == '.') {
                ext.erase(ext.begin());
            }
            std::transform(ext.begin(), ext.end(), ext.begin(),
                [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
            return ext.empty() ? "PCM" : ext;
        }
    }

    std::vector<AudioItemData> AudioApiImpl::GetAllAudios() const {
        if (!_audioManager) return {};

        std::vector<AudioItemData> result;
        auto paths = _audioManager->GetResourcePaths();

        for (uint32_t i = 0; i < paths.size(); ++i) {
            if (_audioManager->GetEntryState(i) == ResourceState::Ready) {
                std::filesystem::path p(paths[i]);
                AudioItemData item;
                item.id = i;
                item.name = p.filename().string();
                item.path = paths[i];
                item.extension = ExtractUpperExtension(p);

                if (auto res = _audioManager->GetResource(i)) {
                    const CpuAudioData& cpu = res->cpuData;
                    item.channels = cpu.channels;
                    item.sampleRate = cpu.sampleRate;
                    item.durationSeconds = (cpu.sampleRate > 0)
                        ? static_cast<float>(cpu.totalFrames) / static_cast<float>(cpu.sampleRate)
                        : 0.0f;
                    item.memoryBytes =
                        cpu.samples.size() * sizeof(float) +
                        cpu.waveform.size() * sizeof(AudioWaveformChunk);
                }

                result.push_back(std::move(item));
            }
        }
        return result;
    }

    uint64_t AudioApiImpl::GetVersion() const {
        return _audioManager ? _audioManager->GetVersion() : 0;
    }

    void AudioApiImpl::SetSelected(uint32_t audioId) {
        _selectedAudioId = audioId;
    }

    uint32_t AudioApiImpl::GetSelected() const {
        return _selectedAudioId;
    }

    const CpuAudioData* AudioApiImpl::GetAudioCpuData(uint32_t audioId) const {
        if (!_audioManager || audioId == INVALID_AUDIO_ID) return nullptr;

        auto resource = _audioManager->GetResource(audioId);
        if (resource) {
            return &resource->cpuData;
        }

        return nullptr;
    }

    bool AudioApiImpl::GetAudioMetadata(uint32_t audioId, AudioMetadata& outMetadata) const {
        if (!_audioManager || audioId == INVALID_AUDIO_ID) return false;

        auto resource = _audioManager->GetResource(audioId);
        if (!resource) return false;

        auto paths = _audioManager->GetResourcePaths();
        std::string pathStr = (audioId < paths.size()) ? paths[audioId] : "";
        std::filesystem::path p(pathStr);

        const CpuAudioData& cpu = resource->cpuData;
        outMetadata = {};
        outMetadata.id = audioId;
        outMetadata.name = p.filename().string();
        if (outMetadata.name.empty()) {
            outMetadata.name = pathStr.empty() ? ("Audio #" + std::to_string(audioId)) : pathStr;
        }
        outMetadata.path = pathStr;
        outMetadata.extension = ExtractUpperExtension(p);
        outMetadata.channels = cpu.channels;
        outMetadata.sampleRate = cpu.sampleRate;
        outMetadata.totalFrames = cpu.totalFrames;
        outMetadata.durationSeconds = (cpu.sampleRate > 0)
            ? static_cast<float>(cpu.totalFrames) / static_cast<float>(cpu.sampleRate)
            : 0.0f;
        outMetadata.pcmMemoryBytes = cpu.samples.size() * sizeof(float);
        outMetadata.waveformMemoryBytes = cpu.waveform.size() * sizeof(AudioWaveformChunk);
        outMetadata.waveformResolution = static_cast<uint32_t>(cpu.waveform.size());
        outMetadata.isSpatialized = cpu.isSpatialized;

        // Compute peak and RMS once on demand (fast stride for very large buffers)
        if (!cpu.samples.empty()) {
            const size_t n = cpu.samples.size();
            const size_t stride = (n > 2000000) ? (n / 1000000) : 1;
            float peak = 0.0f;
            double sumSq = 0.0;
            size_t count = 0;
            for (size_t i = 0; i < n; i += stride) {
                const float s = std::abs(cpu.samples[i]);
                if (s > peak) peak = s;
                sumSq += static_cast<double>(s) * static_cast<double>(s);
                ++count;
            }
            outMetadata.peakAmplitude = peak;
            outMetadata.rmsAmplitude = (count > 0) ? static_cast<float>(std::sqrt(sumSq / static_cast<double>(count))) : 0.0f;
        }

        return true;
    }

    void AudioApiImpl::Play() {
        if (_selectedAudioId == INVALID_AUDIO_ID) return;
        auto data = GetAudioCpuData(_selectedAudioId);
        if (!data) return;

        if (auto audioEngine = ServiceLocator::Get<IAudioEngine>()) {
            audioEngine->SetPreviewVolume(_isMuted ? 0.0f : _volume);
            audioEngine->SetPreviewPitch(_playbackSpeed);
            audioEngine->SetPreviewLooping(_isLooping);
            audioEngine->PlayPreview(data);
        }
    }

    void AudioApiImpl::Pause() {
        if (auto audioEngine = ServiceLocator::Get<IAudioEngine>()) {
            audioEngine->PausePreview();
        }
    }

    void AudioApiImpl::Stop() {
        if (auto audioEngine = ServiceLocator::Get<IAudioEngine>()) {
            audioEngine->StopPreview();
        }
    }

    void AudioApiImpl::SetPlaybackTime(float timeInSeconds) {
        if (_selectedAudioId == INVALID_AUDIO_ID) return;
        auto data = GetAudioCpuData(_selectedAudioId);
        if (!data) return;

        if (auto audioEngine = ServiceLocator::Get<IAudioEngine>()) {
            audioEngine->PreparePreview(data);
            audioEngine->SetPreviewTime(timeInSeconds);
        }
    }

    void AudioApiImpl::SetVolume(float volume) {
        _volume = std::clamp(volume, 0.0f, 1.5f);
        if (auto audioEngine = ServiceLocator::Get<IAudioEngine>()) {
            audioEngine->SetPreviewVolume(_isMuted ? 0.0f : _volume);
        }
    }

    void AudioApiImpl::SetMuted(bool muted) {
        _isMuted = muted;
        if (auto audioEngine = ServiceLocator::Get<IAudioEngine>()) {
            audioEngine->SetPreviewVolume(_isMuted ? 0.0f : _volume);
        }
    }

    void AudioApiImpl::SetPlaybackSpeed(float speed) {
        _playbackSpeed = std::clamp(speed, 0.25f, 2.0f);
        if (auto audioEngine = ServiceLocator::Get<IAudioEngine>()) {
            audioEngine->SetPreviewPitch(_playbackSpeed);
        }
    }

    void AudioApiImpl::SetLooping(bool looping) {
        _isLooping = looping;
        if (auto audioEngine = ServiceLocator::Get<IAudioEngine>()) {
            audioEngine->SetPreviewLooping(_isLooping);
        }
    }

    bool AudioApiImpl::IsPlaying() const {
        if (auto audioEngine = ServiceLocator::Get<IAudioEngine>()) {
            return audioEngine->IsPreviewPlaying();
        }
        return false;
    }

    float AudioApiImpl::GetPlaybackTime() const {
        if (auto audioEngine = ServiceLocator::Get<IAudioEngine>()) {
            return audioEngine->GetPreviewTime();
        }
        return 0.0f;
    }

    float AudioApiImpl::GetDuration() const {
        if (_selectedAudioId == INVALID_AUDIO_ID) return 0.0f;
        auto data = GetAudioCpuData(_selectedAudioId);

        if (data && data->sampleRate > 0) {
            return static_cast<float>(data->totalFrames) / static_cast<float>(data->sampleRate);
        }
        return 0.0f;
    }

    float AudioApiImpl::GetVolume() const {
        return _volume;
    }

    bool AudioApiImpl::IsMuted() const {
        return _isMuted;
    }

    float AudioApiImpl::GetPlaybackSpeed() const {
        return _playbackSpeed;
    }

    bool AudioApiImpl::IsLooping() const {
        return _isLooping;
    }
}