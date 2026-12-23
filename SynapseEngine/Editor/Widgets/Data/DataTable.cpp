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
#include "Editor/Widgets/Style/DrawPrimitives.h"
#include "Editor/Widgets/Style/EditorTheme.h"
#include "Editor/Widgets/Containers/InsetPanel.h"
#include "Editor/Widgets/Containers/Popup.h"
#include "Editor/Widgets/Core/UiContext.h"
#include <algorithm>
#include <cmath>
#include <unordered_map>

namespace Syn::UI
{
    void DataTableWidget::operator()(const DataTableProps& props, UiFn<void(DataTableScope&)> body) {
        if (GetContext().Search().IsDryRun()) return;

        const auto& p = GetTheme().palette;
        ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(8.0f, 3.0f));
        ImGui::PushStyleColor(ImGuiCol_TableHeaderBg, p.bgInset);

        const ImGuiWindowFlags insetFlags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;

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
            const ImVec2 avail = ImGui::GetContentRegionAvail();
            const ImVec2 textSize = ImGui::CalcTextSize(emptyMsg.data(), emptyMsg.data() + emptyMsg.size());

            if (!props.autoResizeY && avail.y > 48.0f) {
                ImGui::SetCursorPos(ImVec2(std::max(12.0f, (avail.x - textSize.x) * 0.5f), std::max(16.0f, (avail.y - textSize.y) * 0.42f)));
            } else {
                ImGui::SetCursorPos(ImVec2(10.0f, 10.0f));
            }

            ImGui::PushStyleColor(ImGuiCol_Text, p.textMuted);
            ImGui::TextUnformatted(emptyMsg.data(), emptyMsg.data() + emptyMsg.size());
            ImGui::PopStyleColor();

