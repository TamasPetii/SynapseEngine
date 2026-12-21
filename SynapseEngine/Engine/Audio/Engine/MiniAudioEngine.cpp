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

#include "MiniAudioEngine.h"
#include "Engine/Component/Audio/AudioSourceComponent.h"
#include "Engine/Logger/SynLog.h"
#include <algorithm>

namespace Syn
{
    MiniAudioEngine::~MiniAudioEngine()
    {
        Shutdown();
    }

    void MiniAudioEngine::Init()
    {
        ma_engine_config config = ma_engine_config_init();
        if (ma_engine_init(&config, &_engine) != MA_SUCCESS) {
            Error("Failed to initialize Miniaudio Engine");
            return;
        }
        _isInitialized = true;
    }

    void MiniAudioEngine::Shutdown()
    {
        if (!_isInitialized) return;

        StopAllSounds();
        {
            std::lock_guard lock(_mutex);
            DestroyPreviewLocked();
        }

        ma_engine_uninit(&_engine);
        _isInitialized = false;
    }

    void MiniAudioEngine::SetListenerTransform(const glm::vec3& position, const glm::vec3& forward, const glm::vec3& up)
    {
        if (!_isInitialized) return;

        ma_engine_listener_set_position(&_engine, 0, position.x, position.y, position.z);
        ma_engine_listener_set_direction(&_engine, 0, forward.x, forward.y, forward.z);
        ma_engine_listener_set_world_up(&_engine, 0, up.x, up.y, up.z);
    }

    void MiniAudioEngine::UpdateSound(EntityID entity, const AudioSourceComponent& component, const CpuAudioData& audioData, const glm::vec3& position)
    {
        if (!_isInitialized || audioData.samples.empty()) return;

        std::lock_guard lock(_mutex);

        auto it = _activeSounds.find(entity);
        if (it == _activeSounds.end()) {
            if (!component.play) return;

            ActiveSound& active = _activeSounds[entity];

            ma_audio_buffer_config bufferConfig = ma_audio_buffer_config_init(
                ma_format_f32,
                audioData.channels,
                audioData.totalFrames,
                audioData.samples.data(),
                nullptr
            );
            bufferConfig.sampleRate = audioData.sampleRate;

            if (ma_audio_buffer_init(&bufferConfig, &active.buffer) != MA_SUCCESS) {
                _activeSounds.erase(entity);
                return;
            }

            ma_sound_config soundConfig = ma_sound_config_init();

            soundConfig.pDataSource = &active.buffer;

            if (!component.isSpatialized) {
                soundConfig.flags |= MA_SOUND_FLAG_NO_SPATIALIZATION;
            }

            if (ma_sound_init_ex(&_engine, &soundConfig, &active.sound) != MA_SUCCESS) {
                ma_audio_buffer_uninit(&active.buffer);
                _activeSounds.erase(entity);
                return;
            }

            active.isInitialized = true;

            ma_sound_set_attenuation_model(&active.sound, ma_attenuation_model_linear);
            ma_sound_set_looping(&active.sound, component.loop ? MA_TRUE : MA_FALSE);
            ma_sound_start(&active.sound);

            it = _activeSounds.find(entity);
        }

        auto& active = it->second;

        if (component.play) {
            if (!ma_sound_is_playing(&active.sound)) {
                if (ma_sound_at_end(&active.sound)) {
                    ma_sound_seek_to_pcm_frame(&active.sound, 0);
                }
                ma_sound_start(&active.sound);
            }
        }
        else {
            if (ma_sound_is_playing(&active.sound)) {
                ma_sound_stop(&active.sound);
            }
        }

        ma_sound_set_volume(&active.sound, component.volume);
        ma_sound_set_pitch(&active.sound, component.pitch);
        ma_sound_set_looping(&active.sound, component.loop ? MA_TRUE : MA_FALSE);

        bool isCurrentlySpatialized = (ma_sound_is_spatialization_enabled(&active.sound) == MA_TRUE);

        if (isCurrentlySpatialized != component.isSpatialized) {
            ma_sound_set_spatialization_enabled(&active.sound, component.isSpatialized ? MA_TRUE : MA_FALSE);
        }

        if (component.isSpatialized) {
            ma_sound_set_position(&active.sound, position.x, position.y, position.z);
            ma_sound_set_min_distance(&active.sound, component.minDistance);
            ma_sound_set_max_distance(&active.sound, component.maxDistance);
            ma_sound_set_attenuation_model(&active.sound, ma_attenuation_model_linear);
        }
    }

    void MiniAudioEngine::StopSound(EntityID entity)
    {
        std::lock_guard lock(_mutex);
        auto it = _activeSounds.find(entity);
        if (it != _activeSounds.end()) {
            if (it->second.isInitialized) {
                ma_sound_stop(&it->second.sound);
                ma_sound_uninit(&it->second.sound);
                ma_audio_buffer_uninit(&it->second.buffer);
            }
            _activeSounds.erase(it);
        }
    }

    void MiniAudioEngine::StopAllSounds()
    {
        if (!_isInitialized) return;

        std::lock_guard lock(_mutex);
        for (auto& [entity, active] : _activeSounds) {
            if (active.isInitialized) {
                ma_sound_stop(&active.sound);
                ma_sound_uninit(&active.sound);
                ma_audio_buffer_uninit(&active.buffer);
            }
        }
        _activeSounds.clear();
    }

    void MiniAudioEngine::DestroyPreviewLocked() {
        if (_previewSound.isInitialized) {
            ma_sound_stop(&_previewSound.sound);
            ma_sound_uninit(&_previewSound.sound);
            ma_audio_buffer_uninit(&_previewSound.buffer);
            _previewSound.isInitialized = false;
        }
        _currentPreviewData = nullptr;
    }

