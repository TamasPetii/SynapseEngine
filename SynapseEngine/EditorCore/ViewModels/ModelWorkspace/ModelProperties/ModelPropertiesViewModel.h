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
#include "ModelPropertiesState.h"
#include "ModelPropertiesIntent.h"
#include "EditorCore/Api/IModelApi.h"
#include "EditorCore/Api/IMaterialApi.h"

namespace Syn {
    class ModelPropertiesViewModel : public IViewModel<ModelPropertiesState, ModelPropertiesIntent> {
    public:
        explicit ModelPropertiesViewModel(IModelApi* modelApi, IMaterialApi* materialApi = nullptr);
        ~ModelPropertiesViewModel() override = default;

        const ModelPropertiesState& GetState() const override { return _state; }
        void SyncWithEngine() override;
        void Dispatch(const ModelPropertiesIntent& intent) override;

    private:
        void UpdateState();

    private:
        IModelApi* _modelApi = nullptr;
        IMaterialApi* _materialApi = nullptr;
        ModelPropertiesState _state;

        uint32_t _lastModelId = INVALID_MODEL_ID;
        int32_t _lastDescriptorIndex = INVALID_NODE_INDEX;
        uint64_t _lastModelVersion = UINT64_MAX;
        uint64_t _lastTransformRevision = UINT64_MAX;
    };
}
