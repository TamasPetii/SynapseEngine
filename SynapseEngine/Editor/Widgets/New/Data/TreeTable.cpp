// Copyright (C) 2026 Tamu{00E1}s Pu{00E9}ter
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

#include "TreeTable.h"
#include "Editor/Style/DrawPrimitives.h"
#include "Editor/Style/EditorTheme.h"
#include "Editor/Widgets/New/Containers/InsetPanel.h"
#include "Editor/Widgets/New/Core/UiContext.h"
#include "Editor/Widgets/New/Core/UiDrawHelpers.h"
#include <algorithm>
#include <cmath>

namespace Syn::UI
{
    static constexpr float treeLeftPad    = 4.0f;
    static constexpr float treeIndentStep = 18.0f;
    static constexpr float treeChevronW   = 16.0f;
    static constexpr float treeRowHeight  = 26.0f;

    void TreeTableWidget::operator()(const TreeTableProps& props, UiFn<void(TreeTableScope&)> body) {
        if (GetContext().Search().IsDryRun()) return;

        const auto& p = GetTheme().palette;
        ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(8.0f, 2.0f));
        ImGui::PushStyleColor(ImGuiCol_TableHeaderBg, p.bgInset);

        const ImGuiWindowFlags insetFlags = props.autoResizeY
            ? (ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse)
            : ImGuiWindowFlags_None;

        std::string panelId("##TTInset_");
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

    void TreeTableWidget::RenderTable(const TreeTableProps& props, UiFn<void(TreeTableScope&)> body) {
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

        std::string tableId("##TTable_");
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

        TreeTableScope scope(props.id, props.expandCmd);
        if (body) body(scope);

        ImGui::EndTable();
    }

    TreeTableScope::TreeTableScope(std::string_view tableId, ExpandCommand cmd)
        : _tableId(tableId.empty() ? "treetable" : tableId)
        , _expandCmd(cmd) {}

    void TreeTableScope::PushSiblingState(size_t index, bool isLast) {
        _siblingStack.push_back({ index, isLast });
    }

    void TreeTableScope::PopSiblingState() {
        if (!_siblingStack.empty()) _siblingStack.pop_back();
    }

    void TreeTableScope::PushDepth(std::string_view nodeId) {
        const bool curIsLast = _siblingStack.empty() ? true : _siblingStack.back().isLast;
        if (_depth > 0 && _depth < 32 && !curIsLast) _ancestorContinueMask |= (1u << (_depth - 1));

        ++_depth;
        _idPathStack.emplace_back(nodeId);
    }

    void TreeTableScope::PopDepth() {
        if (_depth > 0) {
            --_depth;
            if (_depth > 0 && _depth < 32) _ancestorContinueMask &= ~(1u << (_depth - 1));
        }

        if (!_idPathStack.empty()) _idPathStack.pop_back();
    }

    std::string TreeTableScope::BuildScopedKey(std::string_view localId) const {
        std::string key = _tableId;
        for (const auto& seg : _idPathStack) {
            key.push_back('/');
            key.append(seg);
        }

        key.push_back('/');
        key.append(localId);

        if (!_siblingStack.empty()) {
            key.push_back('#');
            key.append(std::to_string(_siblingStack.back().index));
        }

        return key;
    }