            if (props.emptyAction) {
                ImGui::Spacing();
                if (!props.autoResizeY && avail.y > 48.0f) {
                    static std::unordered_map<uint64_t, float> s_actionWidths;
                    const uint64_t key = HashTextKey(props.id.empty() ? "dt.empty" : props.id);
                    const auto it = s_actionWidths.find(key);
                    const float cachedW = (it != s_actionWidths.end()) ? it->second : 100.0f;
                    ImGui::SetCursorPosX(std::max(12.0f, (avail.x - cachedW) * 0.5f));
                    ImGui::BeginGroup();
                    props.emptyAction();
                    ImGui::EndGroup();
                    s_actionWidths[key] = ImGui::GetItemRectSize().x;
                } else {
                    props.emptyAction();
                }
            } else if (props.autoResizeY) {
                ImGui::Dummy(ImVec2(0.0f, 8.0f));
            }
            return;
        }

        ImGuiTableFlags flags = ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_PadOuterX | ImGuiTableFlags_NoSavedSettings;
        if (props.resizable) flags |= ImGuiTableFlags_Resizable;
        if (props.sortable) flags |= ImGuiTableFlags_Sortable;
        if (props.sortTristate) flags |= ImGuiTableFlags_SortTristate;
        if (!props.autoResizeY) flags |= ImGuiTableFlags_ScrollY;

        std::string tableId("##DTable_");
        tableId.append(props.id.empty() ? "default" : props.id);

        const ImVec2 outerSize = props.autoResizeY ? ImVec2(0.0f, 0.0f) : ImVec2(0.0f, std::max(40.0f, ImGui::GetContentRegionAvail().y));
        if (!ImGui::BeginTable(tableId.c_str(), static_cast<int>(props.columns.size()), flags, outerSize)) return;

        if (props.freezeHeader) ImGui::TableSetupScrollFreeze(0, 1);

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

        if (!props.freezeHeader) {
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            const ImVec2 p0 = ImGui::GetCursorScreenPos();
            const float fullW = ImGui::GetWindowWidth() - 12.0f;
            DrawEtchedSeparator(ImGui::GetWindowDrawList(), p0.x - 4.0f, p0.x - 4.0f + fullW, p0.y + 1.0f);
            ImGui::Dummy(ImVec2(0.0f, 4.0f));
        }

        DataTableScope scope;
        if (body) body(scope);

        if (props.scrollToBottom) ImGui::SetScrollHereY(1.0f);

        ImGui::EndTable();
    }

    WidgetResult DataTableScope::Row(const DataRowProps& props) {
        WidgetResult res{};
        const auto& theme = GetTheme();
        const auto& p = theme.palette;
        const float vOffset = std::max(0.0f, (props.height - ImGui::GetTextLineHeight()) * 0.5f);

        ImGui::TableNextRow(ImGuiTableRowFlags_None, props.height);
        ImGui::TableSetColumnIndex(0);

        if (!props.selected && props.rowTint.has_value()) {
            ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, ToU32(*props.rowTint));
        }

        if (!props.id.empty()) ImGui::PushID(props.id.data(), props.id.data() + props.id.size());
        else ImGui::PushID("##Row");

        ImGui::PushStyleColor(ImGuiCol_Header, WithAlpha(p.accent, 0.24f));
        ImGui::PushStyleColor(ImGuiCol_HeaderHovered, p.bgSurfaceHover);
        ImGui::PushStyleColor(ImGuiCol_HeaderActive, WithAlpha(p.accentActive, 0.30f));

        const ImGuiSelectableFlags selFlags = ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap;
        res.clicked = ImGui::Selectable("##RowSel", props.selected, selFlags, ImVec2(0.0f, props.height));
        res.changed = res.clicked;
        res.hovered = ImGui::IsItemHovered();
        res.doubleClicked = res.hovered && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left);
        const bool rightClicked = res.hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Right);

        ImGui::PopStyleColor(3);

        if (props.onDragDropSource && ImGui::BeginDragDropSource()) {
            props.onDragDropSource();
            ImGui::EndDragDropSource();
        }

        if (rightClicked && props.onRightClick) props.onRightClick();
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
            if (cell.showThumbnailSlot) {
                const float thumbH = (cell.thumbWidth > 0.0f) ? std::max(14.0f, props.height - 6.0f) : std::max(14.0f, props.height - 4.0f);
                const float thumbW = (cell.thumbWidth > 0.0f) ? cell.thumbWidth : thumbH;
                const float cellX = ImGui::GetCursorScreenPos().x;
                const float thumbY = rowStart.y + (props.height - thumbH) * 0.5f;
                const ImVec2 tMin(cellX, thumbY);
                const ImVec2 tMax(cellX + thumbW, thumbY + thumbH);
                ImDrawList* dl = ImGui::GetWindowDrawList();

                if (cell.thumbnail != 0) {
                    dl->AddImageRounded(cell.thumbnail, tMin, tMax, cell.thumbUv0, cell.thumbUv1, IM_COL32_WHITE, 3.0f);
                    dl->AddRect(tMin, tMax, ToU32(p.borderSubtle), 3.0f, 0, 1.0f);
                } else {
                    DrawInsetWell(dl, tMin, tMax, ToU32(p.bgInset), ToU32(p.borderDark), 3.0f);
                    if (cell.thumbFallbackIcon && cell.thumbFallbackIcon[0] != '\0') {
                        const ImVec2 gs = ImGui::CalcTextSize(cell.thumbFallbackIcon);
                        dl->AddText(ImVec2(tMin.x + (thumbW - gs.x) * 0.5f, tMin.y + (thumbH - gs.y) * 0.5f), ToU32(p.textMuted), cell.thumbFallbackIcon);
                    }
                }

                ImGui::SetCursorScreenPos(ImVec2(cellX + thumbW + 8.0f, rowStart.y + vOffset));
            }

            if (cell.icon && cell.icon[0] != '\0') {
                const float cellY = ImGui::GetCursorScreenPos().y;
                ImGui::PushStyleColor(ImGuiCol_Text, cell.iconColor.value_or(ResolveToneColor(cell.tone)));
                ImGui::TextUnformatted(cell.icon);
                ImGui::PopStyleColor();
                ImGui::SameLine(0.0f, 8.0f);
                ImGui::SetCursorScreenPos(ImVec2(ImGui::GetCursorScreenPos().x, cellY));
            }

            if (!cell.badge.empty()) {
                ImDrawList* dl = ImGui::GetWindowDrawList();
                const ImVec2 bPos = ImGui::GetCursorScreenPos();
                const float pillH = ImGui::GetTextLineHeight();
                float pillW = 0.0f;
                {
                    ScopedFont mono(theme.fonts.mono);
                    const ImVec2 ts = ImGui::CalcTextSize(cell.badge.c_str(), cell.badge.c_str() + cell.badge.size());
                    pillW = ts.x + 10.0f;
                    const ImVec2 pMin(bPos.x, bPos.y);
                    const ImVec2 pMax(bPos.x + pillW, bPos.y + pillH);
                    dl->AddRectFilled(pMin, pMax, ToU32(p.bgControl), 4.0f);
                    dl->AddRect(pMin, pMax, ToU32(p.borderSubtle), 4.0f, 0, 1.0f);
                    dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), ImVec2(std::floor(pMin.x + 5.0f), std::floor(pMin.y + (pillH - ts.y) * 0.5f)), ToU32(p.textPrimary), cell.badge.c_str(), cell.badge.c_str() + cell.badge.size());
                }
                ImGui::Dummy(ImVec2(pillW, pillH));
                ImGui::SameLine(0.0f, 6.0f);
                ImGui::SetCursorScreenPos(ImVec2(bPos.x + pillW + 6.0f, bPos.y));
            }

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

    void DataTableScope::ClippedRows(int rowCount, UiFn<void(int)> drawRow) {
        if (rowCount <= 0 || !drawRow) return;

        ImGuiListClipper clipper;
        clipper.Begin(rowCount);
        while (clipper.Step()) {
            for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row) {
                ImGui::PushID(row);
                drawRow(row);
                ImGui::PopID();
            }
        }
    }

    void DataTableScope::BeginCustomRow(float minHeight) {
        ImGui::TableNextRow(ImGuiTableRowFlags_None, minHeight);
        ImGui::TableSetColumnIndex(0);
    }

    void DataTableScope::NextColumn() {
        ImGui::TableNextColumn();
    }
}
