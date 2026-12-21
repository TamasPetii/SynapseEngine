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

#include "FFmpegVideoState.h"
#include "Engine/Logger/SynLog.h"

namespace Syn
{
    FFmpegVideoState::FFmpegVideoState(const std::string& path)
    {
        if (avformat_open_input(&_formatContext, path.c_str(), nullptr, nullptr) != 0) {
            Error("FFmpeg failed to open file: {}", path);
            return;
        }

        if (avformat_find_stream_info(_formatContext, nullptr) < 0) {
            Error("FFmpeg failed to find stream info: {}", path);
            return;
        }

        for (unsigned int i = 0; i < _formatContext->nb_streams; i++) {
            if (_formatContext->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_VIDEO) {
                _videoStreamIndex = i;
                break;
            }
        }

        if (_videoStreamIndex != -1) {
            AVStream* stream = _formatContext->streams[_videoStreamIndex];
            _info.width = stream->codecpar->width;
            _info.height = stream->codecpar->height;
            _info.duration = _formatContext->duration;
            _info.bitRate = (stream->codecpar->bit_rate > 0) ? stream->codecpar->bit_rate : _formatContext->bit_rate;

            if (stream->time_base.den > 0) {
                _info.timeBase = av_q2d(stream->time_base);
            }

            if (const char* cname = avcodec_get_name(stream->codecpar->codec_id)) {
                _info.codecName = cname;
            }

            if (stream->avg_frame_rate.den > 0) {
                _info.frameRate = av_q2d(stream->avg_frame_rate);
            }

            if (stream->codecpar->extradata && stream->codecpar->extradata_size > 0) {
                _info.extradata.assign(
                    stream->codecpar->extradata,
                    stream->codecpar->extradata + stream->codecpar->extradata_size
                );
            }
        }
    }

    FFmpegVideoState::~FFmpegVideoState()
    {
        if (_formatContext) {
            avformat_close_input(&_formatContext);
        }
    }

    VideoInfo FFmpegVideoState::GetInfo() const
    {
        return _info;
    }

    std::optional<RawVideoPacket> FFmpegVideoState::ReadPacket()
    {
        if (!_formatContext || _videoStreamIndex == -1) {
            return std::nullopt;
        }

        AVPacket* packet = av_packet_alloc();
        while (av_read_frame(_formatContext, packet) >= 0) {
            if (packet->stream_index == _videoStreamIndex) {
                RawVideoPacket rawPacket;
                rawPacket.data.assign(packet->data, packet->data + packet->size);
                rawPacket.pts = packet->pts;
                rawPacket.dts = packet->dts;
                rawPacket.isKeyFrame = (packet->flags & AV_PKT_FLAG_KEY);

                av_packet_unref(packet);
                av_packet_free(&packet);
                return rawPacket;
            }
            av_packet_unref(packet);
        }

        av_packet_free(&packet);
        return std::nullopt;
    }

    void FFmpegVideoState::Reset()
    {
        if (_formatContext && _videoStreamIndex != -1) {
            av_seek_frame(_formatContext, _videoStreamIndex, 0, AVSEEK_FLAG_BACKWARD);
        }
    }

    bool FFmpegVideoState::Seek(double timeInSeconds)
    {
        if (!_formatContext || _videoStreamIndex == -1) return false;

        AVStream* stream = _formatContext->streams[_videoStreamIndex];
        const double clamped = (timeInSeconds < 0.0) ? 0.0 : timeInSeconds;
        int64_t targetTs = 0;

        if (stream->time_base.num > 0 && stream->time_base.den > 0) {
            targetTs = static_cast<int64_t>(clamped / av_q2d(stream->time_base));
            if (stream->start_time != AV_NOPTS_VALUE) {
                targetTs += stream->start_time;
            }
            return av_seek_frame(_formatContext, _videoStreamIndex, targetTs, AVSEEK_FLAG_BACKWARD) >= 0;
        }

        targetTs = static_cast<int64_t>(clamped * static_cast<double>(AV_TIME_BASE));
        return av_seek_frame(_formatContext, -1, targetTs, AVSEEK_FLAG_BACKWARD) >= 0;
    }
}