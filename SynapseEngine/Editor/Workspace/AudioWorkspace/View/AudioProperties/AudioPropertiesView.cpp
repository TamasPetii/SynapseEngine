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

#include "AudioPropertiesView.h"
#include "Editor/Widgets/New/UiWidgets.h"
#include <algorithm>
#include <format>
#include <string>
#include <utility>

namespace Syn
{
    void AudioPropertiesView::Draw(AudioPropertiesViewModel& vm) {
        const AudioPropertiesState& state = vm.GetState();

        UI::InspectorWindow({
            .title                   = keys.audio.properties.window,
            .icon                    = UI::Icon::InfoCircle,
            .searchPlaceholder       = keys.audio.properties.search_placeholder,
            .disableToolbarWhenEmpty = true,
            .isEmpty                 = !state.hasSelection,
            .emptyState              = {
                .icon  = UI::Icon::Audio,
                .title = keys.audio.properties.no_selection,
            },
        }, [&] {
            DrawOverviewCard(state);
            DrawFormatCard(state);
            DrawSignalCard(state);
            DrawMemoryCard(state);
        });
    }

    void AudioPropertiesView::DrawOverviewCard(const AudioPropertiesState& state) const {
        const auto& m = state.metadata;

        UI::Card({
            .title = keys.audio.properties.overview_card,
            .icon  = UI::Icon::Audio,
        }, [&] {
            if (state.cpuData && !state.cpuData->waveform.empty()) {
                const auto& wf = state.cpuData->waveform;
                UI::WaveformPreview({
                    .chunkCount = wf.size(),
                    .height     = 56.0f,
                    .sampleAt   = [&](size_t idx) -> std::pair<float, float> {
                        return { wf[idx].minAmp, wf[idx].maxAmp };
                    },
                });
            }

            UI::PropertyGrid({
                .id = keys.audio.properties.overview_card.id,
            }, [&](UI::PropertyScope& g) {
                g.ReadOnly({
                    .label   = keys.audio.properties.asset_name,
                    .value   = UI::Raw(m.name),
                    .tooltip = UI::Raw(m.name),
                });

                g.ReadOnly({
                    .label = keys.audio.properties.audio_id,
                    .value = UI::Raw(std::format("#{}", m.id)),
                    .mono  = true,
                });

                g.ReadOnly({
                    .label = keys.audio.properties.container,
                    .value = UI::Raw(m.extension),
                    .mono  = true,
                });

                if (!m.path.empty()) {
                    g.ReadOnly({
                        .label    = keys.audio.properties.source_path,
                        .value    = UI::Raw(m.path),
                        .tone     = UI::TextTone::Muted,
                        .mono     = true,
                        .copyable = true,
                    });
                }
            });
        });
    }

    void AudioPropertiesView::DrawFormatCard(const AudioPropertiesState& state) const {
        const auto& m = state.metadata;

        const std::string rateStr = (m.sampleRate > 0)
            ? std::format("{} Hz ({:.1f} kHz)", m.sampleRate, static_cast<double>(m.sampleRate) / 1000.0)
            : "-";
        const double kbps = (static_cast<double>(m.sampleRate) * m.channels * 32.0) / 1000.0;
        const std::string bitrateStr = (kbps > 0.0) ? std::format("{:.0f} kbps", kbps) : "-";

        UI::PropertyCard({
            .title = keys.audio.properties.format_card,
            .icon  = UI::Icon::Sliders,
        }, [&](UI::PropertyScope& g) {
            g.ReadOnly({
                .label   = keys.audio.properties.duration,
                .value   = UI::Raw(UI::FormatTimecode(m.durationSeconds, true)),
                .mono    = true,
                .tooltip = UI::Raw(std::format("{:.4f} s", m.durationSeconds)),
            });

            g.ReadOnly({
                .label = keys.audio.properties.sample_rate,
                .value = UI::Raw(rateStr),
                .mono  = true,
            });

            g.ReadOnly({
                .label = keys.audio.properties.channels,
                .value = UI::Raw(UI::FormatChannels(m.channels, true)),
            });

            g.ReadOnly({
                .label   = keys.audio.properties.total_frames,
                .value   = UI::Raw(UI::FormatCompactCount(m.totalFrames)),
                .mono    = true,
                .tooltip = UI::Raw(UI::FormatExactCount(m.totalFrames)),
            });

            g.ReadOnly({
                .label = keys.audio.properties.sample_format,
                .value = keys.audio.properties.pcm_float32,
            });

            g.ReadOnly({
                .label = keys.audio.properties.decoded_bitrate,
                .value = UI::Raw(bitrateStr),
                .mono  = true,
            });
        });
    }

    void AudioPropertiesView::DrawSignalCard(const AudioPropertiesState& state) const {
        const auto& m = state.metadata;
        const float crestDb = (m.peakAmplitude > 1e-6f && m.rmsAmplitude > 1e-6f)
            ? std::max(0.0f, UI::LinearToDb(m.peakAmplitude) - UI::LinearToDb(m.rmsAmplitude))
            : 0.0f;
        const std::string crestStr = (m.rmsAmplitude > 1e-6f) ? std::format("{:.1f} dB", crestDb) : "-";

        UI::PropertyCard({
            .title = keys.audio.properties.signal_card,
            .icon  = UI::Icon::Waveform,
        }, [&](UI::PropertyScope& g) {
            g.ReadOnly({
                .label   = keys.audio.properties.peak_level,
                .value   = UI::Raw(UI::FormatDb(m.peakAmplitude, true)),
                .mono    = true,
                .tooltip = UI::Raw(std::format("{:.4f}", m.peakAmplitude)),
            });

            g.ReadOnly({
                .label   = keys.audio.properties.rms_loudness,
                .value   = UI::Raw(UI::FormatDb(m.rmsAmplitude, true)),
                .mono    = true,
                .tooltip = UI::Raw(std::format("{:.4f}", m.rmsAmplitude)),
            });

            g.ReadOnly({
                .label = keys.audio.properties.crest_factor,
                .value = UI::Raw(crestStr),
                .mono  = true,
            });

            g.ReadOnly({
                .label = keys.audio.properties.waveform_cache,
                .value = UI::Raw(std::format("{} chunks", m.waveformResolution)),
                .mono  = true,
            });
        });
    }

    void AudioPropertiesView::DrawMemoryCard(const AudioPropertiesState& state) const {
        const auto& m = state.metadata;
        const uint64_t totalMem = m.pcmMemoryBytes + m.waveformMemoryBytes;

        UI::PropertyCard({
            .title = keys.audio.properties.memory_card,
            .icon  = UI::Icon::Memory,
        }, [&](UI::PropertyScope& g) {
            g.ReadOnly({
                .label   = keys.audio.properties.total_cpu_ram,
                .value   = UI::Raw(UI::FormatBytes(totalMem)),
                .mono    = true,
                .tooltip = UI::Raw(UI::FormatExactBytes(totalMem)),
            });

            g.ReadOnly({
                .label = keys.audio.properties.pcm_buffer,
                .value = UI::Raw(UI::FormatBytes(m.pcmMemoryBytes)),
                .mono  = true,
            });

            g.ReadOnly({
                .label = keys.audio.properties.waveform_buffer,
                .value = UI::Raw(UI::FormatBytes(m.waveformMemoryBytes)),
                .mono  = true,
            });

            g.ReadOnly({
                .label = keys.audio.properties.spatialization,
                .value = m.isSpatialized ? keys.audio.properties.spatialized_3d : keys.audio.properties.non_spatialized_2d,
            });
        });
    }
}
