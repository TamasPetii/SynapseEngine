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

#include "VideoHierarchyView.h"
#include "Editor/Widgets/Style/EditorTheme.h"
#include "Editor/Widgets/UiWidgets.h"
#include <array>
#include <cmath>
#include <format>
#include <string>

namespace Syn
{
    static std::string FormatVideoDuration(float seconds) {
        if (seconds <= 0.0f) return "-";
        const int totalSec = static_cast<int>(std::floor(seconds));
        return std::format("{}:{:02d}", totalSec / 60, totalSec % 60);
    }

    void VideoHierarchyView::Draw(VideoHierarchyViewModel& vm) {
        const VideoHierarchyState& state = vm.GetState();

        static const std::array<UI::SelectOption<VideoSortMode>, 8> sortOptions{{
            { VideoSortMode::NameAsc,        keys.video.hierarchy.sort.name_asc        },
            { VideoSortMode::NameDesc,       keys.video.hierarchy.sort.name_desc       },
            { VideoSortMode::ResolutionDesc, keys.video.hierarchy.sort.resolution_desc },
            { VideoSortMode::DurationDesc,   keys.video.hierarchy.sort.duration_desc   },
            { VideoSortMode::FrameRateDesc,  keys.video.hierarchy.sort.frame_rate_desc },
            { VideoSortMode::MemoryDesc,     keys.video.hierarchy.sort.memory_desc     },
            { VideoSortMode::IdAsc,          keys.video.hierarchy.sort.id_asc          },
            { VideoSortMode::IdDesc,         keys.video.hierarchy.sort.id_desc         },
        }};

        const std::array<UI::TableColumnDef, 4> listColumns{{
            {
                .id          = 0,
                .label       = keys.video.hierarchy.col_name,
                .width       = 0.48f,
                .stretch     = true,
                .defaultSort = true,
            },
            {
                .id      = 1,
                .label   = keys.video.hierarchy.col_resolution,
                .width   = 0.22f,
                .stretch = true,
            },
            {
                .id      = 2,
                .label   = keys.video.hierarchy.col_fps,
                .width   = 0.14f,
                .stretch = true,
            },
            {
                .id      = 3,
                .label   = keys.video.hierarchy.col_duration,
                .width   = 0.16f,
                .stretch = true,
            },
        }};

        const auto& entries = state.filteredNodes;
        const auto& p = UI::GetTheme().palette;
        const float barH = UI::FrameHeight();

        UI::ResourceBrowser<VideoSortMode>({
            .id                    = keys.video.hierarchy.window.id,
            .windowTitle           = keys.video.hierarchy.window,
            .cardTitle             = keys.video.hierarchy.card,
            .icon                  = UI::Icon::Video,
            .settingsTitle         = keys.video.hierarchy.settings_title,
            .searchPlaceholder     = keys.video.hierarchy.search_clips,
            .refreshTip            = keys.video.hierarchy.refresh_tip,
            .switchGridTip         = keys.video.hierarchy.switch_grid_tip,
            .switchListTip         = keys.video.hierarchy.switch_list_tip,
            .settingsTip           = keys.video.hierarchy.settings_tip,
            .emptyText             = keys.video.hierarchy.empty_loaded,
            .emptyFilteredText     = keys.video.hierarchy.empty_filtered,
            .emptyActionLabel      = keys.video.hierarchy.load_video,
            .searchQuery           = state.searchQuery,
            .isListView            = (state.viewMode == VideoViewMode::List),
            .thumbnailSize         = state.thumbnailSize,
            .sortMode              = state.sortMode,
            .sortOptions           = sortOptions,
            .itemCount             = static_cast<int>(entries.size()),
            .listColumns           = listColumns,
            .leftToolbarPrefix     = [&] {
                UI::IconButton({
                    .id      = keys.video.hierarchy.add_tip.id,
                    .icon    = UI::Icon::Plus,
                    .tooltip = keys.video.hierarchy.add_tip,
                    .width   = barH + 2.0f,
                    .height  = barH,
                    .onClick = [&] { UI::OpenPopup(keys.video.hierarchy.load_file_menu.id); },
                });
            },
            .extraWindowContent    = [&] {
                DrawLoadMenuPopup(vm);
                DrawUrlModal(vm);
            },
            .onRefresh             = [&] { vm.Dispatch(VideoHierarchyRefreshIntent{}); },
            .onSearch              = [&](std::string q) { vm.Dispatch(VideoHierarchySetSearchIntent{ std::move(q) }); },
            .onViewModeChange      = [&](bool isList) { vm.Dispatch(VideoHierarchySetViewModeIntent{ isList ? VideoViewMode::List : VideoViewMode::Grid }); },
            .onThumbnailSizeChange = [&](float sz) { vm.Dispatch(VideoHierarchySetThumbnailSizeIntent{ sz }); },
            .onSortChange          = [&](VideoSortMode mode) { vm.Dispatch(VideoHierarchySetSortModeIntent{ mode }); },
            .onListSort            = [&](int colId, bool asc, bool) {
                switch (colId) {
                    case 0: vm.Dispatch(VideoHierarchySetSortModeIntent{ asc ? VideoSortMode::NameAsc : VideoSortMode::NameDesc }); break;
                    case 1: vm.Dispatch(VideoHierarchySetSortModeIntent{ VideoSortMode::ResolutionDesc }); break;
                    case 2: vm.Dispatch(VideoHierarchySetSortModeIntent{ VideoSortMode::FrameRateDesc }); break;
                    case 3: vm.Dispatch(VideoHierarchySetSortModeIntent{ VideoSortMode::DurationDesc }); break;
                    default: break;
                }
            },
            .onEmptyClick          = [&] { vm.Dispatch(VideoHierarchySelectIntent{ INVALID_VIDEO_ID }); },
            .onEmptyAction         = [&] { vm.Dispatch(VideoHierarchyOpenFileDialogIntent{}); },
            .onEmptyContextMenu    = [&] {
                UI::MenuItem({
                    .label   = keys.video.hierarchy.load_file_menu,
                    .icon    = UI::Icon::FileVideo,
                    .onClick = [&] { vm.Dispatch(VideoHierarchyOpenFileDialogIntent{}); },
                });

                UI::MenuItem({
                    .label   = keys.video.hierarchy.open_url_menu,
                    .icon    = UI::Icon::Globe,
                    .onClick = [&] { _openUrlModal = true; },
                });

                UI::Divider();

                UI::MenuItem({
                    .label   = keys.common.refresh,
                    .icon    = UI::Icon::Sync,
                    .onClick = [&] { vm.Dispatch(VideoHierarchyRefreshIntent{}); },
                });
            },
            .drawGridItem          = [&](int index) {
                const VideoHierarchyNode& entry = entries[static_cast<size_t>(index)];
                const bool hasPreview = (entry.handle != InvalidTextureHandle);

                UI::ItemCard({
                    .id               = entry.path.empty() ? std::string_view(entry.name) : std::string_view(entry.path),
                    .title            = UI::Raw(entry.name),
                    .thumbnailSize    = state.thumbnailSize,
                    .texture          = hasPreview ? entry.handle : InvalidTextureHandle,
                    .glyph            = hasPreview ? UI::Icon::None : UI::Icon::Video,
                    .glyphColor       = p.accentText,
                    .selected         = (state.selectedVideoId == entry.id),
                    .onClick          = [&] { vm.Dispatch(VideoHierarchySelectIntent{ entry.id }); },
                    .onDoubleClick    = [&] { vm.Dispatch(VideoHierarchyPlayIntent{ entry.id }); },
                    .onDragDropSource = [&] {
                        UI::DragDropSource("VIDEO_ID", &entry.id, sizeof(uint32_t), [&] {
                            UI::Text({
                                .text = UI::Raw(entry.name),
                                .tone = UI::TextTone::Primary,
                            });
                        });
                    },
                    .onContextMenu    = [&] { DrawVideoContextMenu(vm, entry); },
                    .onHover          = [&] { DrawVideoTooltip(entry); },
                });
            },
            .drawListRow           = [&](UI::DataTableScope& t, int index) {
                const VideoHierarchyNode& entry = entries[static_cast<size_t>(index)];
                const std::string idStr = std::to_string(entry.id);
                const bool isSelected = (state.selectedVideoId == entry.id);

                const std::array<UI::TableCell, 4> cells{{
                    {
                        .text              = entry.name,
                        .thumbnail         = entry.handle,
                        .thumbWidth        = 28.0f,
                        .thumbFallbackIcon = UI::Icon::Video,
                        .showThumbnailSlot = true,
                        .tone              = isSelected ? UI::TextTone::Primary : UI::TextTone::Secondary,
                    },
                    {
                        .text = (entry.width > 0 && entry.height > 0) ? std::format("{}x{}", entry.width, entry.height) : "-",
                        .mono = true,
                        .tone = (entry.width > 0 && entry.height > 0) ? UI::TextTone::Secondary : UI::TextTone::Muted,
                    },
                    {
                        .text = (entry.frameRate > 0.0) ? std::format("{:.1f}", entry.frameRate) : "-",
                        .mono = true,
                        .tone = UI::TextTone::Muted,
                    },
                    {
                        .text = FormatVideoDuration(entry.durationSeconds),
                        .mono = true,
                        .tone = UI::TextTone::Muted,
                    },
                }};

                t.Row({
                    .id               = idStr,
                    .selected         = isSelected,
                    .height           = 26.0f,
                    .cells            = cells,
                    .onClick          = [&] { vm.Dispatch(VideoHierarchySelectIntent{ entry.id }); },
                    .onDoubleClick    = [&] { vm.Dispatch(VideoHierarchyPlayIntent{ entry.id }); },
                    .onRightClick     = [&] { vm.Dispatch(VideoHierarchySelectIntent{ entry.id }); },
                    .onHover          = [&] { DrawVideoTooltip(entry); },
                    .onContextMenu    = [&] { DrawVideoContextMenu(vm, entry); },
                    .onDragDropSource = [&] {
                        UI::DragDropSource("VIDEO_ID", &entry.id, sizeof(uint32_t), [&] {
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

    void VideoHierarchyView::DrawLoadMenuPopup(VideoHierarchyViewModel& vm) {
        UI::Popup({
            .id      = keys.video.hierarchy.load_file_menu.id,
            .padding = ImVec2(10.0f, 9.0f),
        }, [&] {
            UI::MenuItem({
                .label   = keys.video.hierarchy.load_file_menu,
                .icon    = UI::Icon::FileVideo,
                .onClick = [&] { vm.Dispatch(VideoHierarchyOpenFileDialogIntent{}); },
            });

            UI::MenuItem({
                .label   = keys.video.hierarchy.open_url_menu,
                .icon    = UI::Icon::Globe,
                .onClick = [&] { _openUrlModal = true; },
            });
        });
    }

    void VideoHierarchyView::DrawUrlModal(VideoHierarchyViewModel& vm) {
        if (_openUrlModal) {
            UI::OpenPopup(keys.video.hierarchy.url_modal.title.id);
            _openUrlModal = false;
        }

        UI::Modal({
            .title         = keys.video.hierarchy.url_modal.title,
            .id            = keys.video.hierarchy.url_modal.title.id,
            .width         = 420.0f,
            .padding       = ImVec2(12.0f, 10.0f),
            .closeOnEscape = true,
            .flags         = ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar,
        }, [&] {
            UI::Text({
                .text     = UI::Raw(std::format("{}  {}", UI::Icon::Globe, LanguageManager::Instance().Get(keys.video.hierarchy.url_modal.title))),
                .tone     = UI::TextTone::Primary,
                .semiBold = true,
            });
            UI::Divider();

            UI::Text({
                .text = keys.video.hierarchy.url_modal.prompt,
                .tone = UI::TextTone::Secondary,
            });
            UI::Space();

            auto submitUrl = [&] {
                if (_urlInput.empty()) return;
                vm.Dispatch(VideoHierarchyLoadUrlIntent{ _urlInput });
                _urlInput.clear();
                UI::CloseCurrentPopup();
            };

            UI::InputText({
                .id          = keys.video.hierarchy.url_modal.placeholder.id,
                .bind        = &_urlInput,
                .placeholder = keys.video.hierarchy.url_modal.placeholder,
                .autoFocus   = true,
                .onSubmit    = [&](std::string) { submitUrl(); },
            });

            UI::Space();

            const float halfW = (396.0f - 8.0f) * 0.5f;
            UI::Button({
                .label    = keys.video.hierarchy.url_modal.load,
                .primary  = true,
                .disabled = _urlInput.empty(),
                .width    = halfW,
                .onClick  = submitUrl,
            });

            UI::SameLine();

            UI::Button({
                .label   = keys.common.cancel,
                .width   = halfW,
                .onClick = [&] {
                    _urlInput.clear();
                    UI::CloseCurrentPopup();
                },
            });
        });
    }

    void VideoHierarchyView::DrawVideoTooltip(const VideoHierarchyNode& node) const {
        UI::InfoTooltip({
            .title = UI::Raw(node.name),
        }, [&](UI::TooltipScope& tt) {
            tt.Section([&](UI::TooltipTable& tbl) {
                tbl.Row({
                    .label     = keys.video.hierarchy.tooltip.id,
                    .value     = UI::Raw(std::format("#{}", node.id)),
                    .highlight = true,
                });

                tbl.Row({
                    .label = keys.video.hierarchy.tooltip.container,
                    .value = UI::Raw(node.extension),
                });

                if (node.width > 0 && node.height > 0) {
                    tbl.Row({
                        .label = keys.video.hierarchy.tooltip.resolution,
                        .value = UI::Raw(std::format("{} x {}", node.width, node.height)),
                    });
                }

                if (node.frameRate > 0.0) {
                    tbl.Row({
                        .label = keys.video.hierarchy.tooltip.frame_rate,
                        .value = UI::Raw(std::format("{:.2f} fps", node.frameRate)),
                    });
                }

                tbl.Row({
                    .label = keys.video.hierarchy.tooltip.duration,
                    .value = UI::Raw(FormatVideoDuration(node.durationSeconds)),
                });

                tbl.Row({
                    .label = keys.video.hierarchy.tooltip.vram,
                    .value = UI::Raw(UI::FormatBytesOrDash(node.gpuMemoryBytes)),
                });

                tbl.Row({
                    .label = keys.video.hierarchy.tooltip.status,
                    .value = node.isPlaying ? keys.video.hierarchy.tooltip.playing : keys.video.hierarchy.tooltip.paused,
                });

                if (!node.path.empty() && node.path != node.name) {
                    tbl.Row({
                        .label = keys.video.hierarchy.tooltip.source,
                        .value = UI::Raw(node.path),
                    });
                }
            });
        });
    }

    void VideoHierarchyView::DrawVideoContextMenu(VideoHierarchyViewModel& vm, const VideoHierarchyNode& node) const {
        if (node.isPlaying) {
            UI::MenuItem({
                .label   = keys.common.pause,
                .icon    = UI::Icon::Pause,
                .onClick = [&] { vm.Dispatch(VideoHierarchyPauseIntent{ node.id }); },
            });
        } else {
            UI::MenuItem({
                .label   = keys.common.play,
                .icon    = UI::Icon::Play,
                .onClick = [&] { vm.Dispatch(VideoHierarchyPlayIntent{ node.id }); },
            });
        }

        UI::MenuItem({
            .label   = keys.common.select,
            .icon    = UI::Icon::Video,
            .onClick = [&] { vm.Dispatch(VideoHierarchySelectIntent{ node.id }); },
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
            .onClick = [&] { vm.Dispatch(VideoHierarchyRefreshIntent{}); },
        });
    }
}
