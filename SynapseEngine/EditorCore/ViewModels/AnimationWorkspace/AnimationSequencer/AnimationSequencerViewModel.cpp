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

#include "AnimationSequencerViewModel.h"
#include <algorithm>
#include <cctype>
#include <cmath>

namespace Syn {
    namespace {
        std::string ToLowerStr(std::string_view input) {
            std::string out(input);
            std::transform(out.begin(), out.end(), out.begin(),
                [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return out;
        }

        int32_t ConvertTicksToFrame(float ticks, float ticksPerSecond, float sampleRate, int32_t maxFrame) {
            const float safeTps = (ticksPerSecond > 1e-4f) ? ticksPerSecond : 1.0f;
            const float seconds = ticks / safeTps;
            const int32_t frame = static_cast<int32_t>(std::lround(seconds * sampleRate));
            return std::clamp(frame, 0, maxFrame);
        }
    }

    AnimationSequencerViewModel::AnimationSequencerViewModel(IAnimationApi* animationApi)
        : _animationApi(animationApi)
    {}

    const AnimationSequencerState& AnimationSequencerViewModel::GetState() const {
        return _state;
    }

    void AnimationSequencerViewModel::SyncWithEngine() {
        if (!_animationApi) return;

        const uint32_t newSelectedId = _animationApi->GetSelected();
        const uint64_t editVersion = _animationApi->GetEditVersion();
        const bool animChanged = (_state.activeAnimationId != newSelectedId);
        const bool tracksEdited = (editVersion != _lastEditVersion);

        if (animChanged) {
            _state.activeAnimationId = newSelectedId;
            _state.selectedTrackIndex = -1;
            _state.selectedChannel = AnimationChannelType::None;
            _state.selectedKeyframe = {};
            _lastEditVersion = editVersion;
            _lastSyncedNode = INVALID_ANIMATION_NODE;
            RebuildTracks(true);
        } else if (tracksEdited) {
            _lastEditVersion = editVersion;
            RebuildTracks(false);
        }

        if (!_state.hasAnimation) return;

        // Sync live playback state from Preview entity
        const AnimationPlaybackState playback = _animationApi->GetPreviewPlaybackState();
        _state.isPlaying = playback.isPlaying;
        _state.playbackSpeed = playback.speed;
        _state.currentTime = playback.time;
        _state.currentFrame = static_cast<int32_t>(playback.currentFrame);

        // Sync keyframe & bone selection from shared API
        _state.selectedKeyframe = _animationApi->GetSelectedKeyframe();
        if (_state.selectedKeyframe.IsValid()) {
            _state.selectedTrackIndex = _state.selectedKeyframe.trackIndex;
            _state.selectedChannel = _state.selectedKeyframe.channel;
        }

        const int32_t selectedNode = _animationApi->GetSelectedNode();
        if (selectedNode != _lastSyncedNode) {
            _lastSyncedNode = selectedNode;
            if (selectedNode >= 0) {
                for (const auto& t : _state.tracks) {
                    if (t.nodeIndex == selectedNode) {
                        _state.selectedTrackIndex = static_cast<int32_t>(t.trackIndex);
                        break;
                    }
                }
            }
        }
    }

    void AnimationSequencerViewModel::Dispatch(const AnimationSequencerIntent& intent) {
        if (!_animationApi) return;

        std::visit([this](auto&& arg) {
            using T = std::decay_t<decltype(arg)>;

            if constexpr (std::is_same_v<T, SequencerScrubFrameIntent>) {
                const int32_t clamped = std::clamp(arg.frame, _state.startFrame, _state.endFrame);
                if (arg.pausePlayback && _state.isPlaying) {
                    _animationApi->SetPreviewPlaying(false);
                    _state.isPlaying = false;
                }
                _state.currentFrame = clamped;
                _animationApi->SetPreviewFrame(static_cast<uint32_t>(clamped));
            }
            else if constexpr (std::is_same_v<T, SequencerTogglePlayIntent>) {
                _state.isPlaying = !_state.isPlaying;
                _animationApi->SetPreviewPlaying(_state.isPlaying);
            }
            else if constexpr (std::is_same_v<T, SequencerStopIntent>) {
                _state.isPlaying = false;
                _state.currentFrame = 0;
                _animationApi->StopPreviewPlayback();
            }
            else if constexpr (std::is_same_v<T, SequencerStepFrameIntent>) {
                if (_state.isPlaying) {
                    _animationApi->SetPreviewPlaying(false);
                    _state.isPlaying = false;
                }
                const int32_t nextFrame = std::clamp(_state.currentFrame + arg.delta, _state.startFrame, _state.endFrame);
                _state.currentFrame = nextFrame;
                _animationApi->SetPreviewFrame(static_cast<uint32_t>(nextFrame));
            }
            else if constexpr (std::is_same_v<T, SequencerSetSpeedIntent>) {
                _state.playbackSpeed = arg.speed;
                _animationApi->SetPreviewSpeed(arg.speed);
            }
            else if constexpr (std::is_same_v<T, SequencerSelectTrackIntent>) {
                _state.selectedTrackIndex = arg.trackIndex;
                _state.selectedChannel = arg.channel;
                if (arg.trackIndex >= 0 && static_cast<size_t>(arg.trackIndex) < _state.tracks.size()) {
                    const int32_t nodeIdx = _state.tracks[arg.trackIndex].nodeIndex;
                    _lastSyncedNode = nodeIdx;
                    _animationApi->SetSelectedNode(nodeIdx);
                }
                if (_state.selectedKeyframe.IsValid() &&
                    (_state.selectedKeyframe.trackIndex != arg.trackIndex ||
                     (arg.channel != AnimationChannelType::None && _state.selectedKeyframe.channel != arg.channel)))
                {
                    _state.selectedKeyframe = {};
                    _animationApi->SetSelectedKeyframe({});
                }
            }
            else if constexpr (std::is_same_v<T, SequencerSelectKeyframeIntent>) {
                _state.selectedKeyframe = arg.selection;
                if (arg.selection.IsValid()) {
                    _state.selectedTrackIndex = arg.selection.trackIndex;
                    _state.selectedChannel = arg.selection.channel;
                }
                _animationApi->SetSelectedKeyframe(arg.selection);
            }
            else if constexpr (std::is_same_v<T, SequencerToggleGroupIntent>) {
                if (arg.trackIndex < _state.tracks.size()) {
                    _state.tracks[arg.trackIndex].isExpanded = arg.isExpanded;
                }
            }
            else if constexpr (std::is_same_v<T, SequencerExpandAllIntent>) {
                for (auto& t : _state.tracks) t.isExpanded = true;
            }
            else if constexpr (std::is_same_v<T, SequencerCollapseAllIntent>) {
                for (auto& t : _state.tracks) t.isExpanded = false;
            }
            else if constexpr (std::is_same_v<T, SequencerSetSearchIntent>) {
                if (_state.searchQuery != arg.query) {
                    _state.searchQuery = arg.query;
                    RebuildFilter();
                }
            }
            else if constexpr (std::is_same_v<T, SequencerMoveKeyframeIntent>) {
                if (_state.hasAnimation) {
                    const int32_t newIdx = _animationApi->MoveKeyframe(
                        _state.activeAnimationId,
                        arg.trackIndex,
                        arg.channel,
                        arg.keyIndex,
                        arg.newFrame
                    );
                    if (newIdx >= 0) {
                        _state.selectedKeyframe = { arg.trackIndex, arg.channel, newIdx };
                    }
                }
            }
            else if constexpr (std::is_same_v<T, SequencerInsertKeyframeIntent>) {
                if (_state.hasAnimation) {
                    const AnimationChannelType ch = (arg.channel != AnimationChannelType::None)
                        ? arg.channel
                        : AnimationChannelType::Position;
                    _animationApi->InsertKeyframeAtFrame(_state.activeAnimationId, arg.trackIndex, ch, arg.frame);
                }
            }
            else if constexpr (std::is_same_v<T, SequencerDeleteKeyframeIntent>) {
                if (_state.hasAnimation && arg.selection.IsValid()) {
                    _animationApi->DeleteKeyframe(_state.activeAnimationId, arg.selection);
                }
            }
        }, intent);
    }

    void AnimationSequencerViewModel::RebuildTracks(bool resetExpansion) {
        std::vector<bool> prevExpanded;
        if (!resetExpansion) {
            prevExpanded.reserve(_state.tracks.size());
            for (const auto& t : _state.tracks) prevExpanded.push_back(t.isExpanded);
        }

        _state.tracks.clear();
        _state.visibleTrackIndices.clear();
        _state.hasAnimation = false;

        if (!_animationApi || _state.activeAnimationId == INVALID_ANIMATION_ID) return;

        const CpuAnimationData* cpu = _animationApi->GetAnimationCpuData(_state.activeAnimationId);
        if (!cpu || cpu->tracks.empty()) return;

        _state.hasAnimation = true;
        _state.startFrame = 0;
        _state.endFrame = cpu->descriptor.frameCount > 0 ? static_cast<int32_t>(cpu->descriptor.frameCount - 1) : 0;
        _state.duration = cpu->descriptor.durationInSeconds;
        _state.sampleRate = cpu->descriptor.sampleRate > 0.0f ? cpu->descriptor.sampleRate : 60.0f;
        _state.ticksPerSecond = _animationApi->GetTicksPerSecond(_state.activeAnimationId);

        std::unordered_map<uint32_t, int32_t> trackToNode;
        for (size_t n = 0; n < cpu->nodes.size(); ++n) {
            if (cpu->nodes[n].trackIndex != UINT32_MAX) {
                trackToNode.try_emplace(cpu->nodes[n].trackIndex, static_cast<int32_t>(n));
            }
        }

        const bool defaultOpen = (cpu->tracks.size() <= 12);
        _state.tracks.reserve(cpu->tracks.size());

        for (uint32_t i = 0; i < cpu->tracks.size(); ++i) {
            const BoneTrack& src = cpu->tracks[i];
            SequencerTrackEntry entry{};
            entry.trackIndex = i;
            if (auto it = trackToNode.find(i); it != trackToNode.end()) {
                entry.nodeIndex = it->second;
            }
            entry.name = src.nodeName.empty() ? ("Track_" + std::to_string(i)) : src.nodeName;
            entry.isExpanded = (!resetExpansion && i < prevExpanded.size()) ? prevExpanded[i] : defaultOpen;

            entry.positionFrames.reserve(src.positions.size());
            for (const auto& k : src.positions) {
                entry.positionFrames.push_back(ConvertTicksToFrame(k.time, _state.ticksPerSecond, _state.sampleRate, _state.endFrame));
            }

            entry.rotationFrames.reserve(src.rotations.size());
            for (const auto& k : src.rotations) {
                entry.rotationFrames.push_back(ConvertTicksToFrame(k.time, _state.ticksPerSecond, _state.sampleRate, _state.endFrame));
            }

            entry.scaleFrames.reserve(src.scales.size());
            for (const auto& k : src.scales) {
                entry.scaleFrames.push_back(ConvertTicksToFrame(k.time, _state.ticksPerSecond, _state.sampleRate, _state.endFrame));
            }

            entry.mergedFrames.reserve(entry.positionFrames.size() + entry.rotationFrames.size() + entry.scaleFrames.size());
            entry.mergedFrames.insert(entry.mergedFrames.end(), entry.positionFrames.begin(), entry.positionFrames.end());
            entry.mergedFrames.insert(entry.mergedFrames.end(), entry.rotationFrames.begin(), entry.rotationFrames.end());
            entry.mergedFrames.insert(entry.mergedFrames.end(), entry.scaleFrames.begin(), entry.scaleFrames.end());
            std::sort(entry.mergedFrames.begin(), entry.mergedFrames.end());
            entry.mergedFrames.erase(std::unique(entry.mergedFrames.begin(), entry.mergedFrames.end()), entry.mergedFrames.end());

            _state.tracks.push_back(std::move(entry));
        }

        RebuildFilter();
    }

    void AnimationSequencerViewModel::RebuildFilter() {
        _state.visibleTrackIndices.clear();
        const std::string q = ToLowerStr(_state.searchQuery);

        for (uint32_t i = 0; i < _state.tracks.size(); ++i) {
            if (q.empty() || ToLowerStr(_state.tracks[i].name).find(q) != std::string::npos) {
                _state.visibleTrackIndices.push_back(i);
            }
        }
    }
}