    bool TreeTableScope::DrawTreeCell(std::string_view cellId, std::string_view label, bool hasChildren, bool& isExpanded, bool isBold) {
        const auto& theme = GetTheme();
        const auto& p = theme.palette;

        const ImVec2 cellMin = ImGui::GetCursorScreenPos();
        const float cellW = std::max(1.0f, ImGui::GetContentRegionAvail().x);
        const ImVec2 cellMax(cellMin.x + cellW, cellMin.y + treeRowHeight);

        ImDrawList* dl = ImGui::GetWindowDrawList();

        std::string hitId("##TTC_");
        hitId.append(cellId);
        ImGui::InvisibleButton(hitId.c_str(), ImVec2(cellW, treeRowHeight));

        const bool hovered = ImGui::IsItemHovered();
        if (ImGui::IsItemClicked(ImGuiMouseButton_Left) && hasChildren) isExpanded = !isExpanded;

        if (hovered) {
            dl->AddRectFilled(cellMin, cellMax, ToU32(p.bgSurfaceHover), 5.0f);
            dl->AddRect(cellMin, cellMax, ToU32(p.borderSubtle), 5.0f, 0, 1.0f);
        }

        const bool isLastSibling = _siblingStack.empty() ? true : _siblingStack.back().isLast;

        if (_depth > 0) {
            const float cellPadY = ImGui::GetStyle().CellPadding.y;
            const float topY = cellMin.y - cellPadY;
            const float botY = cellMax.y + cellPadY;
            const float cy = cellMin.y + treeRowHeight * 0.5f;
            const ImU32 guideCol = WithAlphaU32(p.textMuted, 0.42f);

            for (int d = 0; d < _depth - 1 && d < 32; ++d) {
                if ((_ancestorContinueMask & (1u << d)) == 0u) continue;
                const float ax = std::floor(cellMin.x + treeLeftPad + static_cast<float>(d) * treeIndentStep + treeChevronW * 0.5f) + 0.5f;
                dl->AddLine(ImVec2(ax, std::floor(topY) + 0.5f), ImVec2(ax, std::floor(botY) + 0.5f), guideCol, 1.0f);
            }

            const float bx = cellMin.x + treeLeftPad + static_cast<float>(_depth - 1) * treeIndentStep + treeChevronW * 0.5f;
            const float branchW = hasChildren ? 8.0f : (treeIndentStep - 2.0f);
            DrawTreeBranchLine(dl, bx, topY, botY, cy, branchW, guideCol, !isLastSibling, 3.0f);
        }

        const float chevronX = cellMin.x + treeLeftPad + static_cast<float>(_depth) * treeIndentStep;
        if (hasChildren) DrawChevron(dl, chevronX + treeChevronW * 0.5f, cellMin.y + treeRowHeight * 0.5f, isExpanded, ToU32(hovered ? p.textPrimary : p.textMuted));

        const float textX = chevronX + (hasChildren ? (treeChevronW + 4.0f) : 8.0f);
        if (cellMax.x > textX + 4.0f) {
            dl->PushClipRect(ImVec2(textX, cellMin.y), ImVec2(cellMax.x - 4.0f, cellMax.y), true);
            ScopedFont font(isBold ? theme.fonts.semiBold : theme.fonts.regular);
            const ImVec2 ts = ImGui::CalcTextSize(label.data(), label.data() + label.size());
            const ImVec4 textCol = (isBold || hovered) ? p.textPrimary : p.textSecondary;
            dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), ImVec2(textX, cellMin.y + (treeRowHeight - ts.y) * 0.5f), ToU32(textCol), label.data(), label.data() + label.size());
            dl->PopClipRect();
        }

        return hovered;
    }

    void TreeTableScope::RenderMetricCells(UiSpan<TableCell> cells) {
        const auto& theme = GetTheme();
        const float vOffset = std::max(0.0f, (treeRowHeight - ImGui::GetTextLineHeight()) * 0.5f);

        for (const auto& cell : cells) {
            ImGui::TableNextColumn();
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() + vOffset);
            ScopedFont scoped(cell.mono ? theme.fonts.mono : (cell.semiBold ? theme.fonts.semiBold : nullptr));
            ImGui::PushStyleColor(ImGuiCol_Text, ResolveToneColor(cell.tone));
            ImGui::TextUnformatted(cell.text.data(), cell.text.data() + cell.text.size());
            ImGui::PopStyleColor();
        }
    }

    bool TreeTableScope::Node(const TreeTableNodeProps& props, UiAction childrenBody) {
        const std::string_view localId = !props.id.empty() ? props.id : props.label.StableId();
        const std::string stateKey = BuildScopedKey(localId);

        bool& isExpanded = GetContext().State().TreeNodeOpen(stateKey, props.defaultOpen);
        const ExpandCommand effectiveCmd = (_expandCmd != ExpandCommand::None) ? _expandCmd : GetContext().CurrentExpandCommand();

        if (effectiveCmd == ExpandCommand::ExpandAll) isExpanded = true;
        else if (effectiveCmd == ExpandCommand::CollapseAll) isExpanded = false;

        ImGui::TableNextRow();
        ImGui::TableNextColumn();

        const bool hovered = DrawTreeCell(stateKey, props.label.Resolve(), props.hasChildren, isExpanded, props.bold);
        const bool clicked = ImGui::IsItemClicked(ImGuiMouseButton_Left);
        RenderMetricCells(props.cells);

        if (hovered && props.onHover) props.onHover();
        if (clicked && props.onClick) props.onClick();

        if (isExpanded && props.hasChildren && childrenBody) {
            PushDepth(localId);
            childrenBody();
            PopDepth();
        }

        return isExpanded;
    }

    void TreeTableScope::Leaf(const TreeTableLeafProps& props) {
        const std::string_view localId = !props.id.empty() ? props.id : props.label.StableId();
        const std::string cellKey = BuildScopedKey(localId);
        bool dummyExpanded = false;

        ImGui::TableNextRow();
        ImGui::TableNextColumn();

        const bool hovered = DrawTreeCell(cellKey, props.label.Resolve(), false, dummyExpanded, props.bold);
        const bool clicked = ImGui::IsItemClicked(ImGuiMouseButton_Left);
        RenderMetricCells(props.cells);

        if (hovered && props.onHover) props.onHover();
        if (clicked && props.onClick) props.onClick();
    }
}
