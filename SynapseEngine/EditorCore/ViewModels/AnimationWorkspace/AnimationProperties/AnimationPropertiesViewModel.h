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
#include "AnimationPropertiesState.h"
#include "AnimationPropertiesIntent.h"
#include "EditorCore/Api/IAnimationApi.h"
#include "EditorCore/Api/IModelApi.h"

namespace Syn {
    class AnimationPropertiesViewModel : public IViewModel<AnimationPropertiesState, AnimationPropertiesIntent> {
    public:
        AnimationPropertiesViewModel(IAnimationApi* animationApi, IModelApi* modelApi);
        ~AnimationPropertiesViewModel() override = default;

        const AnimationPropertiesState& GetState() const override { return _state; }
        void SyncWithEngine() override;
        void Dispatch(const AnimationPropertiesIntent& intent) override;

    private:
        IAnimationApi* _animationApi = nullptr;
        IModelApi* _modelApi = nullptr;
        AnimationPropertiesState _state;
    };
}
