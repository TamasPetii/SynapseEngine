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

#include "DataTable.h"
#include "Editor/Style/DrawPrimitives.h"
#include "Editor/Style/EditorTheme.h"
#include "Editor/Widgets/New/Containers/InsetPanel.h"
#include "Editor/Widgets/New/Containers/Popup.h"
#include "Editor/Widgets/New/Core/UiContext.h"
#include <algorithm>

namespace Syn::UI
{
    void DataTableWidget::operator()(const DataTableProps& props, UiFn<void(DataTableScope&)> body) {
        if (GetContext().Search().IsDryRun()) return;

        const auto& p = GetTheme().palette;
        ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(8.0f, 3.0f));
        ImGui::PushStyleColor(ImGuiCol_TableHeaderBg, p.bgInset);

        const ImGuiWindowFlags insetFlags = props.autoResizeY
            ? (ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse)
            : ImGuiWindowFlags_None;

        std::string panelId("##DTInset_");
        panelId.append(props.id.empty() ? "default" : props.id);

        InsetPanel({
            .id          = panelId,
            .size        = props.size,
            .padding     = ImVec2(6.0f, 6.0f),
            .flags       = insetFlags,
            .autoResizeY = props.autoResizeY,
        }, [&] {
            RenderTable(props, body);
        });

        ImGui::PopStyleColor();
        ImGui::PopStyleVar();
    }

    void DataTableWidget::RenderTable(const DataTableProps& props, UiFn<void(DataTableScope&)> body) {
        const auto& theme = GetTheme();
        const auto& p = theme.palette;

        if (props.isEmpty || props.columns.empty()) {
            const std::string_view emptyMsg = props.emptyText.Resolve();
            ImGui::SetCursorPos(ImVec2(10.0f, 10.0f));
            ImGui::PushStyleColor(ImGuiCol_Text, p.textMuted);
            ImGui::TextUnformatted(emptyMsg.data(), emptyMsg.data() + emptyMsg.size());
            ImGui::PopStyleColor();
            ImGui::Dummy(ImVec2(0.0f, 8.0f));
            return;
        }

        ImGuiTableFlags flags = ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_PadOuterX | ImGuiTableFlags_NoSavedSettings;
        if (props.resizable) flags |= ImGuiTableFlags_Resizable;
        if (props.sortable) flags |= ImGuiTableFlags_Sortable;
        if (props.sortTristate) flags |= ImGuiTableFlags_SortTristate;
        if (!props.autoResizeY) flags |= ImGuiTableFlags_ScrollY;

        std::string tableId("##DTable_");
        tableId.append(props.id.empty() ? "default" : props.id);

        if (!ImGui::BeginTable(tableId.c_str(), static_cast<int>(props.columns.size()), flags)) return;

        for (const auto& col : props.columns) {
            ImGuiTableColumnFlags colFlags = col.stretch ? ImGuiTableColumnFlags_WidthStretch : ImGuiTableColumnFlags_WidthFixed;
            if (col.defaultSort) colFlags |= ImGuiTableColumnFlags_DefaultSort;
            if (col.preferDesc) colFlags |= ImGuiTableColumnFlags_PreferSortDescending;
            if (!col.sortable) colFlags |= ImGuiTableColumnFlags_NoSort;

            const std::string colName(col.label.Resolve());
            const float initWidth = col.stretch ? (col.width > 0.0f ? col.width : 1.0f) : col.width;
            ImGui::TableSetupColumn(colName.c_str(), colFlags, initWidth, static_cast<ImGuiID>(col.id));
        }

        if (props.sortable) {
            if (ImGuiTableSortSpecs* sortSpecs = ImGui::TableGetSortSpecs(); sortSpecs && sortSpecs->SpecsDirty) {
                sortSpecs->SpecsDirty = false;
                if (props.onSort) {
                    if (sortSpecs->SpecsCount == 0) {
                        props.onSort(-1, true, true);
                    } else {
                        const auto& spec = sortSpecs->Specs[0];
                        props.onSort(static_cast<int>(spec.ColumnUserID), spec.SortDirection == ImGuiSortDirection_Ascending, false);
                    }
                }
            }
        }

        ImGui::TableNextRow(ImGuiTableRowFlags_Headers);
        for (int i = 0; i < static_cast<int>(props.columns.size()); ++i) {
            ImGui::TableSetColumnIndex(i);
            ScopedFont headerFont(theme.fonts.semiBold);
            ImGui::PushStyleColor(ImGuiCol_Text, p.textSecondary);
            ImGui::TableHeader(ImGui::TableGetColumnName(i));
            ImGui::PopStyleColor();
        }

        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        {
            const ImVec2 p0 = ImGui::GetCursorScreenPos();
            const float fullW = ImGui::GetWindowWidth() - 12.0f;
            DrawEtchedSeparator(ImGui::GetWindowDrawList(), p0.x - 4.0f, p0.x - 4.0f + fullW, p0.y + 1.0f);
            ImGui::Dummy(ImVec2(0.0f, 4.0f));
        }

        DataTableScope scope;
        if (body) body(scope);

        ImGui::EndTable();
    }

    WidgetResult DataTableScope::Row(const DataRowProps& props) {
        WidgetResult res{};
        const auto& theme = GetTheme();
        const float vOffset = std::max(0.0f, (props.height - ImGui::GetTextLineHeight()) * 0.5f);

        ImGui::TableNextRow(ImGuiTableRowFlags_None, props.height);
        ImGui::TableSetColumnIndex(0);

        std::string rowId("##Row_");
        rowId.append(props.id);
        ImGui::PushID(rowId.c_str());

        const ImGuiSelectableFlags selFlags = ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap;
        res.clicked = ImGui::Selectable("##RowSel", props.selected, selFlags, ImVec2(0.0f, props.height));
        res.changed = res.clicked;
        res.hovered = ImGui::IsItemHovered();
        res.doubleClicked = res.hovered && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left);

        if (props.onDragDropSource && ImGui::BeginDragDropSource()) {
            props.onDragDropSource();
            ImGui::EndDragDropSource();
        }

        if (props.onContextMenu) ContextMenu({ .id = "##RowCtx" }, props.onContextMenu);
        if (res.hovered && props.onHover) props.onHover();

        const ImVec2 rowStart = ImGui::GetItemRectMin();
        for (size_t i = 0; i < props.cells.size(); ++i) {
            if (i == 0) {
                ImGui::SetCursorScreenPos(ImVec2(rowStart.x + 4.0f, rowStart.y + vOffset));
            } else {
                ImGui::TableSetColumnIndex(static_cast<int>(i));
                ImGui::SetCursorPosY(ImGui::GetCursorPosY() + vOffset);
            }

            const auto& cell = props.cells[i];
            ScopedFont scoped(cell.mono ? theme.fonts.mono : (cell.semiBold ? theme.fonts.semiBold : nullptr));
            ImGui::PushStyleColor(ImGuiCol_Text, ResolveToneColor(cell.tone));
            ImGui::TextUnformatted(cell.text.data(), cell.text.data() + cell.text.size());
            ImGui::PopStyleColor();
        }

        ImGui::PopID();

        if (res.doubleClicked && props.onDoubleClick) props.onDoubleClick();
        else if (res.clicked && props.onClick) props.onClick();

        return res;
    }

    void DataTableScope::BeginCustomRow(float minHeight) {
        ImGui::TableNextRow(ImGuiTableRowFlags_None, minHeight);
        ImGui::TableSetColumnIndex(0);
    }

    void DataTableScope::NextColumn() {
        ImGui::TableNextColumn();
    }
}
