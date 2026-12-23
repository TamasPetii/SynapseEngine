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

#include "TexturePropertiesView.h"
#include "Editor/Widgets/New/UiWidgets.h"
#include <algorithm>
#include <format>
#include <string>

namespace Syn
{
    void TexturePropertiesView::Draw(TexturePropertiesViewModel& vm) {
        const TexturePropertiesState& state = vm.GetState();

        UI::InspectorWindow({
            .title                   = keys.texture.properties.window,
            .icon                    = UI::Icon::InfoCircle,
            .searchPlaceholder       = keys.texture.properties.search_placeholder,
            .disableToolbarWhenEmpty = true,
            .isEmpty                 = !state.hasSelection,
            .emptyState              = {
                .icon  = UI::Icon::Image,
                .title = keys.texture.properties.no_selection,
            },
        }, [&] {
            DrawOverviewCard(state);
            DrawFormatCard(state);
            DrawMemoryCard(state);
        });
    }

    void TexturePropertiesView::DrawOverviewCard(const TexturePropertiesState& state) const {
        const auto& m = state.metadata;
        const float aspect = (m.width > 0 && m.height > 0)
            ? static_cast<float>(m.width) / static_cast<float>(m.height)
            : 1.0f;

        UI::Card({
            .title = keys.texture.properties.overview_card,
            .icon  = UI::Icon::Image,
        }, [&] {
            UI::TexturePreview({
                .texture          = state.previewHandle,
                .aspectRatio      = aspect,
                .maxWidth         = 112.0f,
                .maxHeight        = 112.0f,
                .showCheckerboard = true,
                .hoverZoom        = true,
                .hoverZoomMax     = 240.0f,
                .hoverCaption     = UI::Raw(std::format("{}x{}  {}", m.width, m.height, state.formatName)),
                .emptyIcon        = UI::Icon::Image,
            });

            UI::PropertyGrid({
                .id = keys.texture.properties.overview_card.id,
            }, [&](UI::PropertyScope& g) {
                g.ReadOnly({
                    .label   = keys.texture.properties.asset_name,
                    .value   = UI::Raw(m.name),
                    .tooltip = UI::Raw(m.name),
                });

                g.ReadOnly({
                    .label = keys.texture.properties.texture_id,
                    .value = UI::Raw(std::format("#{}", m.id)),
                    .mono  = true,
                });

                if (!m.path.empty()) {
                    g.ReadOnly({
                        .label    = keys.texture.properties.source_path,
                        .value    = UI::Raw(m.path),
                        .tone     = UI::TextTone::Muted,
                        .mono     = true,
                        .copyable = true,
                    });
                }
            });
        });
    }

    void TexturePropertiesView::DrawFormatCard(const TexturePropertiesState& state) const {
        const auto& m = state.metadata;

        std::string dimsStr = std::format("{} x {}", m.width, m.height);
        if (m.depth > 1) dimsStr += std::format(" x {}", m.depth);
        if (const std::string aspect = UI::FormatAspectRatio(m.width, m.height); !aspect.empty()) {
            dimsStr += std::format(" ({})", aspect);
        }

        const std::string_view levelUnit = LanguageManager::Instance().Get(
            m.mipLevels == 1 ? keys.texture.properties.level_singular : keys.texture.properties.level_plural
        );

        UI::PropertyCard({
            .title = keys.texture.properties.format_card,
            .icon  = UI::Icon::Sliders,
        }, [&](UI::PropertyScope& g) {
            g.ReadOnly({
                .label = keys.texture.properties.dimensions,
                .value = UI::Raw(dimsStr),
                .mono  = true,
            });

            g.ReadOnly({
                .label = keys.texture.properties.image_type,
                .value = UI::Raw(state.imageTypeName),
            });

            g.ReadOnly({
                .label = keys.texture.properties.pixel_format,
                .value = UI::Raw(state.formatName),
                .mono  = true,
            });

            g.ReadOnly({
                .label = keys.texture.properties.color_space,
                .value = UI::Raw(state.colorSpace),
            });

            g.ReadOnly({
                .label = keys.texture.properties.compression,
                .value = m.isCompressed ? keys.texture.properties.block_compressed : keys.texture.properties.uncompressed,
            });

            g.ReadOnly({
                .label = keys.texture.properties.mip_levels,
                .value = UI::Raw(std::format("{} {}", m.mipLevels, levelUnit)),
                .mono  = true,
            });

            g.ReadOnly({
                .label = keys.texture.properties.array_layers,
                .value = UI::Raw(std::to_string(m.arrayLayers)),
                .mono  = true,
            });

            g.ReadOnly({
                .label = keys.texture.properties.samples,
                .value = UI::Raw(std::format("{}x", std::max(1u, m.samples))),
                .mono  = true,
            });
        });
    }

    void TexturePropertiesView::DrawMemoryCard(const TexturePropertiesState& state) const {
        const auto& m = state.metadata;
        const uint64_t texels = static_cast<uint64_t>(m.width) * m.height * std::max(1u, m.depth) * std::max(1u, m.arrayLayers);
        const std::string bppStr = (texels > 0 && m.gpuMemoryBytes > 0)
            ? std::format("{:.1f} bpp", (static_cast<double>(m.gpuMemoryBytes) * 8.0) / static_cast<double>(texels))
            : "-";

        UI::PropertyCard({
            .title = keys.texture.properties.memory_card,
            .icon  = UI::Icon::Memory,
        }, [&](UI::PropertyScope& g) {
            g.ReadOnly({
                .label   = keys.texture.properties.allocated_vram,
                .value   = UI::Raw(UI::FormatBytes(m.gpuMemoryBytes)),
                .mono    = true,
                .tooltip = UI::Raw(UI::FormatExactBytes(m.gpuMemoryBytes)),
            });

            g.ReadOnly({
                .label   = keys.texture.properties.texel_count,
                .value   = UI::Raw(UI::FormatCompactCount(texels)),
                .mono    = true,
                .tooltip = UI::Raw(UI::FormatExactCount(texels)),
            });

            g.ReadOnly({
                .label = keys.texture.properties.effective_rate,
                .value = UI::Raw(bppStr),
                .mono  = true,
            });

            g.ReadOnly({
                .label = keys.texture.properties.auto_cache,
                .value = m.autoCache ? keys.texture.properties.enabled : keys.texture.properties.disabled,
            });
        });
    }
}
