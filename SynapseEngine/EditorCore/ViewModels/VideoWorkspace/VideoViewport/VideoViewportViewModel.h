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
#include "VideoViewportState.h"
#include "VideoViewportIntent.h"
#include "EditorCore/Api/IVideoApi.h"

namespace Syn {
    class VideoViewportViewModel : public IViewModel<VideoViewportState, VideoViewportIntent> {
    public:
        explicit VideoViewportViewModel(IVideoApi* videoApi);
        ~VideoViewportViewModel() override = default;

        const VideoViewportState& GetState() const override { return _state; }
        void SyncWithEngine() override;
        void Dispatch(const VideoViewportIntent& intent) override;

    private:
        IVideoApi* _videoApi = nullptr;
        VideoViewportState _state;
    };
}
