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
#include "DataTable.h"
#include "Editor/Localization/Generated/Keys.h"
#include "Editor/Widgets/New/Controls/Select.h"
#include "Editor/Widgets/New/Core/UiCallback.h"
#include "Editor/Widgets/New/Core/UiText.h"
#include "Editor/Widgets/New/Core/UiTypes.h"
#include <string>
#include <string_view>

namespace Syn::UI
{
    struct ResourceBrowserRenderDesc {
        std::string_view id{};
        UiText windowTitle{};
        UiText cardTitle{};
        const char* icon = Icon::None;

        UiText settingsTitle{};
        UiText searchPlaceholder = keys.common.search_placeholder;
        UiText refreshTip = keys.common.refresh;
        UiText switchGridTip = keys.common.grid_view;
        UiText switchListTip = keys.common.list_view;
        UiText settingsTip = keys.common.settings;
        UiText emptyText = keys.common.empty;
        UiText emptyFilteredText = keys.common.no_results;
        UiText clearSearchLabel = keys.common.clear_search;
        UiText emptyActionLabel{};

        std::string_view searchQuery{};
        bool isListView = false;
        float thumbnailSize = 92.0f;
        int itemCount = 0;
        UiSpan<TableColumnDef> listColumns{};

        UiAction leftToolbarPrefix{};
        UiAction sortSelector{};
        UiAction extraSettingsBody{};
        UiAction extraWindowContent{};
        UiAction onRefresh{};
        UiFn<void(std::string)> onSearch{};
        UiFn<void(bool isList)> onViewModeChange{};
        UiFn<void(float size)> onThumbnailSizeChange{};
        UiFn<void(int colId, bool ascending, bool cleared)> onListSort{};
        UiAction onEmptyClick{};
        UiAction onEmptyAction{};
        UiAction onEmptyContextMenu{};
        UiFn<void(int index)> drawGridItem{};
        UiFn<void(DataTableScope&, int index)> drawListRow{};
    };

    class ResourceBrowserBase {
    protected:
        static void Render(const ResourceBrowserRenderDesc& desc);
    };

    template <typename TSortMode>
    struct ResourceBrowserProps {
        std::string_view id{};
        UiText windowTitle{};
        UiText cardTitle{};
        const char* icon = Icon::None;

        UiText settingsTitle{};
        UiText searchPlaceholder = keys.common.search_placeholder;
        UiText refreshTip = keys.common.refresh;
        UiText switchGridTip = keys.common.grid_view;
        UiText switchListTip = keys.common.list_view;
        UiText settingsTip = keys.common.settings;
        UiText emptyText = keys.common.empty;
        UiText emptyFilteredText = keys.common.no_results;
        UiText clearSearchLabel = keys.common.clear_search;
        UiText emptyActionLabel{};

        std::string_view searchQuery{};
        bool isListView = false;
        float thumbnailSize = 92.0f;
        TSortMode sortMode{};
        UiSpan<SelectOption<TSortMode>> sortOptions{};

        int itemCount = 0;
        UiSpan<TableColumnDef> listColumns{};

        UiAction leftToolbarPrefix{};
        UiAction extraSettingsBody{};
        UiAction extraWindowContent{};
        UiAction onRefresh{};
        UiFn<void(std::string)> onSearch{};
        UiFn<void(bool isList)> onViewModeChange{};
        UiFn<void(float size)> onThumbnailSizeChange{};
        UiFn<void(TSortMode)> onSortChange{};
        UiFn<void(int colId, bool ascending, bool cleared)> onListSort{};
        UiAction onEmptyClick{};
        UiAction onEmptyAction{};
        UiAction onEmptyContextMenu{};
        UiFn<void(int index)> drawGridItem{};
        UiFn<void(DataTableScope&, int index)> drawListRow{};
    };

    template <typename TSortMode>
    class ResourceBrowserWidget : private ResourceBrowserBase {
    public:
        static void operator()(const ResourceBrowserProps<TSortMode>& props);
    };

    template <typename TSortMode>
    inline constexpr ResourceBrowserWidget<TSortMode> ResourceBrowser{};

    template <typename TSortMode>
    void ResourceBrowserWidget<TSortMode>::operator()(const ResourceBrowserProps<TSortMode>& props) {
        auto sortSelector = [&] {
            if (props.sortOptions.empty()) return;

            Select<TSortMode>({
                .id       = keys.common.sort_by.id,
                .value    = props.sortMode,
                .options  = props.sortOptions,
                .width    = 255.0f,
                .onChange = props.onSortChange,
            });
        };

        Render({
            .id                    = props.id,
            .windowTitle           = props.windowTitle,
            .cardTitle             = props.cardTitle,
            .icon                  = props.icon,
            .settingsTitle         = props.settingsTitle,
            .searchPlaceholder     = props.searchPlaceholder,
            .refreshTip            = props.refreshTip,
            .switchGridTip         = props.switchGridTip,
            .switchListTip         = props.switchListTip,
            .settingsTip           = props.settingsTip,
            .emptyText             = props.emptyText,
            .emptyFilteredText     = props.emptyFilteredText,
            .clearSearchLabel      = props.clearSearchLabel,
            .emptyActionLabel      = props.emptyActionLabel,
            .searchQuery           = props.searchQuery,
            .isListView            = props.isListView,
            .thumbnailSize         = props.thumbnailSize,
            .itemCount             = props.itemCount,
            .listColumns           = props.listColumns,
            .leftToolbarPrefix     = props.leftToolbarPrefix,
            .sortSelector          = sortSelector,
            .extraSettingsBody     = props.extraSettingsBody,
            .extraWindowContent    = props.extraWindowContent,
            .onRefresh             = props.onRefresh,
            .onSearch              = props.onSearch,
            .onViewModeChange      = props.onViewModeChange,
            .onThumbnailSizeChange = props.onThumbnailSizeChange,
            .onListSort            = props.onListSort,
            .onEmptyClick          = props.onEmptyClick,
            .onEmptyAction         = props.onEmptyAction,
            .onEmptyContextMenu    = props.onEmptyContextMenu,
            .drawGridItem          = props.drawGridItem,
            .drawListRow           = props.drawListRow,
        });
    }
}