    bool MiniAudioEngine::EnsurePreviewInitializedLocked(const CpuAudioData* audioData) {
        if (!_isInitialized || !audioData || audioData->samples.empty() || audioData->sampleRate == 0) {
            return false;
        }

        if (_previewSound.isInitialized) {
            if (_currentPreviewData == audioData) {
                return true;
            }
            DestroyPreviewLocked();
        }

        _currentPreviewData = audioData;

        ma_audio_buffer_config bufferConfig = ma_audio_buffer_config_init(
            ma_format_f32,
            audioData->channels,
            audioData->totalFrames,
            audioData->samples.data(),
            nullptr
        );
        bufferConfig.sampleRate = audioData->sampleRate;

        if (ma_audio_buffer_init(&bufferConfig, &_previewSound.buffer) != MA_SUCCESS) {
            _currentPreviewData = nullptr;
            return false;
        }

        ma_sound_config soundConfig = ma_sound_config_init();
        soundConfig.pDataSource = &_previewSound.buffer;
        soundConfig.flags |= MA_SOUND_FLAG_NO_SPATIALIZATION;

        if (ma_sound_init_ex(&_engine, &soundConfig, &_previewSound.sound) != MA_SUCCESS) {
            ma_audio_buffer_uninit(&_previewSound.buffer);
            _currentPreviewData = nullptr;
            return false;
        }

        _previewSound.isInitialized = true;
        ma_sound_set_volume(&_previewSound.sound, _previewVolume);
        ma_sound_set_pitch(&_previewSound.sound, _previewPitch);
        ma_sound_set_looping(&_previewSound.sound, _previewLooping ? MA_TRUE : MA_FALSE);
        return true;
    }

    void MiniAudioEngine::PreparePreview(const CpuAudioData* audioData) {
        std::lock_guard lock(_mutex);
        EnsurePreviewInitializedLocked(audioData);
    }

    void MiniAudioEngine::PlayPreview(const CpuAudioData* audioData) {
        std::lock_guard lock(_mutex);
        if (!EnsurePreviewInitializedLocked(audioData)) return;

        if (ma_sound_at_end(&_previewSound.sound)) {
            ma_sound_seek_to_pcm_frame(&_previewSound.sound, 0);
        }
        ma_sound_start(&_previewSound.sound);
    }

    void MiniAudioEngine::PausePreview() {
        std::lock_guard lock(_mutex);
        if (_previewSound.isInitialized) {
            ma_sound_stop(&_previewSound.sound);
        }
    }

    void MiniAudioEngine::StopPreview() {
        std::lock_guard lock(_mutex);
        if (_previewSound.isInitialized) {
            ma_sound_stop(&_previewSound.sound);
            ma_sound_seek_to_pcm_frame(&_previewSound.sound, 0);
        }
    }

    void MiniAudioEngine::SetPreviewTime(float time) {
        std::lock_guard lock(_mutex);
        if (_previewSound.isInitialized && _currentPreviewData) {
            const float clamped = std::max(0.0f, time);
            const ma_uint64 rawFrame = static_cast<ma_uint64>(clamped * static_cast<float>(_currentPreviewData->sampleRate));
            const ma_uint64 maxFrame = _currentPreviewData->totalFrames > 0 ? (_currentPreviewData->totalFrames - 1) : 0;
            const ma_uint64 frame = std::min(rawFrame, maxFrame);
            ma_sound_seek_to_pcm_frame(&_previewSound.sound, frame);
        }
    }

    void MiniAudioEngine::SetPreviewVolume(float volume) {
        std::lock_guard lock(_mutex);
        _previewVolume = std::clamp(volume, 0.0f, 2.0f);
        if (_previewSound.isInitialized) {
            ma_sound_set_volume(&_previewSound.sound, _previewVolume);
        }
    }

    void MiniAudioEngine::SetPreviewPitch(float pitch) {
        std::lock_guard lock(_mutex);
        _previewPitch = std::clamp(pitch, 0.1f, 4.0f);
        if (_previewSound.isInitialized) {
            ma_sound_set_pitch(&_previewSound.sound, _previewPitch);
        }
    }

    void MiniAudioEngine::SetPreviewLooping(bool looping) {
        std::lock_guard lock(_mutex);
        _previewLooping = looping;
        if (_previewSound.isInitialized) {
            ma_sound_set_looping(&_previewSound.sound, _previewLooping ? MA_TRUE : MA_FALSE);
        }
    }

    bool MiniAudioEngine::IsPreviewPlaying() const {
        std::lock_guard lock(_mutex);
        if (!_previewSound.isInitialized) return false;
        return ma_sound_is_playing(&_previewSound.sound) == MA_TRUE;
    }

    float MiniAudioEngine::GetPreviewTime() const {
        std::lock_guard lock(_mutex);
        if (!_previewSound.isInitialized || !_currentPreviewData || _currentPreviewData->sampleRate == 0) return 0.0f;

        ma_uint64 cursor = 0;
        ma_sound_get_cursor_in_pcm_frames(&_previewSound.sound, &cursor);
        return static_cast<float>(cursor) / static_cast<float>(_currentPreviewData->sampleRate);
    }

    float MiniAudioEngine::GetPreviewVolume() const {
        std::lock_guard lock(_mutex);
        return _previewVolume;
    }

    float MiniAudioEngine::GetPreviewPitch() const {
        std::lock_guard lock(_mutex);
        return _previewPitch;
    }

    bool MiniAudioEngine::IsPreviewLooping() const {
        std::lock_guard lock(_mutex);
        return _previewLooping;
    }
}