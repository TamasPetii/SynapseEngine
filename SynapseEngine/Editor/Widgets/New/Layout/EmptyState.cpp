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

#include "EmptyState.h"
#include "Editor/Style/EditorTheme.h"
#include "Editor/Widgets/New/Controls/Button.h"
#include "Editor/Widgets/New/Core/UiContext.h"
#include <algorithm>
#include <imgui.h>

namespace Syn::UI
{
    void EmptyStateWidget::operator()(const EmptyStateProps& props) {
        if (GetContext().Search().IsDryRun()) return;

        const auto& theme = GetTheme();
        const auto& p = theme.palette;
        const ImVec2 avail = ImGui::GetContentRegionAvail();
        const float availW = std::max(60.0f, avail.x);
        const float startX = ImGui::GetCursorPosX();

        const bool hasIcon = (props.icon && props.icon[0] != '\0');
        const std::string_view title = props.title.Resolve();
        const std::string_view desc = props.description.Resolve();
        const bool hasAction = !props.actionLabel.IsEmpty() && static_cast<bool>(props.onAction);

        float contentH = 0.0f;
        if (hasIcon) contentH += 34.0f;
        if (!title.empty()) contentH += ImGui::GetTextLineHeight() + 6.0f;
        if (!desc.empty()) contentH += ImGui::GetTextLineHeight() + 8.0f;
        if (hasAction) contentH += ImGui::GetFrameHeight() + 10.0f;

        if (avail.y > contentH + 24.0f) ImGui::Dummy(ImVec2(0.0f, (avail.y - contentH) * 0.40f));
        else ImGui::Dummy(ImVec2(0.0f, 12.0f));

        if (hasIcon) {
            ScopedFont scaled(theme.fonts.regular ? theme.fonts.regular : ImGui::GetFont(), 28.0f);
            const ImVec2 iconSize = ImGui::CalcTextSize(props.icon);
            ImGui::SetCursorPosX(startX + std::max(0.0f, (availW - iconSize.x) * 0.5f));
            ImGui::TextColored(p.textMuted, "%s", props.icon);
            ImGui::Dummy(ImVec2(0.0f, 4.0f));
        }

        if (!title.empty()) {
            ScopedFont semiBold(theme.fonts.semiBold);
            const ImVec2 ts = ImGui::CalcTextSize(title.data(), title.data() + title.size());
            ImGui::SetCursorPosX(startX + std::max(0.0f, (availW - ts.x) * 0.5f));
            ImGui::PushStyleColor(ImGuiCol_Text, p.textSecondary);
            ImGui::TextUnformatted(title.data(), title.data() + title.size());
            ImGui::PopStyleColor();
        }

        if (!desc.empty()) {
            const ImVec2 ts = ImGui::CalcTextSize(desc.data(), desc.data() + desc.size());
            ImGui::SetCursorPosX(startX + std::max(0.0f, (availW - ts.x) * 0.5f));
            ImGui::PushStyleColor(ImGuiCol_Text, p.textMuted);
            ImGui::TextUnformatted(desc.data(), desc.data() + desc.size());
            ImGui::PopStyleColor();
        }

        if (hasAction) {
            ImGui::Dummy(ImVec2(0.0f, 8.0f));
            const std::string_view act = props.actionLabel.Resolve();
            const float btnW = ImGui::CalcTextSize(act.data(), act.data() + act.size()).x + 28.0f;
            ImGui::SetCursorPosX(startX + std::max(0.0f, (availW - btnW) * 0.5f));

            Button({
                .label   = props.actionLabel,
                .primary = true,
                .width   = btnW,
                .onClick = props.onAction,
            });
        }
    }
}
