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

#include "AudioHierarchyView.h"
#include "Editor/Widgets/Style/EditorTheme.h"
#include "Editor/Widgets/UiWidgets.h"
#include <array>
#include <format>
#include <string>

namespace Syn
{
    void AudioHierarchyView::Draw(AudioHierarchyViewModel& vm) {
        const AudioHierarchyState& state = vm.GetState();

        static const std::array<UI::SelectOption<AudioSortMode>, 7> sortOptions{{
            { AudioSortMode::NameAsc,        keys.audio.hierarchy.sort.name_asc        },
            { AudioSortMode::NameDesc,       keys.audio.hierarchy.sort.name_desc       },
            { AudioSortMode::DurationDesc,   keys.audio.hierarchy.sort.duration_desc   },
            { AudioSortMode::SampleRateDesc, keys.audio.hierarchy.sort.sample_rate_desc },
            { AudioSortMode::MemoryDesc,     keys.audio.hierarchy.sort.memory_desc     },
            { AudioSortMode::IdAsc,          keys.audio.hierarchy.sort.id_asc          },
            { AudioSortMode::IdDesc,         keys.audio.hierarchy.sort.id_desc         },
        }};

        const std::array<UI::TableColumnDef, 4> listColumns{{
            {
                .id          = 0,
                .label       = keys.audio.hierarchy.col_name,
                .width       = 0.50f,
                .stretch     = true,
                .defaultSort = true,
            },
            {
                .id      = 1,
                .label   = keys.audio.hierarchy.col_duration,
                .width   = 0.18f,
                .stretch = true,
            },
            {
                .id      = 2,
                .label   = keys.audio.hierarchy.col_rate,
                .width   = 0.18f,
                .stretch = true,
            },
            {
                .id      = 3,
                .label   = keys.audio.hierarchy.col_ram,
                .width   = 0.14f,
                .stretch = true,
            },
        }};

        const auto& entries = state.filteredNodes;
        const auto& p = UI::GetTheme().palette;

        UI::ResourceBrowser<AudioSortMode>({
            .id                    = keys.audio.hierarchy.window.id,
            .windowTitle           = keys.audio.hierarchy.window,
            .cardTitle             = keys.audio.hierarchy.card,
            .icon                  = UI::Icon::Audio,
            .settingsTitle         = keys.audio.hierarchy.settings_title,
            .searchPlaceholder     = keys.audio.hierarchy.search_clips,
            .refreshTip            = keys.audio.hierarchy.refresh_tip,
            .switchGridTip         = keys.audio.hierarchy.switch_grid_tip,
            .switchListTip         = keys.audio.hierarchy.switch_list_tip,
            .settingsTip           = keys.audio.hierarchy.settings_tip,
            .emptyText             = keys.audio.hierarchy.empty_loaded,
            .emptyFilteredText     = keys.audio.hierarchy.empty_filtered,
            .searchQuery           = state.searchQuery,
            .isListView            = (state.viewMode == AudioViewMode::List),
            .thumbnailSize         = state.thumbnailSize,
            .sortMode              = state.sortMode,
            .sortOptions           = sortOptions,
            .itemCount             = static_cast<int>(entries.size()),
            .listColumns           = listColumns,
            .onRefresh             = [&] { vm.Dispatch(AudioHierarchyRefreshIntent{}); },
            .onSearch              = [&](std::string q) { vm.Dispatch(AudioHierarchySetSearchIntent{ std::move(q) }); },
            .onViewModeChange      = [&](bool isList) { vm.Dispatch(AudioHierarchySetViewModeIntent{ isList ? AudioViewMode::List : AudioViewMode::Grid }); },
            .onThumbnailSizeChange = [&](float sz) { vm.Dispatch(AudioHierarchySetThumbnailSizeIntent{ sz }); },
            .onSortChange          = [&](AudioSortMode mode) { vm.Dispatch(AudioHierarchySetSortModeIntent{ mode }); },
            .onListSort            = [&](int colId, bool asc, bool) {
                switch (colId) {
                    case 0: vm.Dispatch(AudioHierarchySetSortModeIntent{ asc ? AudioSortMode::NameAsc : AudioSortMode::NameDesc }); break;
                    case 1: vm.Dispatch(AudioHierarchySetSortModeIntent{ AudioSortMode::DurationDesc }); break;
                    case 2: vm.Dispatch(AudioHierarchySetSortModeIntent{ AudioSortMode::SampleRateDesc }); break;
                    case 3: vm.Dispatch(AudioHierarchySetSortModeIntent{ AudioSortMode::MemoryDesc }); break;
                    default: break;
                }
            },
            .onEmptyClick          = [&] { vm.Dispatch(AudioHierarchySelectIntent{ INVALID_AUDIO_ID }); },
            .onEmptyContextMenu    = [&] {
                UI::MenuItem({
                    .label   = keys.common.refresh,
                    .icon    = UI::Icon::Sync,
                    .onClick = [&] { vm.Dispatch(AudioHierarchyRefreshIntent{}); },
                });
            },
            .drawGridItem          = [&](int index) {
                const AudioHierarchyNode& entry = entries[static_cast<size_t>(index)];
                const bool hasPreview = (entry.hasPreview && state.atlasHandle != InvalidTextureHandle);

                UI::ItemCard({
                    .id               = entry.path.empty() ? std::string_view(entry.name) : std::string_view(entry.path),
                    .title            = UI::Raw(entry.name),
                    .thumbnailSize    = state.thumbnailSize,
                    .texture          = hasPreview ? state.atlasHandle : InvalidTextureHandle,
                    .uv0              = hasPreview ? ImVec2(entry.uv0.x, entry.uv0.y) : ImVec2(0.0f, 0.0f),
                    .uv1              = hasPreview ? ImVec2(entry.uv1.x, entry.uv1.y) : ImVec2(1.0f, 1.0f),
                    .glyph            = hasPreview ? UI::Icon::None : UI::Icon::Waveform,
                    .glyphColor       = p.accentText,
                    .selected         = (state.selectedAudioId == entry.id),
                    .onClick          = [&] { vm.Dispatch(AudioHierarchySelectIntent{ entry.id }); },
                    .onDoubleClick    = [&] { vm.Dispatch(AudioHierarchyPlayIntent{ entry.id }); },
                    .onDragDropSource = [&] {
                        UI::DragDropSource("AUDIO_ID", &entry.id, sizeof(uint32_t), [&] {
                            UI::Text({
                                .text = UI::Raw(entry.name),
                                .tone = UI::TextTone::Primary,
                            });
                        });
                    },
                    .onContextMenu    = [&] { DrawAudioContextMenu(vm, entry); },
                    .onHover          = [&] { DrawAudioTooltip(entry); },
                });
            },
            .drawListRow           = [&](UI::DataTableScope& t, int index) {
                const AudioHierarchyNode& entry = entries[static_cast<size_t>(index)];
                const std::string idStr = std::to_string(entry.id);
                const bool isSelected = (state.selectedAudioId == entry.id);
                const bool hasPreview = (entry.hasPreview && state.atlasHandle != InvalidTextureHandle);

                const std::array<UI::TableCell, 4> cells{{
                    {
                        .text              = entry.name,
                        .thumbnail         = hasPreview ? state.atlasHandle : InvalidTextureHandle,
                        .thumbUv0          = ImVec2(entry.uv0.x, entry.uv0.y),
                        .thumbUv1          = ImVec2(entry.uv1.x, entry.uv1.y),
                        .thumbFallbackIcon = UI::Icon::Audio,
                        .showThumbnailSlot = true,
                        .tone              = isSelected ? UI::TextTone::Primary : UI::TextTone::Secondary,
                    },
                    {
                        .text = UI::FormatDuration(entry.durationSeconds),
                        .mono = true,
                        .tone = UI::TextTone::Secondary,
                    },
                    {
                        .text = UI::FormatSampleRate(entry.sampleRate),
                        .mono = true,
                        .tone = UI::TextTone::Muted,
                    },
                    {
                        .text = UI::FormatBytesOrDash(entry.memoryBytes),
                        .mono = true,
                        .tone = UI::TextTone::Muted,
                    },
                }};

                t.Row({
                    .id               = idStr,
                    .selected         = isSelected,
                    .height           = 26.0f,
                    .cells            = cells,
                    .onClick          = [&] { vm.Dispatch(AudioHierarchySelectIntent{ entry.id }); },
                    .onDoubleClick    = [&] { vm.Dispatch(AudioHierarchyPlayIntent{ entry.id }); },
                    .onRightClick     = [&] { vm.Dispatch(AudioHierarchySelectIntent{ entry.id }); },
                    .onHover          = [&] { DrawAudioTooltip(entry); },
                    .onContextMenu    = [&] { DrawAudioContextMenu(vm, entry); },
                    .onDragDropSource = [&] {
                        UI::DragDropSource("AUDIO_ID", &entry.id, sizeof(uint32_t), [&] {
                            UI::Text({
                                .text = UI::Raw(entry.name),
                                .tone = UI::TextTone::Primary,
                            });
                        });
                    },
                });
            },
        });
    }

