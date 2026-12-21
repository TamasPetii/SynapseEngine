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
#include "EditorCore/ViewModels/IViewModel.h"
#include "AnimationSequencerState.h"
#include "AnimationSequencerIntent.h"
#include "EditorCore/Api/IAnimationApi.h"
#include <unordered_map>

namespace Syn {
    class AnimationSequencerViewModel : public IViewModel<AnimationSequencerState, AnimationSequencerIntent> {
    public:
        AnimationSequencerViewModel(IAnimationApi* animationApi);
        ~AnimationSequencerViewModel() override = default;

        const AnimationSequencerState& GetState() const override;
        void SyncWithEngine() override;
        void Dispatch(const AnimationSequencerIntent& intent) override;

    private:
        void RebuildTracks(bool resetExpansion);
        void RebuildFilter();

    private:
        IAnimationApi* _animationApi = nullptr;
        AnimationSequencerState _state;
        uint64_t _lastEditVersion = UINT64_MAX;
        int32_t _lastSyncedNode = INVALID_ANIMATION_NODE;
    };
}
