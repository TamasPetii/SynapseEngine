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

#include "SplitPane.h"
#include "Editor/Widgets/Style/EditorTheme.h"
#include "Editor/Widgets/Core/UiContext.h"
#include <algorithm>
#include <cmath>
#include <string>

namespace Syn::UI
{
    void SplitPaneWidget::operator()(const SplitPaneProps& props, UiAction firstPane, UiAction secondPane) {
        const Layout layout = ComputeLayout(props);
        const ImGuiWindowFlags childFlags = props.noScrollbar
            ? (ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse)
            : ImGuiWindowFlags_None;

        std::string firstId("##SplitA_");
        firstId.append(props.id);
        if (ImGui::BeginChild(firstId.c_str(), layout.firstSize, ImGuiChildFlags_None, childFlags) && firstPane) firstPane();
        ImGui::EndChild();

        DrawSplitterBar(props, layout);

        std::string secondId("##SplitB_");
        secondId.append(props.id);
        if (ImGui::BeginChild(secondId.c_str(), layout.secondSize, ImGuiChildFlags_None, childFlags) && secondPane) secondPane();
        ImGui::EndChild();
    }

    SplitPaneWidget::Layout SplitPaneWidget::ComputeLayout(const SplitPaneProps& props) {
        Layout layout{};
        layout.horizontal = (props.axis == SplitAxis::Horizontal);
        layout.ratioPtr = props.ratio
            ? props.ratio
            : &GetContext().State().SplitRatio(props.id.empty() ? "split.default" : props.id, props.defaultRatio);

        const ImVec2 avail = ImGui::GetContentRegionAvail();
        const float availW = std::max(1.0f, avail.x);
        const float availH = std::max(1.0f, avail.y);
        const float primary = layout.horizontal ? availW : availH;
        const float usable = std::max(1.0f, primary - props.splitterThickness);
        layout.totalPrimary = usable;

        const float maxFirst = std::max(props.minFirstSize, usable - props.minSecondSize);
        const float firstPrimary = std::clamp(usable * std::clamp(*layout.ratioPtr, 0.05f, 0.95f), std::min(props.minFirstSize, usable * 0.5f), std::min(maxFirst, usable));
        const float secondPrimary = std::max(1.0f, usable - firstPrimary);

        if (layout.horizontal) {
            layout.firstSize = ImVec2(firstPrimary, availH);
            layout.secondSize = ImVec2(secondPrimary, availH);
        } else {
            layout.firstSize = ImVec2(availW, firstPrimary);
            layout.secondSize = ImVec2(availW, secondPrimary);
        }

        return layout;
    }

    void SplitPaneWidget::DrawSplitterBar(const SplitPaneProps& props, const Layout& layout) {
        if (layout.horizontal) ImGui::SameLine(0.0f, 0.0f);

        const ImVec2 barSize = layout.horizontal
            ? ImVec2(props.splitterThickness, layout.firstSize.y)
            : ImVec2(layout.firstSize.x, props.splitterThickness);

        const ImVec2 min = ImGui::GetCursorScreenPos();
        const ImVec2 max(min.x + barSize.x, min.y + barSize.y);

        std::string btnId("##SplitBar_");
        btnId.append(props.id);
        ImGui::InvisibleButton(btnId.c_str(), barSize);

        const bool hovered = ImGui::IsItemHovered();
        const bool active = ImGui::IsItemActive();
        if (hovered || active) ImGui::SetMouseCursor(layout.horizontal ? ImGuiMouseCursor_ResizeEW : ImGuiMouseCursor_ResizeNS);

        if (active && layout.ratioPtr && layout.totalPrimary > 1.0f) {
            const ImVec2 delta = ImGui::GetIO().MouseDelta;
            const float d = layout.horizontal ? delta.x : delta.y;

            if (std::abs(d) > 0.001f) {
                const float currentPx = (*layout.ratioPtr) * layout.totalPrimary + d;
                const float minPx = std::min(props.minFirstSize, layout.totalPrimary * 0.5f);
                const float maxPx = std::max(minPx, layout.totalPrimary - props.minSecondSize);
                *layout.ratioPtr = std::clamp(currentPx, minPx, maxPx) / layout.totalPrimary;
            }
        }

        const auto& p = GetTheme().palette;
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImU32 lineCol = active ? ToU32(p.accentHover) : (hovered ? ToU32(p.borderControl) : ToU32(p.borderSubtle));
        const float thickness = (active || hovered) ? 2.0f : 1.0f;

        if (layout.horizontal) {
            const float cx = std::floor((min.x + max.x) * 0.5f) + 0.5f;
            dl->AddLine(ImVec2(cx, min.y + 4.0f), ImVec2(cx, max.y - 4.0f), lineCol, thickness);
            ImGui::SameLine(0.0f, 0.0f);
        } else {
            const float cy = std::floor((min.y + max.y) * 0.5f) + 0.5f;
            dl->AddLine(ImVec2(min.x + 4.0f, cy), ImVec2(max.x - 4.0f, cy), lineCol, thickness);
        }
    }
}
