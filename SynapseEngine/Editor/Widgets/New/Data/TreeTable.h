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
#include "Editor/Widgets/New/Core/UiCallback.h"
#include "Editor/Widgets/New/Core/UiText.h"
#include "Editor/Widgets/New/Core/UiTypes.h"
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace Syn::UI
{
    struct TreeTableProps {
        std::string_view id{};
        UiSpan<TableColumnDef> columns{};
        UiText emptyText = keys.common.empty;
        bool isEmpty = false;
        ExpandCommand expandCmd = ExpandCommand::None;
        bool sortable = true;
        bool sortTristate = false;
        bool resizable = true;
        bool autoResizeY = true;
        ImVec2 size = ImVec2(0.0f, 0.0f);
        UiFn<void(int colId, bool ascending, bool cleared)> onSort{};
    };

    struct TreeTableNodeProps {
        std::string_view id{};
        UiText label{};
        bool bold = false;
        bool defaultOpen = false;
        bool hasChildren = true;
        UiSpan<TableCell> cells{};
        UiAction onHover{};
        UiAction onClick{};
    };

    struct TreeTableLeafProps {
        std::string_view id{};
        UiText label{};
        bool bold = false;
        UiSpan<TableCell> cells{};
        UiAction onHover{};
        UiAction onClick{};
    };

    class TreeTableScope {
    public:
        TreeTableScope(std::string_view tableId, ExpandCommand cmd);

        template <typename Container, typename Fn>
        void ForEach(const Container& items, Fn&& fn);

        bool Node(const TreeTableNodeProps& props, UiAction childrenBody);
        void Leaf(const TreeTableLeafProps& props);

    private:
        struct SiblingFrame {
            size_t index = 0;
            bool isLast = true;
        };

        void PushSiblingState(size_t index, bool isLast);
        void PopSiblingState();
        void PushDepth(std::string_view nodeId);
        void PopDepth();
        bool DrawTreeCell(std::string_view cellId, std::string_view label, bool hasChildren, bool& isExpanded, bool isBold);
        void RenderMetricCells(UiSpan<TableCell> cells);
        std::string BuildScopedKey(std::string_view localId) const;

        std::string _tableId;
        ExpandCommand _expandCmd = ExpandCommand::None;
        int _depth = 0;
        uint32_t _ancestorContinueMask = 0;
        std::vector<SiblingFrame> _siblingStack;
        std::vector<std::string> _idPathStack;
    };

    class TreeTableWidget {
    public:
        static void operator()(const TreeTableProps& props, UiFn<void(TreeTableScope&)> body);

    private:
        static void RenderTable(const TreeTableProps& props, UiFn<void(TreeTableScope&)> body);
    };

    inline constexpr TreeTableWidget TreeTable{};

    template <typename Container, typename Fn>
    void TreeTableScope::ForEach(const Container& items, Fn&& fn) {
        const size_t total = items.size();
        for (size_t i = 0; i < total; ++i) {
            PushSiblingState(i, i + 1 == total);
            fn(items[i]);
            PopSiblingState();
        }
    }
}
