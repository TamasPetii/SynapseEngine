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
#include "Engine/SynApi.h"
#include "Engine/Video/Loader/IVideoState.h"
#include <string>

extern "C" {
    #include <libavformat/avformat.h>
}

namespace Syn
{
    class SYN_API FFmpegVideoState : public IVideoState
    {
    public:
        FFmpegVideoState(const std::string& path);
        ~FFmpegVideoState() override;

        VideoInfo GetInfo() const override;
        std::optional<RawVideoPacket> ReadPacket() override;
        void Reset() override;
        bool Seek(double timeInSeconds) override;
    private:
        AVFormatContext* _formatContext = nullptr;
        int _videoStreamIndex = -1;
        VideoInfo _info{};
    };
}