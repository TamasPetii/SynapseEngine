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

#include "ResourceBrowser.h"
#include "Editor/Widgets/New/Containers/Card.h"
#include "Editor/Widgets/New/Containers/InsetPanel.h"
#include "Editor/Widgets/New/Containers/Popup.h"
#include "Editor/Widgets/New/Containers/Window.h"
#include "Editor/Widgets/New/Controls/Button.h"
#include "Editor/Widgets/New/Controls/Numeric.h"
#include "Editor/Widgets/New/Controls/Text.h"
#include "Editor/Widgets/New/Core/UiModifiers.h"
#include "Editor/Widgets/New/Data/ItemCardGrid.h"
#include "Editor/Widgets/New/Layout/EmptyState.h"
#include "Editor/Widgets/New/Layout/SegmentedTabs.h"
#include "Editor/Widgets/New/Layout/Toolbar.h"
#include <array>
#include <string>

namespace Syn::UI
{
    void ResourceBrowserBase::Render(const ResourceBrowserRenderDesc& desc) {
        const std::string_view stableId = !desc.id.empty() ? desc.id : desc.windowTitle.StableId();
        const std::string settingsPopupId = std::string(stableId) + ".settings";

        Window({
            .title   = desc.windowTitle,
            .id      = stableId,
            .icon    = desc.icon,
            .padding = ImVec2(8.0f, 8.0f),
            .flags   = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse,
        }, [&] {
            const float barH = FrameHeight();
            const float btnW = barH + 2.0f;

            Toolbar({
                .id          = stableId,
                .itemSpacing = 3.0f,
            }, [&](ToolbarScope& t) {
                t.Left([&] {
                    if (desc.leftToolbarPrefix) {
                        desc.leftToolbarPrefix();
                        t.NextItem();
                    }

                    IconButton({
                        .id      = keys.common.refresh.id,
                        .icon    = Icon::Sync,
                        .tooltip = desc.refreshTip,
                        .width   = btnW,
                        .height  = barH,
                        .onClick = desc.onRefresh,
                    });

                    SameLine(6.0f);

                    const float fallbackRightW = (btnW * 2.0f) + 3.0f + 6.0f;
                    const float searchW = t.AvailableLeftWidth(60.0f, fallbackRightW);

                    SearchBar({
                        .id          = desc.searchPlaceholder.StableId(),
                        .value       = desc.searchQuery,
                        .placeholder = desc.searchPlaceholder,
                        .width       = searchW,
                        .onChange    = desc.onSearch,
                    });
                });

                t.Right([&] {
                    IconButton({
                        .id      = keys.common.view_mode.id,
                        .icon    = desc.isListView ? Icon::Grid : Icon::List,
                        .tooltip = desc.isListView ? desc.switchGridTip : desc.switchListTip,
                        .width   = btnW,
                        .height  = barH,
                        .onClick = [&] { if (desc.onViewModeChange) desc.onViewModeChange(!desc.isListView); },
                    });

                    t.NextItem();

                    IconButton({
                        .id      = keys.common.settings.id,
                        .icon    = Icon::Cog,
                        .tooltip = desc.settingsTip,
                        .width   = btnW,
                        .height  = barH,
                        .onClick = [&] { OpenPopup(settingsPopupId); },
                    });
                });
            });

            Popup({
                .id      = settingsPopupId,
                .width   = 255.0f,
                .padding = ImVec2(10.0f, 9.0f),
            }, [&] {
                Text({
                    .text     = desc.settingsTitle.IsEmpty() ? desc.settingsTip : desc.settingsTitle,
                    .tone     = TextTone::Primary,
                    .semiBold = true,
                });
                Divider();

                Text({
                    .text = keys.common.thumbnail_size,
                    .tone = TextTone::Secondary,
                });
                SliderFloat({
                    .id       = keys.common.thumbnail_size.id,
                    .value    = desc.thumbnailSize,
                    .min      = 56.0f,
                    .max      = 160.0f,
                    .format   = "%.0f px",
                    .width    = 255.0f,
                    .onChange = desc.onThumbnailSizeChange,
                });

                Space();

                Text({
                    .text = keys.common.view_mode,
                    .tone = TextTone::Secondary,
                });

                static const std::array<SegmentedTabOption<bool>, 2> viewModeOptions{{
                    { false, keys.common.grid, Icon::Grid },
                    { true,  keys.common.list, Icon::List },
                }};

                SegmentedTabs<bool>({
                    .id       = keys.common.view_mode.id,
                    .value    = desc.isListView,
                    .height   = 28.0f,
                    .options  = viewModeOptions,
                    .onChange = desc.onViewModeChange,
                });

                if (desc.sortSelector) {
                    Space();
                    Text({
                        .text = keys.common.sort_by,
                        .tone = TextTone::Secondary,
                    });
                    desc.sortSelector();
                }

                if (desc.extraSettingsBody) {
                    Divider();
                    desc.extraSettingsBody();
                }
            });

            Space();

            Card({
                .title = desc.cardTitle.IsEmpty() ? desc.windowTitle : desc.cardTitle,
                .id    = stableId,
                .icon  = desc.icon,
            }, [&] {
                const float contentH = RemainingHeight(12.0f, 80.0f);

                if (desc.itemCount > 0 && desc.isListView) {
                    DataTable({
                        .id           = stableId,
                        .columns      = desc.listColumns,
                        .isEmpty      = false,
                        .sortable     = true,
                        .resizable    = true,
                        .autoResizeY  = false,
                        .freezeHeader = true,
                        .size         = ImVec2(0.0f, contentH),
                        .onSort       = desc.onListSort,
                    }, [&](DataTableScope& t) {
                        t.ClippedRows(desc.itemCount, [&](int row) {
                            if (desc.drawListRow) desc.drawListRow(t, row);
                        });
                    });
                    return;
                }

                InsetPanel({
                    .id      = stableId,
                    .size    = ImVec2(0.0f, contentH),
                    .padding = ImVec2(8.0f, 8.0f),
                    .flags   = ImGuiWindowFlags_None,
                }, [&] {
                    if (desc.itemCount <= 0) {
                        const bool hasSearch = !desc.searchQuery.empty();
                        EmptyState({
                            .icon        = hasSearch ? Icon::Search : desc.icon,
                            .title       = hasSearch ? desc.emptyFilteredText : desc.emptyText,
                            .actionLabel = hasSearch ? desc.clearSearchLabel : desc.emptyActionLabel,
                            .onAction    = [&] {
                                if (hasSearch) {
                                    if (desc.onSearch) desc.onSearch(std::string{});
                                } else if (desc.onEmptyAction) {
                                    desc.onEmptyAction();
                                }
                            },
                        });
                    } else {
                        ItemCardGrid({
                            .id            = stableId,
                            .itemCount     = desc.itemCount,
                            .thumbnailSize = desc.thumbnailSize,
                            .spacing       = 10.0f,
                        }, desc.drawGridItem);
                    }

                    if (desc.onEmptyClick) OnEmptySpaceClick(desc.onEmptyClick);

                    if (desc.onEmptyContextMenu) {
                        ContextMenu({
                            .id       = stableId,
                            .onWindow = true,
                        }, desc.onEmptyContextMenu);
                    }
                });
            });

            if (desc.extraWindowContent) desc.extraWindowContent();
        });
    }
}
