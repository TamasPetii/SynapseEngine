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

#include "Toolbar.h"
#include "Editor/Widgets/New/Controls/Button.h"
#include "Editor/Widgets/New/Controls/Text.h"
#include "Editor/Widgets/New/Core/UiContext.h"
#include <algorithm>
#include <imgui.h>
#include <unordered_map>

namespace Syn::UI
{
    static std::unordered_map<uint64_t, float>& GetRightClusterWidths() {
        static std::unordered_map<uint64_t, float> s_widths;
        return s_widths;
    }

    ToolbarScope::ToolbarScope(std::string_view id, float itemSpacing)
        : _id(id), _itemSpacing(itemSpacing) {}

    void ToolbarScope::Left(UiAction body) {
        _hasLeft = true;
        ImGui::BeginGroup();
        if (body) body();
        ImGui::EndGroup();
        _leftEndX = ImGui::GetItemRectMax().x - ImGui::GetWindowPos().x + ImGui::GetScrollX();
    }

    void ToolbarScope::Right(UiAction body) {
        const uint64_t key = HashTextKey(_id.empty() ? "toolbar.default" : _id);
        auto& widths = GetRightClusterWidths();
        const auto it = widths.find(key);
        const float cachedW = (it != widths.end()) ? it->second : 0.0f;

        if (_hasLeft) {
            const float targetX = ImGui::GetWindowContentRegionMax().x - cachedW;
            if (cachedW > 0.0f && targetX > _leftEndX + _itemSpacing) {
                ImGui::SameLine();
                ImGui::SetCursorPosX(targetX);
            } else {
                ImGui::SameLine(0.0f, _itemSpacing);
            }
        }

        ImGui::BeginGroup();
        if (body) body();
        ImGui::EndGroup();
        widths[key] = ImGui::GetItemRectSize().x;
    }

    void ToolbarScope::NextItem() {
        ImGui::SameLine(0.0f, _itemSpacing);
    }

    float ToolbarScope::AvailableLeftWidth(float minWidth, float fallbackRightWidth) const {
        const uint64_t key = HashTextKey(_id.empty() ? "toolbar.default" : _id);
        const auto& widths = GetRightClusterWidths();
        const auto it = widths.find(key);
        const float rightW = (it != widths.end() && it->second > 0.0f) ? it->second : fallbackRightWidth;
        const float avail = ImGui::GetContentRegionAvail().x - rightW - _itemSpacing - 4.0f;
        return std::max(minWidth, avail);
    }

    void ToolbarWidget::operator()(const ToolbarProps& props, UiFn<void(ToolbarScope&)> body) {
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(props.itemSpacing, ImGui::GetStyle().ItemSpacing.y));

        if (!props.id.empty()) ImGui::PushID(props.id.data(), props.id.data() + props.id.size());
        else ImGui::PushID("##Toolbar");

        ToolbarScope scope(props.id, props.itemSpacing);
        if (body) body(scope);

        ImGui::PopID();
        ImGui::PopStyleVar();
    }

    void ToolbarWidget::operator()(UiFn<void(ToolbarScope&)> body) {
        operator()(ToolbarProps{}, body);
    }

    ExpandCommand TreeToolbarWidget::operator()(const TreeToolbarProps& props) {
        ExpandCommand cmd = ExpandCommand::None;
        if (GetContext().Search().IsDryRun()) return cmd;

        const float barH = ImGui::GetFrameHeight();
        std::string childId("##TreeBar_");
        childId.append(props.id);

        ImGui::BeginChild(childId.c_str(), ImVec2(0.0f, barH), ImGuiChildFlags_None, ImGuiWindowFlags_NoScrollbar);

        if (props.disabled) ImGui::BeginDisabled(true);

        if (props.prefix) {
            props.prefix();
            ImGui::SameLine();
        }

        if (IconButton({ .id = "expand_all", .icon = Icon::ExpandAll, .tooltip = props.expandTip })) cmd = ExpandCommand::ExpandAll;
        ImGui::SameLine(0.0f, 3.0f);

        if (IconButton({ .id = "collapse_all", .icon = Icon::CollapseAll, .tooltip = props.collapseTip })) cmd = ExpandCommand::CollapseAll;

        if (props.afterExpand) {
            ImGui::SameLine(0.0f, 3.0f);
            props.afterExpand();
        }

        ImGui::SameLine(0.0f, 5.0f);

        SearchBar({
            .id          = props.id.empty() ? "tree.search" : props.id,
            .value       = props.searchValue,
            .placeholder = props.placeholder,
            .onChange    = props.onSearch,
        });

        if (props.disabled) ImGui::EndDisabled();

        ImGui::EndChild();
        ImGui::Spacing();
        return cmd;
    }
}
