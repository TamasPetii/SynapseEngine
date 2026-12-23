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
#include "Editor/Localization/Generated/Keys.h"
#include "Editor/Widgets/New/Core/UiCallback.h"
#include "Editor/Widgets/New/Core/UiText.h"
#include "Editor/Widgets/New/Core/UiTypes.h"
#include <imgui.h>
#include <optional>
#include <string>
#include <string_view>

namespace Syn::UI
{
    struct TableColumnDef {
        int id = 0;
        UiText label{};
        float width = 0.0f;
        bool stretch = false;
        bool defaultSort = false;
        bool preferDesc = false;
        bool sortable = true;
    };

    struct TableCell {
        std::string text{};
        const char* icon = Icon::None;
        std::optional<ImVec4> iconColor{};
        ImTextureID thumbnail = 0;
        ImVec2 thumbUv0 = ImVec2(0.0f, 0.0f);
        ImVec2 thumbUv1 = ImVec2(1.0f, 1.0f);
        float thumbWidth = 0.0f;
        const char* thumbFallbackIcon = Icon::None;
        bool showThumbnailSlot = false;
        bool mono = false;
        bool semiBold = false;
        TextTone tone = TextTone::Secondary;
        std::string badge{};
    };

    struct DataRowProps {
        std::string_view id{};
        bool selected = false;
        float height = 26.0f;
        std::optional<ImVec4> rowTint{};
        UiSpan<TableCell> cells{};
        UiAction onClick{};
        UiAction onDoubleClick{};
        UiAction onRightClick{};
        UiAction onHover{};
        UiAction onContextMenu{};
        UiAction onDragDropSource{};
    };

    struct DataTableProps {
        std::string_view id{};
        UiSpan<TableColumnDef> columns{};
        UiText emptyText = keys.common.empty;
        UiAction emptyAction{};
        bool isEmpty = false;
        bool sortable = true;
        bool sortTristate = false;
        bool resizable = true;
        bool autoResizeY = false;
        bool freezeHeader = false;
        bool scrollToBottom = false;
        ImVec2 size = ImVec2(0.0f, 0.0f);
        UiFn<void(int colId, bool ascending, bool cleared)> onSort{};
    };

    class DataTableScope {
    public:
        WidgetResult Row(const DataRowProps& props);
        void ClippedRows(int rowCount, UiFn<void(int)> drawRow);
        void BeginCustomRow(float minHeight = 0.0f);
        void NextColumn();
    };

    class DataTableWidget {
    public:
        static void operator()(const DataTableProps& props, UiFn<void(DataTableScope&)> body);

    private:
        static void RenderTable(const DataTableProps& props, UiFn<void(DataTableScope&)> body);
    };

    inline constexpr DataTableWidget DataTable{};
}