    void AudioHierarchyView::DrawAudioTooltip(const AudioHierarchyNode& node) const {
        UI::InfoTooltip({
            .title = UI::Raw(node.name),
        }, [&](UI::TooltipScope& tt) {
            tt.Section([&](UI::TooltipTable& tbl) {
                tbl.Row({
                    .label     = keys.audio.hierarchy.tooltip.id,
                    .value     = UI::Raw(std::format("#{}", node.id)),
                    .highlight = true,
                });

                tbl.Row({
                    .label = keys.audio.hierarchy.tooltip.format,
                    .value = UI::Raw(node.extension),
                });

                tbl.Row({
                    .label = keys.audio.hierarchy.tooltip.duration,
                    .value = UI::Raw(UI::FormatDuration(node.durationSeconds)),
                });

                tbl.Row({
                    .label = keys.audio.hierarchy.tooltip.sample_rate,
                    .value = UI::Raw(UI::FormatSampleRate(node.sampleRate)),
                });

                tbl.Row({
                    .label = keys.audio.hierarchy.tooltip.channels,
                    .value = UI::Raw(UI::FormatChannels(node.channels)),
                });

                tbl.Row({
                    .label = keys.audio.hierarchy.tooltip.cpu_ram,
                    .value = UI::Raw(UI::FormatBytesOrDash(node.memoryBytes)),
                });

                if (!node.path.empty() && node.path != node.name) {
                    tbl.Row({
                        .label = keys.audio.hierarchy.tooltip.path,
                        .value = UI::Raw(node.path),
                    });
                }
            });
        });
    }

    void AudioHierarchyView::DrawAudioContextMenu(AudioHierarchyViewModel& vm, const AudioHierarchyNode& node) const {
        UI::MenuItem({
            .label   = keys.common.play,
            .icon    = UI::Icon::Play,
            .onClick = [&] { vm.Dispatch(AudioHierarchyPlayIntent{ node.id }); },
        });

        UI::MenuItem({
            .label   = keys.common.select,
            .icon    = UI::Icon::Audio,
            .onClick = [&] { vm.Dispatch(AudioHierarchySelectIntent{ node.id }); },
        });

        UI::Divider();

        UI::MenuItem({
            .label   = keys.common.copy_name,
            .icon    = UI::Icon::Copy,
            .onClick = [&] { UI::CopyToClipboard(node.name); },
        });

        if (!node.path.empty()) {
            UI::MenuItem({
                .label   = keys.common.copy_path,
                .icon    = UI::Icon::Copy,
                .onClick = [&] { UI::CopyToClipboard(node.path); },
            });
        }

        UI::Divider();

        UI::MenuItem({
            .label   = keys.common.refresh,
            .icon    = UI::Icon::Sync,
            .onClick = [&] { vm.Dispatch(AudioHierarchyRefreshIntent{}); },
        });
    }
}
