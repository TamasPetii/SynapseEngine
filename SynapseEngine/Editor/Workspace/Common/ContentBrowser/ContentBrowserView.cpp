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

#include "ContentBrowserView.h"
#include "Editor/Widgets/New/UiWidgets.h"
#include <algorithm>
#include <array>
#include <cctype>
#include <format>
#include <sstream>
#include <utility>

namespace Syn
{
    namespace
    {
        std::string ToUpperStr(const std::string& s) {
            std::string out = s;
            std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) {
                return static_cast<char>(std::toupper(c));
            });
            return out;
        }

        std::string ToLowerStr(const std::string& s) {
            std::string out = s;
            std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) {
                return static_cast<char>(std::tolower(c));
            });
            return out;
        }
    }

    ContentBrowserView::ContentBrowserView(IIconManager* iconManager, std::string windowId)
        : _iconManager(iconManager), _windowId(std::move(windowId)) {}

    void ContentBrowserView::Draw(ContentBrowserViewModel& vm) {
        const ContentBrowserState& state = vm.GetState();

        UI::Window({
            .title   = keys.content_browser.window,
            .id      = _windowId,
            .icon    = UI::Icon::FolderOpen,
            .padding = ImVec2(8.0f, 8.0f),
            .flags   = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse,
        }, [&] {
            DrawTopBar(vm, state);

            UI::Space();

            if (state.showFolderTree) {
                UI::SplitPane({
                    .id                = _windowId,
                    .axis              = UI::SplitAxis::Horizontal,
                    .defaultRatio      = 0.22f,
                    .minFirstSize      = 160.0f,
                    .minSecondSize     = 200.0f,
                    .splitterThickness = 6.0f,
                    .noScrollbar       = true,
                }, [&] {
                    DrawFolderTreeCard(vm, state);
                }, [&] {
                    DrawContentCard(vm, state);
                });
            } else {
                DrawContentCard(vm, state);
            }

            DrawNewFolderModal(vm);
        });
    }

    void ContentBrowserView::DrawTopBar(ContentBrowserViewModel& vm, const ContentBrowserState& state) {
        const float barH = UI::FrameHeight();
        const float btnW = barH + 2.0f;

        UI::Toolbar({
            .id          = _windowId,
            .itemSpacing = 3.0f,
        }, [&](UI::ToolbarScope& t) {
            t.Left([&] {
                UI::IconButton({
                    .id       = keys.content_browser.back_tip.id,
                    .icon     = UI::Icon::ArrowLeft,
                    .tooltip  = keys.content_browser.back_tip,
                    .disabled = !state.canGoBack,
                    .width    = btnW,
                    .height   = barH,
                    .onClick  = [&] { vm.Dispatch(NavigateBackIntent{}); },
                });

                t.NextItem();

                UI::IconButton({
                    .id       = keys.content_browser.forward_tip.id,
                    .icon     = UI::Icon::ArrowRight,
                    .tooltip  = keys.content_browser.forward_tip,
                    .disabled = !state.canGoForward,
                    .width    = btnW,
                    .height   = barH,
                    .onClick  = [&] { vm.Dispatch(NavigateForwardIntent{}); },
                });

                t.NextItem();

                UI::IconButton({
                    .id       = keys.content_browser.up_tip.id,
                    .icon     = UI::Icon::ArrowUp,
                    .tooltip  = keys.content_browser.up_tip,
                    .disabled = !state.canGoUp,
                    .width    = btnW,
                    .height   = barH,
                    .onClick  = [&] { vm.Dispatch(NavigateUpIntent{}); },
                });

                t.NextItem();

                UI::IconButton({
                    .id      = keys.content_browser.home_tip.id,
                    .icon    = UI::Icon::Home,
                    .tooltip = keys.content_browser.home_tip,
                    .width   = btnW,
                    .height  = barH,
                    .onClick = [&] { vm.Dispatch(NavigateHomeIntent{}); },
                });

                t.NextItem();

                UI::IconButton({
                    .id      = keys.content_browser.refresh_tip.id,
                    .icon    = UI::Icon::Sync,
                    .tooltip = keys.content_browser.refresh_tip,
                    .width   = btnW,
                    .height  = barH,
                    .onClick = [&] { vm.Dispatch(RefreshDirectoryIntent{}); },
                });

                t.NextItem();

                UI::IconButton({
                    .id      = keys.content_browser.folders_card.id,
                    .icon    = UI::Icon::Columns,
                    .tooltip = state.showFolderTree ? keys.content_browser.hide_folders_tip : keys.content_browser.show_folders_tip,
                    .active  = state.showFolderTree,
                    .width   = btnW,
                    .height  = barH,
                    .onClick = [&] { vm.Dispatch(ToggleFolderTreeIntent{ !state.showFolderTree }); },
                });

                UI::SameLine(8.0f);

                const float fallbackRightW = (btnW * 3.0f) + 6.0f + 8.0f;
                const float availMiddle = t.AvailableLeftWidth(64.0f, fallbackRightW);
                const bool showSearch = (availMiddle > 170.0f);
                const float searchW = showSearch ? std::clamp(availMiddle * 0.28f, 130.0f, 220.0f) : 0.0f;
                const float breadcrumbW = std::max(64.0f, availMiddle - (showSearch ? (searchW + 8.0f) : 0.0f));

                const auto segments = BuildBreadcrumbSegments(state);
                std::vector<UI::BreadcrumbItem> crumbItems;
                crumbItems.reserve(segments.size());
                for (size_t i = 0; i < segments.size(); ++i) {
                    crumbItems.push_back({
                        .label = UI::Raw(segments[i].label),
                        .icon  = (i == 0) ? UI::Icon::Folder : UI::Icon::None,
                    });
                }

                UI::BreadcrumbBar({
                    .id              = _windowId,
                    .items           = crumbItems,
                    .width           = breadcrumbW,
                    .overflowTooltip = keys.content_browser.overflow_tip,
                    .onSelect        = [&](size_t idx) {
                        if (idx < segments.size()) vm.Dispatch(ChangeDirectoryIntent{ segments[idx].fullPath });
                    },
                });

                if (showSearch) {
                    UI::SameLine(8.0f);
                    UI::SearchBar({
                        .id          = keys.content_browser.search_assets.id,
                        .value       = state.searchQuery,
                        .placeholder = state.recursiveSearch ? keys.content_browser.search_recursive : keys.content_browser.search_assets,
                        .width       = searchW,
                        .onChange    = [&](std::string query) { vm.Dispatch(SetSearchQueryIntent{ std::move(query) }); },
                    });
                }
            });

            t.Right([&] {
                const bool filterActive = (state.assetFilter != ContentAssetFilter::All);
                UI::IconButton({
                    .id      = keys.content_browser.filter_tip.id,
                    .icon    = UI::Icon::Filter,
                    .tooltip = filterActive
                        ? UI::Fmt(keys.content_browser.filter_active_fmt, ContentBrowserViewModel::GetFilterLabel(state.assetFilter))
                        : UI::UiText(keys.content_browser.filter_tip),
                    .active  = filterActive,
                    .width   = btnW,
                    .height  = barH,
                    .onClick = [&] { UI::OpenPopup(keys.content_browser.filter_tip.id); },
                });

                t.NextItem();

                const bool isList = (state.viewMode == ContentViewMode::List);
                UI::IconButton({
                    .id      = keys.content_browser.settings.view_mode.id,
                    .icon    = isList ? UI::Icon::Grid : UI::Icon::List,
                    .tooltip = isList ? keys.content_browser.switch_grid_tip : keys.content_browser.switch_list_tip,
                    .width   = btnW,
                    .height  = barH,
                    .onClick = [&] { vm.Dispatch(SetViewModeIntent{ isList ? ContentViewMode::Grid : ContentViewMode::List }); },
                });

                t.NextItem();

                UI::IconButton({
                    .id      = keys.content_browser.settings_tip.id,
                    .icon    = UI::Icon::Cog,
                    .tooltip = keys.content_browser.settings_tip,
                    .width   = btnW,
                    .height  = barH,
                    .onClick = [&] { UI::OpenPopup(keys.content_browser.settings_tip.id); },
                });
            });
        });

        DrawFilterPopup(vm, state);
        DrawSettingsPopup(vm, state);
    }

    void ContentBrowserView::DrawFilterPopup(ContentBrowserViewModel& vm, const ContentBrowserState& state) {
        static constexpr std::array<ContentAssetFilter, 8> filters{{
            ContentAssetFilter::All,
            ContentAssetFilter::Folders,
            ContentAssetFilter::Models,
            ContentAssetFilter::Textures,
            ContentAssetFilter::Shaders,
            ContentAssetFilter::Audio,
            ContentAssetFilter::Video,
            ContentAssetFilter::Data,
        }};

        UI::Popup({
            .id      = keys.content_browser.filter_tip.id,
            .padding = ImVec2(10.0f, 9.0f),
        }, [&] {
            UI::Text({
                .text     = keys.content_browser.filter.title,
                .tone     = UI::TextTone::Primary,
                .semiBold = true,
            });
            UI::Divider();

            for (ContentAssetFilter f : filters) {
                UI::MenuItem({
                    .label    = UI::Raw(ContentBrowserViewModel::GetFilterLabel(f)),
                    .selected = (state.assetFilter == f),
                    .onClick  = [&] { vm.Dispatch(SetAssetFilterIntent{ f }); },
                });
            }
        });
    }

    void ContentBrowserView::DrawSettingsPopup(ContentBrowserViewModel& vm, const ContentBrowserState& state) {
        static const std::array<UI::SegmentedTabOption<ContentViewMode>, 2> viewModeOptions{{
            { ContentViewMode::Grid, keys.content_browser.settings.grid, UI::Icon::Grid },
            { ContentViewMode::List, keys.content_browser.settings.list, UI::Icon::List },
        }};

        static const std::array<UI::SelectOption<ContentSortMode>, 6> sortOptions{{
            { ContentSortMode::NameAsc,  keys.content_browser.sort.name_asc  },
            { ContentSortMode::NameDesc, keys.content_browser.sort.name_desc },
            { ContentSortMode::TypeAsc,  keys.content_browser.sort.type_asc  },
            { ContentSortMode::TypeDesc, keys.content_browser.sort.type_desc },
            { ContentSortMode::SizeDesc, keys.content_browser.sort.size_desc },
            { ContentSortMode::SizeAsc,  keys.content_browser.sort.size_asc  },
        }};

        UI::Popup({
            .id      = keys.content_browser.settings_tip.id,
            .width   = 270.0f,
            .padding = ImVec2(10.0f, 9.0f),
        }, [&] {
            UI::Text({
                .text     = keys.content_browser.settings.title,
                .tone     = UI::TextTone::Primary,
                .semiBold = true,
            });
            UI::Divider();

            UI::Text({
                .text = keys.content_browser.settings.thumbnail_size,
                .tone = UI::TextTone::Secondary,
            });
            UI::SliderFloat({
                .id       = keys.content_browser.settings.thumbnail_size.id,
                .value    = state.thumbnailSize,
                .min      = 56.0f,
                .max      = 160.0f,
                .format   = "%.0f px",
                .width    = 270.0f,
                .onChange = [&](float v) { vm.Dispatch(SetThumbnailSizeIntent{ v }); },
            });

            UI::Space();

            UI::Text({
                .text = keys.content_browser.settings.view_mode,
                .tone = UI::TextTone::Secondary,
            });
            UI::SegmentedTabs<ContentViewMode>({
                .id       = keys.content_browser.settings.view_mode.id,
                .value    = state.viewMode,
                .height   = 28.0f,
                .options  = viewModeOptions,
                .onChange = [&](ContentViewMode mode) { vm.Dispatch(SetViewModeIntent{ mode }); },
            });

            UI::Space();

            UI::Text({
                .text = keys.content_browser.settings.sort_by,
                .tone = UI::TextTone::Secondary,
            });
            UI::Select<ContentSortMode>({
                .id       = keys.content_browser.settings.sort_by.id,
                .value    = state.sortMode,
                .options  = sortOptions,
                .width    = 270.0f,
                .onChange = [&](ContentSortMode mode) { vm.Dispatch(SetSortModeIntent{ mode }); },
            });

            UI::Divider();

            UI::Checkbox({
                .label    = keys.content_browser.settings.show_folders,
                .value    = state.showFolderTree,
                .onChange = [&](bool v) { vm.Dispatch(ToggleFolderTreeIntent{ v }); },
            });

            UI::Checkbox({
                .label    = keys.content_browser.settings.show_extensions,
                .value    = state.showFileExtensions,
                .onChange = [&](bool v) { vm.Dispatch(SetShowFileExtensionsIntent{ v }); },
            });

            UI::Checkbox({
                .label    = keys.content_browser.settings.show_hidden,
                .value    = state.showHiddenFiles,
                .onChange = [&](bool v) { vm.Dispatch(SetShowHiddenFilesIntent{ v }); },
            });

            UI::Checkbox({
                .label    = keys.content_browser.settings.recursive_search,
                .value    = state.recursiveSearch,
                .onChange = [&](bool v) { vm.Dispatch(SetRecursiveSearchIntent{ v }); },
            });

            UI::Checkbox({
                .label    = keys.content_browser.settings.restrict_root,
                .value    = state.restrictToProjectRoot,
                .onChange = [&](bool v) { vm.Dispatch(SetRestrictToProjectRootIntent{ v }); },
            });
        });
    }

    void ContentBrowserView::DrawNewFolderModal(ContentBrowserViewModel& vm) {
        if (_openNewFolderModal) {
            UI::OpenPopup(keys.content_browser.new_folder.title.id);
            _openNewFolderModal = false;
        }

        UI::Modal({
            .title         = keys.content_browser.new_folder.title,
            .id            = keys.content_browser.new_folder.title.id,
            .width         = 300.0f,
            .padding       = ImVec2(10.0f, 9.0f),
            .closeOnEscape = true,
            .flags         = ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar,
        }, [&] {
            UI::Text({
                .text     = UI::Raw(std::format("{}  {}", UI::Icon::FolderPlus, LanguageManager::Instance().Get(keys.content_browser.new_folder.title))),
                .tone     = UI::TextTone::Primary,
                .semiBold = true,
            });
            UI::Divider();

            auto submitFolder = [&] {
                if (_newFolderName.empty()) return;
                vm.Dispatch(CreateFolderIntent{ _newFolderName });
                _newFolderName.clear();
                UI::CloseCurrentPopup();
            };

            UI::InputText({
                .id          = keys.content_browser.new_folder.placeholder.id,
                .bind        = &_newFolderName,
                .placeholder = keys.content_browser.new_folder.placeholder,
                .autoFocus   = true,
                .onSubmit    = [&](std::string) { submitFolder(); },
            });

            UI::Space();

            const float halfW = (280.0f - 8.0f) * 0.5f;
            UI::Button({
                .label    = keys.content_browser.new_folder.create,
                .primary  = true,
                .disabled = _newFolderName.empty(),
                .width    = halfW,
                .onClick  = submitFolder,
            });

            UI::SameLine();

            UI::Button({
                .label   = keys.common.cancel,
                .width   = halfW,
                .onClick = [&] {
                    _newFolderName.clear();
                    UI::CloseCurrentPopup();
                },
            });
        });
    }

    void ContentBrowserView::DrawFolderTreeCard(ContentBrowserViewModel& vm, const ContentBrowserState& state) {
        UI::Card({
            .title = keys.content_browser.folders_card,
            .icon  = UI::Icon::Folder,
        }, [&] {
            const float treeH = UI::RemainingHeight(12.0f, 60.0f);

            UI::InsetPanel({
                .id      = keys.content_browser.folders_card.id,
                .size    = ImVec2(0.0f, treeH),
                .padding = ImVec2(6.0f, 6.0f),
                .flags   = ImGuiWindowFlags_None,
            }, [&] {
                if (state.flatFolderNodes.empty()) {
                    UI::Text({
                        .text = keys.content_browser.empty_folders,
                        .tone = UI::TextTone::Muted,
                    });
                } else {
                    const auto nodes = state.flatFolderNodes;
                    UI::ClippedList(static_cast<int>(nodes.size()), 26.0f, 2.0f, [&](int row) {
                        const FolderTreeNode& node = nodes[static_cast<size_t>(row)];

                        const UI::TreeRowActionResult res = UI::TreeRow({
                            .id                   = node.id,
                            .label                = UI::Raw(node.name),
                            .icon                 = (node.isExpanded || node.isSelected) ? UI::Icon::FolderOpen : UI::Icon::Folder,
                            .depth                = node.depth,
                            .isLastSibling        = node.isLastSibling,
                            .ancestorContinueMask = node.ancestorContinueMask,
                            .hasChildren          = node.hasChildren,
                            .expanded             = node.isExpanded,
                            .selected             = node.isSelected,
                            .showVisibilityToggle = false,
                            .showLockToggle       = false,
                            .rowHeight            = 26.0f,
                            .onContextMenu        = [&] {
                                UI::MenuItem({
                                    .label   = keys.content_browser.menu.open,
                                    .icon    = UI::Icon::FolderOpen,
                                    .onClick = [&] { vm.Dispatch(ChangeDirectoryIntent{ node.path }); },
                                });

                                UI::MenuItem({
                                    .label   = keys.content_browser.menu.new_folder,
                                    .icon    = UI::Icon::FolderPlus,
                                    .onClick = [&] {
                                        vm.Dispatch(ChangeDirectoryIntent{ node.path });
                                        _newFolderName.clear();
                                        _openNewFolderModal = true;
                                    },
                                });

                                UI::Divider();

                                UI::MenuItem({
                                    .label   = keys.common.expand_all,
                                    .icon    = UI::Icon::ExpandAll,
                                    .onClick = [&] { vm.Dispatch(ExpandAllFoldersIntent{}); },
                                });

                                UI::MenuItem({
                                    .label   = keys.common.collapse_all,
                                    .icon    = UI::Icon::CollapseAll,
                                    .onClick = [&] { vm.Dispatch(CollapseAllFoldersIntent{}); },
                                });

                                UI::Divider();

                                UI::MenuItem({
                                    .label   = keys.content_browser.menu.copy_relative_path,
                                    .icon    = UI::Icon::Copy,
                                    .onClick = [&] { UI::CopyToClipboard(GetRelativeDisplayPath(node.path, state.rootPath)); },
                                });

                                UI::MenuItem({
                                    .label   = keys.content_browser.menu.copy_full_path,
                                    .icon    = UI::Icon::Copy,
                                    .onClick = [&] { UI::CopyToClipboard(node.path); },
                                });

                                UI::Divider();

                                UI::MenuItem({
                                    .label   = keys.common.refresh,
                                    .icon    = UI::Icon::Sync,
                                    .onClick = [&] { vm.Dispatch(RefreshDirectoryIntent{}); },
                                });
                            },
                        });

                        if (res.toggleExpand) vm.Dispatch(ToggleFolderExpandIntent{ node.path });
                        if (res.clicked) vm.Dispatch(ChangeDirectoryIntent{ node.path });
                    });
                }

                UI::ContextMenu({
                    .id       = "cb.folders.empty",
                    .onWindow = true,
                }, [&] {
                    UI::MenuItem({
                        .label   = keys.content_browser.menu.new_folder,
                        .icon    = UI::Icon::FolderPlus,
                        .onClick = [&] {
                            _newFolderName.clear();
                            _openNewFolderModal = true;
                        },
                    });

                    UI::Divider();

                    UI::MenuItem({
                        .label   = keys.common.expand_all,
                        .icon    = UI::Icon::ExpandAll,
                        .onClick = [&] { vm.Dispatch(ExpandAllFoldersIntent{}); },
                    });

                    UI::MenuItem({
                        .label   = keys.common.collapse_all,
                        .icon    = UI::Icon::CollapseAll,
                        .onClick = [&] { vm.Dispatch(CollapseAllFoldersIntent{}); },
                    });

                    UI::Divider();

                    UI::MenuItem({
                        .label   = keys.common.refresh,
                        .icon    = UI::Icon::Sync,
                        .onClick = [&] { vm.Dispatch(RefreshDirectoryIntent{}); },
                    });
                });
            });
        });
    }

    void ContentBrowserView::DrawContentCard(ContentBrowserViewModel& vm, const ContentBrowserState& state) {
        UI::Card({
            .title = keys.content_browser.content_card,
            .icon  = UI::Icon::FolderOpen,
        }, [&] {
            const float contentH = UI::RemainingHeight(12.0f, 60.0f);

            if (!state.filteredEntries.empty() && state.viewMode == ContentViewMode::List) {
                DrawContentList(vm, state, contentH);
                return;
            }

            UI::InsetPanel({
                .id      = keys.content_browser.content_card.id,
                .size    = ImVec2(0.0f, contentH),
                .padding = ImVec2(8.0f, 8.0f),
                .flags   = ImGuiWindowFlags_None,
            }, [&] {
                if (state.filteredEntries.empty()) {
                    const bool isFiltered = !state.searchQuery.empty() || state.assetFilter != ContentAssetFilter::All;
                    UI::EmptyState({
                        .icon        = isFiltered ? UI::Icon::Filter : UI::Icon::FolderOpen,
                        .title       = isFiltered ? keys.content_browser.empty_filtered : keys.content_browser.empty_folder,
                        .actionLabel = isFiltered ? UI::UiText(keys.content_browser.clear_filters) : UI::UiText{},
                        .onAction    = [&] {
                            vm.Dispatch(SetSearchQueryIntent{ "" });
                            vm.Dispatch(SetAssetFilterIntent{ ContentAssetFilter::All });
                        },
                    });
                } else {
                    DrawContentGrid(vm, state);
                }

                UI::OnEmptySpaceClick([&] {
                    vm.Dispatch(SelectEntryIntent{ "" });
                });

                UI::ContextMenu({
                    .id       = "cb.content.empty",
                    .onWindow = true,
                }, [&] {
                    DrawEmptyContextMenu(vm, state);
                });
            });
        });
    }

    void ContentBrowserView::DrawContentGrid(ContentBrowserViewModel& vm, const ContentBrowserState& state) {
        const auto entries = state.filteredEntries;
        const bool showExt = state.showFileExtensions;
        const std::string rootPath = state.rootPath;

        UI::ItemCardGrid({
            .id            = keys.content_browser.content_card.id,
            .itemCount     = static_cast<int>(entries.size()),
            .thumbnailSize = state.thumbnailSize,
            .spacing       = 10.0f,
        }, [&](int index) {
            const FileEntry& entry = entries[static_cast<size_t>(index)];
            const AssetVisualStyle style = GetVisualStyleForEntry(entry);
            const std::string title = GetDisplayTitle(entry, showExt);

            UI::ItemCard({
                .id               = entry.path,
                .title            = UI::Raw(title),
                .thumbnailSize    = state.thumbnailSize,
                .glyph            = style.glyph,
                .glyphColor       = style.color,
                .badge            = style.badge,
                .accentColor      = style.color,
                .selected         = (state.selectedPath == entry.path),
                .onClick          = [&] { vm.Dispatch(SelectEntryIntent{ entry.path }); },
                .onDoubleClick    = [&] { if (entry.isDirectory) vm.Dispatch(ChangeDirectoryIntent{ entry.path }); },
                .onDragDropSource = [&] {
                    const std::string payloadType = GetPayloadType(entry.extension);
                    UI::DragDropSource(payloadType, entry.path.c_str(), entry.path.size() + 1, [&] {
                        UI::Text({
                            .text = UI::Raw(entry.name),
                            .tone = UI::TextTone::Primary,
                        });
                    });
                },
                .onContextMenu    = [&] { DrawEntryContextMenu(vm, entry, rootPath); },
                .onHover          = [&] { DrawEntryTooltip(entry, rootPath); },
            });
        });
    }

    void ContentBrowserView::DrawContentList(ContentBrowserViewModel& vm, const ContentBrowserState& state, float tableHeight) {
        const auto entries = state.filteredEntries;

        const std::array<UI::TableColumnDef, 3> columns{{
            {
                .id          = 0,
                .label       = keys.content_browser.col_name,
                .width       = 0.56f,
                .stretch     = true,
                .defaultSort = true,
            },
            {
                .id      = 1,
                .label   = keys.content_browser.col_type,
                .width   = 0.24f,
                .stretch = true,
            },
            {
                .id         = 2,
                .label      = keys.content_browser.col_size,
                .width      = 0.20f,
                .stretch    = true,
                .preferDesc = true,
            },
        }};

        UI::DataTable({
            .id          = keys.content_browser.col_name.id,
            .columns     = columns,
            .isEmpty     = entries.empty(),
            .sortable    = true,
            .resizable   = true,
            .autoResizeY = false,
            .size        = ImVec2(0.0f, tableHeight),
            .onSort      = [&](int colId, bool asc, bool) {
                if (colId == 0) vm.Dispatch(SetSortModeIntent{ asc ? ContentSortMode::NameAsc : ContentSortMode::NameDesc });
                else if (colId == 1) vm.Dispatch(SetSortModeIntent{ asc ? ContentSortMode::TypeAsc : ContentSortMode::TypeDesc });
                else vm.Dispatch(SetSortModeIntent{ asc ? ContentSortMode::SizeAsc : ContentSortMode::SizeDesc });
            },
        }, [&](UI::DataTableScope& t) {
            t.ClippedRows(static_cast<int>(entries.size()), [&](int row) {
                const FileEntry& entry = entries[static_cast<size_t>(row)];
                const AssetVisualStyle style = GetVisualStyleForEntry(entry);
                const bool isSelected = (state.selectedPath == entry.path);
                const std::string displayTitle = GetDisplayTitle(entry, state.showFileExtensions);

                const std::array<UI::TableCell, 3> cells{{
                    {
                        .text      = displayTitle,
                        .icon      = style.glyph ? style.glyph : UI::Icon::File,
                        .iconColor = style.color,
                        .tone      = isSelected ? UI::TextTone::Primary : UI::TextTone::Secondary,
                    },
                    {
                        .text = ContentBrowserViewModel::GetEntryTypeLabel(entry),
                        .tone = UI::TextTone::Muted,
                    },
                    {
                        .text = entry.isDirectory ? std::string("--") : UI::FormatBytes(entry.sizeBytes),
                        .mono = true,
                        .tone = entry.isDirectory ? UI::TextTone::Muted : UI::TextTone::Secondary,
                    },
                }};

                t.Row({
                    .id               = entry.path,
                    .selected         = isSelected,
                    .height           = 24.0f,
                    .cells            = cells,
                    .onClick          = [&] { vm.Dispatch(SelectEntryIntent{ entry.path }); },
                    .onDoubleClick    = [&] { if (entry.isDirectory) vm.Dispatch(ChangeDirectoryIntent{ entry.path }); },
                    .onRightClick     = [&] { vm.Dispatch(SelectEntryIntent{ entry.path }); },
                    .onHover          = [&] { DrawEntryTooltip(entry, state.rootPath); },
                    .onContextMenu    = [&] { DrawEntryContextMenu(vm, entry, state.rootPath); },
                    .onDragDropSource = [&] {
                        const std::string payloadType = GetPayloadType(entry.extension);
                        UI::DragDropSource(payloadType, entry.path.c_str(), entry.path.size() + 1, [&] {
                            UI::Text({
                                .text = UI::Raw(entry.name),
                                .tone = UI::TextTone::Primary,
                            });
                        });
                    },
                });
            });
        });
    }

    void ContentBrowserView::DrawEntryTooltip(const FileEntry& entry, const std::string& rootPath) const {
        UI::InfoTooltip({
            .title = UI::Raw(entry.name),
        }, [&](UI::TooltipScope& tt) {
            tt.Section([&](UI::TooltipTable& tbl) {
                tbl.Row({
                    .label     = keys.content_browser.tooltip.type,
                    .value     = UI::Raw(ContentBrowserViewModel::GetEntryTypeLabel(entry)),
                    .highlight = true,
                });

                if (!entry.isDirectory) {
                    tbl.Row({
                        .label = keys.content_browser.tooltip.size,
                        .value = UI::Raw(UI::FormatBytes(entry.sizeBytes)),
                    });

                    if (!entry.extension.empty()) {
                        tbl.Row({
                            .label = keys.content_browser.tooltip.extension,
                            .value = UI::Raw(ToUpperStr(entry.extension.substr(1))),
                        });
                    }
                }

                tbl.Row({
                    .label = keys.content_browser.tooltip.path,
                    .value = UI::Raw(GetRelativeDisplayPath(entry.path, rootPath)),
                });
            });
        });
    }

    void ContentBrowserView::DrawEntryContextMenu(ContentBrowserViewModel& vm, const FileEntry& entry, const std::string& rootPath) {
        if (entry.isDirectory) {
            UI::MenuItem({
                .label   = keys.content_browser.menu.open_folder,
                .icon    = UI::Icon::FolderOpen,
                .onClick = [&] { vm.Dispatch(ChangeDirectoryIntent{ entry.path }); },
            });
            UI::Divider();
        }

        UI::MenuItem({
            .label   = keys.content_browser.menu.copy_relative_path,
            .icon    = UI::Icon::Copy,
            .onClick = [&] { UI::CopyToClipboard(GetRelativeDisplayPath(entry.path, rootPath)); },
        });

        UI::MenuItem({
            .label   = keys.content_browser.menu.copy_full_path,
            .icon    = UI::Icon::Copy,
            .onClick = [&] { UI::CopyToClipboard(entry.path); },
        });

        UI::MenuItem({
            .label   = keys.content_browser.menu.copy_name,
            .icon    = UI::Icon::Copy,
            .onClick = [&] { UI::CopyToClipboard(entry.name); },
        });

        UI::Divider();

        UI::MenuItem({
            .label   = keys.common.refresh,
            .icon    = UI::Icon::Sync,
            .onClick = [&] { vm.Dispatch(RefreshDirectoryIntent{}); },
        });
    }

    void ContentBrowserView::DrawEmptyContextMenu(ContentBrowserViewModel& vm, const ContentBrowserState& state) {
        UI::MenuItem({
            .label   = keys.content_browser.menu.new_folder,
            .icon    = UI::Icon::FolderPlus,
            .onClick = [&] {
                _newFolderName.clear();
                _openNewFolderModal = true;
            },
        });

        UI::MenuItem({
            .label   = keys.common.refresh,
            .icon    = UI::Icon::Sync,
            .onClick = [&] { vm.Dispatch(RefreshDirectoryIntent{}); },
        });

        if (!state.searchQuery.empty() || state.assetFilter != ContentAssetFilter::All) {
            UI::Divider();
            UI::MenuItem({
                .label   = keys.content_browser.clear_filters,
                .icon    = UI::Icon::Times,
                .onClick = [&] {
                    vm.Dispatch(SetSearchQueryIntent{ "" });
                    vm.Dispatch(SetAssetFilterIntent{ ContentAssetFilter::All });
                },
            });
        }
    }

    ContentBrowserView::AssetVisualStyle ContentBrowserView::GetVisualStyleForEntry(const FileEntry& entry) {
        AssetVisualStyle style{};

        if (entry.isDirectory) {
            style.glyph = UI::Icon::Folder;
            style.color = ImVec4(0.765f, 0.600f, 0.320f, 1.0f);
            return style;
        }

        if (entry.extension.size() > 1) {
            style.badge = ToUpperStr(entry.extension.substr(1));
            if (style.badge.size() > 5) style.badge.resize(5);
        }

        switch (ContentBrowserViewModel::ClassifyEntry(entry)) {
            case ContentAssetFilter::Models:
                style.glyph = UI::Icon::Cube;
                style.color = ImVec4(0.390f, 0.610f, 0.880f, 1.0f);
                break;
            case ContentAssetFilter::Textures:
                style.glyph = UI::Icon::Image;
                style.color = ImVec4(0.380f, 0.690f, 0.490f, 1.0f);
                break;
            case ContentAssetFilter::Shaders:
                style.glyph = UI::Icon::FileCode;
                style.color = ImVec4(0.620f, 0.500f, 0.820f, 1.0f);
                break;
            case ContentAssetFilter::Audio:
                style.glyph = UI::Icon::FileAudio;
                style.color = ImVec4(0.800f, 0.450f, 0.440f, 1.0f);
                break;
            case ContentAssetFilter::Video:
                style.glyph = UI::Icon::FileVideo;
                style.color = ImVec4(0.750f, 0.480f, 0.660f, 1.0f);
                break;
            case ContentAssetFilter::Data:
            default:
                if (entry.extension == ".ttf" || entry.extension == ".otf") {
                    style.glyph = UI::Icon::Font;
                    style.color = ImVec4(0.700f, 0.640f, 0.540f, 1.0f);
                } else {
                    style.glyph = UI::Icon::FileAlt;
                    style.color = ImVec4(0.560f, 0.540f, 0.510f, 1.0f);
                }
                break;
        }

        return style;
    }

    std::string ContentBrowserView::GetPayloadType(const std::string& extension) {
        if (extension == ".obj" || extension == ".fbx" || extension == ".gltf" || extension == ".glb" ||
            extension == ".usd" || extension == ".usda" || extension == ".usdc") {
            return "Model";
        }
        if (extension == ".png" || extension == ".jpg" || extension == ".jpeg" || extension == ".tga" ||
            extension == ".hdr" || extension == ".exr" || extension == ".dds" || extension == ".ktx2") {
            return "Texture";
        }
        return "FILE_PATH";
    }

    std::string ContentBrowserView::GetDisplayTitle(const FileEntry& entry, bool showExtension) {
        if (entry.isDirectory || showExtension || entry.extension.empty()) return entry.name;
        if (entry.name.size() > entry.extension.size()) return entry.name.substr(0, entry.name.size() - entry.extension.size());
        return entry.name;
    }

    std::string ContentBrowserView::GetRelativeDisplayPath(const std::string& path, const std::string& rootPath) {
        if (rootPath.empty() || path.empty()) return path;
#ifdef _WIN32
        const std::string pLow = ToLowerStr(path);
        const std::string rLow = ToLowerStr(rootPath);
#else
        const std::string& pLow = path;
        const std::string& rLow = rootPath;
#endif
        const size_t slashPos = rootPath.find_last_of('/');
        const std::string rootName = (slashPos == std::string::npos) ? rootPath : rootPath.substr(slashPos + 1);

        if (pLow == rLow) return rootName;
        if (pLow.size() > rLow.size() && pLow.compare(0, rLow.size(), rLow) == 0 && path[rLow.size()] == '/') {
            return rootName + path.substr(rLow.size());
        }
        return path;
    }

    std::vector<ContentBrowserView::BreadcrumbSegment> ContentBrowserView::BuildBreadcrumbSegments(const ContentBrowserState& state) {
        std::vector<BreadcrumbSegment> segments;
        if (state.currentPath.empty()) return segments;

        if (!state.rootPath.empty()) {
#ifdef _WIN32
            const std::string curLow = ToLowerStr(state.currentPath);
            const std::string rootLow = ToLowerStr(state.rootPath);
#else
            const std::string& curLow = state.currentPath;
            const std::string& rootLow = state.rootPath;
#endif
            const bool insideRoot = (curLow == rootLow) ||
                (curLow.size() > rootLow.size() && curLow.compare(0, rootLow.size(), rootLow) == 0 &&
                 (rootLow.back() == '/' || state.currentPath[rootLow.size()] == '/'));

            if (insideRoot) {
                const size_t slashPos = state.rootPath.find_last_of('/');
                const std::string rootName = (slashPos == std::string::npos) ? state.rootPath : state.rootPath.substr(slashPos + 1);
                segments.push_back({ rootName, state.rootPath });

                if (state.currentPath.size() > state.rootPath.size()) {
                    std::string tail = state.currentPath.substr(state.rootPath.size());
                    if (!tail.empty() && tail[0] == '/') tail.erase(tail.begin());

                    std::string acc = state.rootPath;
                    std::istringstream iss(tail);
                    std::string part;
                    while (std::getline(iss, part, '/')) {
                        if (part.empty()) continue;
                        if (acc.back() != '/') acc.push_back('/');
                        acc += part;
                        segments.push_back({ part, acc });
                    }
                }
                return segments;
            }
        }

        std::string acc;
        if (state.currentPath[0] == '/') {
            segments.push_back({ "/", "/" });
            acc = "/";
        }

        std::istringstream iss(state.currentPath);
        std::string part;
        while (std::getline(iss, part, '/')) {
            if (part.empty()) continue;
            if (!acc.empty() && acc.back() != '/') acc.push_back('/');
            acc += part;
            segments.push_back({ part, acc });
        }

        return segments;
    }
}
