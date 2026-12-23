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

#include "VideoPropertiesView.h"
#include "Editor/Widgets/New/UiWidgets.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <format>
#include <string>

namespace Syn
{
    static std::string FormatCodecDisplay(const std::string& raw) {
        if (raw.empty()) return std::string(LanguageManager::Instance().Get(keys.video.properties.codec_unknown));
        std::string up = raw;
        std::transform(up.begin(), up.end(), up.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
        if (up == "H264") return "H.264 / AVC";
        if (up == "HEVC" || up == "H265") return "H.265 / HEVC";
        return up;
    }

    void VideoPropertiesView::Draw(VideoPropertiesViewModel& vm) {
        const VideoPropertiesState& state = vm.GetState();

        UI::InspectorWindow({
            .title                   = keys.video.properties.window,
            .icon                    = UI::Icon::InfoCircle,
            .searchPlaceholder       = keys.video.properties.search_placeholder,
            .disableToolbarWhenEmpty = true,
            .isEmpty                 = !state.hasSelection,
            .emptyState              = {
                .icon  = UI::Icon::Video,
                .title = keys.video.properties.no_selection,
            },
        }, [&] {
            DrawOverviewCard(state);
            DrawStreamCard(state);
            DrawDecoderCard(state);
            DrawMemoryCard(state);
        });
    }

    void VideoPropertiesView::DrawOverviewCard(const VideoPropertiesState& state) const {
        const auto& m = state.metadata;
        const float aspect = (m.width > 0 && m.height > 0)
            ? static_cast<float>(m.width) / static_cast<float>(m.height)
            : 16.0f / 9.0f;

        UI::Card({
            .title = keys.video.properties.overview_card,
            .icon  = UI::Icon::Video,
        }, [&] {
            UI::TexturePreview({
                .texture          = state.previewHandle,
                .aspectRatio      = aspect,
                .maxWidth         = 196.0f,
                .maxHeight        = 110.0f,
                .showCheckerboard = false,
                .useDeepBg        = true,
                .emptyIcon        = UI::Icon::Video,
            });

            UI::PropertyGrid({
                .id = keys.video.properties.overview_card.id,
            }, [&](UI::PropertyScope& g) {
                g.ReadOnly({
                    .label   = keys.video.properties.asset_name,
                    .value   = UI::Raw(m.name),
                    .tooltip = UI::Raw(m.name),
                });

                g.ReadOnly({
                    .label = keys.video.properties.video_id,
                    .value = UI::Raw(std::format("#{}", m.id)),
                    .mono  = true,
                });

                g.ReadOnly({
                    .label = keys.video.properties.container,
                    .value = UI::Raw(m.extension),
                    .mono  = true,
                });

                if (!m.path.empty()) {
                    g.ReadOnly({
                        .label    = keys.video.properties.source_path,
                        .value    = UI::Raw(m.path),
                        .tone     = UI::TextTone::Muted,
                        .mono     = true,
                        .copyable = true,
                    });
                }
            });
        });
    }

    void VideoPropertiesView::DrawStreamCard(const VideoPropertiesState& state) const {
        const auto& m = state.metadata;

        std::string resStr = (m.width > 0 && m.height > 0) ? std::format("{} x {}", m.width, m.height) : "-";
        if (const std::string aspect = UI::FormatAspectRatio(m.width, m.height); !aspect.empty()) {
            resStr += std::format(" ({})", aspect);
        }

        const std::string fpsStr = (m.frameRate > 0.0) ? std::format("{:.2f} fps", m.frameRate) : "-";
        const uint64_t estFrames = (m.frameRate > 0.0 && m.durationSeconds > 0.0f)
            ? static_cast<uint64_t>(std::llround(m.frameRate * static_cast<double>(m.durationSeconds)))
            : 0;
        const std::string framesStr = (estFrames > 0) ? std::to_string(estFrames) : "-";

        UI::PropertyCard({
            .title = keys.video.properties.stream_card,
            .icon  = UI::Icon::Film,
        }, [&](UI::PropertyScope& g) {
            g.ReadOnly({
                .label = keys.video.properties.resolution,
                .value = UI::Raw(resStr),
                .mono  = true,
            });

            g.ReadOnly({
                .label = keys.video.properties.frame_rate,
                .value = UI::Raw(fpsStr),
                .mono  = true,
            });

            g.ReadOnly({
                .label   = keys.video.properties.duration,
                .value   = (m.durationSeconds > 0.0f) ? UI::Raw(UI::FormatTimecode(m.durationSeconds)) : UI::UiText(keys.video.properties.live_unknown),
                .mono    = true,
                .tooltip = (m.durationSeconds > 0.0f) ? UI::Raw(std::format("{:.3f} s", m.durationSeconds)) : UI::UiText{},
            });

            g.ReadOnly({
                .label = keys.video.properties.total_frames,
                .value = UI::Raw(framesStr),
                .mono  = true,
            });

            g.ReadOnly({
                .label = keys.video.properties.codec,
                .value = UI::Raw(FormatCodecDisplay(m.codecName)),
            });

            g.ReadOnly({
                .label = keys.video.properties.bitrate,
                .value = UI::Raw(UI::FormatBitrate(m.bitRate)),
                .mono  = true,
            });
        });
    }

    void VideoPropertiesView::DrawDecoderCard(const VideoPropertiesState& state) const {
        const auto& m = state.metadata;
        const std::string_view modeText = LanguageManager::Instance().Get(
            m.isLooping ? keys.video.properties.mode_loop : keys.video.properties.mode_once
        );

        UI::PropertyCard({
            .title = keys.video.properties.decoder_card,
            .icon  = UI::Icon::Sliders,
        }, [&](UI::PropertyScope& g) {
            g.ReadOnly({
                .label = keys.video.properties.pixel_format,
                .value = UI::Raw(state.pixelFormatName),
                .mono  = true,
            });

            g.ReadOnly({
                .label = keys.video.properties.decode_pipeline,
                .value = m.usesGpuDecode ? keys.video.properties.pipeline_gpu : keys.video.properties.pipeline_cpu,
            });

            g.ReadOnly({
                .label = keys.video.properties.playback_state,
                .value = m.isPlaying ? keys.video.properties.playing : keys.video.properties.paused,
            });

            g.ReadOnly({
                .label = keys.video.properties.current_position,
                .value = UI::Raw(std::format("{} (#{})", UI::FormatTimecode(m.currentTimeSeconds), m.decodedFrameIndex)),
                .mono  = true,
            });

            g.ReadOnly({
                .label = keys.video.properties.playback_mode,
                .value = UI::Raw(std::format("{:.2g}x  ({})", m.playbackSpeed, modeText)),
                .mono  = true,
            });
        });
    }

    void VideoPropertiesView::DrawMemoryCard(const VideoPropertiesState& state) const {
        const auto& m = state.metadata;

        UI::PropertyCard({
            .title = keys.video.properties.memory_card,
            .icon  = UI::Icon::Memory,
        }, [&](UI::PropertyScope& g) {
            g.ReadOnly({
                .label   = keys.video.properties.active_frame_vram,
                .value   = UI::Raw(UI::FormatBytes(m.gpuMemoryBytes)),
                .mono    = true,
                .tooltip = UI::Raw(UI::FormatExactBytes(m.gpuMemoryBytes)),
            });

            g.ReadOnly({
                .label = keys.video.properties.codec_extradata,
                .value = UI::Raw(UI::FormatBytes(m.extradataBytes)),
                .mono  = true,
            });

            g.ReadOnly({
                .label = keys.video.properties.source_type,
                .value = m.isNetworkStream ? keys.video.properties.network_stream : keys.video.properties.local_file,
            });
        });
    }
}
