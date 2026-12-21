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
#include <cstdint>
#include <vector>
#include <string>
#include "IApi.h"
#include "Engine/Audio/Data/Cpu/CpuAudioData.h"

namespace Syn
{
    constexpr uint32_t INVALID_AUDIO_ID = 0xFFFFFFFF;

    struct AudioItemData {
        uint32_t id = INVALID_AUDIO_ID;
        std::string name;
        std::string path;
        std::string extension;
        uint32_t channels = 0;
        uint32_t sampleRate = 0;
        float durationSeconds = 0.0f;
        uint64_t memoryBytes = 0;
    };

    struct AudioMetadata {
        uint32_t id = INVALID_AUDIO_ID;
        std::string name;
        std::string path;
        std::string extension;
        uint32_t channels = 0;
        uint32_t sampleRate = 0;
        uint64_t totalFrames = 0;
        float durationSeconds = 0.0f;
        uint64_t pcmMemoryBytes = 0;
        uint64_t waveformMemoryBytes = 0;
        uint32_t waveformResolution = 0;
        float peakAmplitude = 0.0f;
        float rmsAmplitude = 0.0f;
        bool isSpatialized = false;
    };

    class IAudioApi : public IApi {
    public:
        virtual ~IAudioApi() = default;

        virtual std::vector<AudioItemData> GetAllAudios() const = 0;
        virtual uint64_t GetVersion() const = 0;

        virtual void SetSelected(uint32_t audioId) = 0;
        virtual uint32_t GetSelected() const = 0;

        virtual const CpuAudioData* GetAudioCpuData(uint32_t audioId) const = 0;
        virtual bool GetAudioMetadata(uint32_t audioId, AudioMetadata& outMetadata) const = 0;

        virtual void Play() = 0;
        virtual void Pause() = 0;
        virtual void Stop() = 0;
        virtual void SetPlaybackTime(float timeInSeconds) = 0;
        virtual void SetVolume(float volume) = 0;
        virtual void SetMuted(bool muted) = 0;
        virtual void SetPlaybackSpeed(float speed) = 0;
        virtual void SetLooping(bool looping) = 0;

        virtual bool IsPlaying() const = 0;
        virtual float GetPlaybackTime() const = 0;
        virtual float GetDuration() const = 0;
        virtual float GetVolume() const = 0;
        virtual bool IsMuted() const = 0;
        virtual float GetPlaybackSpeed() const = 0;
        virtual bool IsLooping() const = 0;
    };
}