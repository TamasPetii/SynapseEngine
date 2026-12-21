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
#include "VideoPropertiesState.h"
#include "VideoPropertiesIntent.h"
#include "EditorCore/Api/IVideoApi.h"

namespace Syn {
    class VideoPropertiesViewModel : public IViewModel<VideoPropertiesState, VideoPropertiesIntent> {
    public:
        explicit VideoPropertiesViewModel(IVideoApi* videoApi);
        ~VideoPropertiesViewModel() override = default;

        const VideoPropertiesState& GetState() const override { return _state; }
        void SyncWithEngine() override;
        void Dispatch(const VideoPropertiesIntent& intent) override;

    private:
        void RefreshMetadata();

    private:
        IVideoApi* _videoApi = nullptr;
        VideoPropertiesState _state;

        uint32_t _lastSelectedId = INVALID_VIDEO_ID;
        uint64_t _lastEngineVersion = 0;
        bool _forceRefresh = true;
    };
}
