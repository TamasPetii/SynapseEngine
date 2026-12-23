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

#include "MetricStrip.h"
#include "Editor/Widgets/Style/EditorTheme.h"
#include "Editor/Widgets/Core/UiContext.h"
#include <algorithm>
#include <imgui.h>

namespace Syn::UI
{
    void MetricStripWidget::operator()(std::string_view id, UiSpan<MetricStripItem> items) {
        if (GetContext().Search().IsDryRun() || items.empty()) return;

        const auto& theme = GetTheme();
        const auto& p = theme.palette;

        std::string tableId("##MetricStrip_");
        tableId.append(id.empty() ? "default" : id);

        if (!ImGui::BeginTable(tableId.c_str(), static_cast<int>(items.size()), ImGuiTableFlags_SizingStretchSame)) return;

        ImGui::TableNextRow();

        for (size_t i = 0; i < items.size(); ++i) {
            ImGui::TableSetColumnIndex(static_cast<int>(i));
            const auto& item = items[i];

            std::string prefix;
            if (item.icon && item.icon[0] != '\0') {
                prefix.append(item.icon);
                prefix.push_back(' ');
            }
            prefix.append(item.label.Resolve());
            if (!prefix.empty()) prefix.append(": ");

            const std::string_view valText = item.value.Resolve();

            float labelW = 0.0f;
            float valW = 0.0f;
            {
                ScopedFont mono(theme.fonts.mono);
                labelW = ImGui::CalcTextSize(prefix.c_str(), prefix.c_str() + prefix.size()).x;
                valW = ImGui::CalcTextSize(valText.data(), valText.data() + valText.size()).x;
            }

            const float offset = std::max(0.0f, (ImGui::GetColumnWidth() - (labelW + valW)) * 0.5f);
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + offset);

            ImGui::BeginGroup();
            {
                ScopedFont mono(theme.fonts.mono);
                ImGui::PushStyleColor(ImGuiCol_Text, p.textSecondary);
                ImGui::TextUnformatted(prefix.c_str(), prefix.c_str() + prefix.size());
                ImGui::PopStyleColor();

                ImGui::SameLine(0.0f, 0.0f);

                ImGui::PushStyleColor(ImGuiCol_Text, ResolveToneColor(item.valueTone));
                ImGui::TextUnformatted(valText.data(), valText.data() + valText.size());
                ImGui::PopStyleColor();
            }
            ImGui::EndGroup();

            if (item.onHover && ImGui::IsItemHovered()) item.onHover();
        }

        ImGui::EndTable();
    }

    void MetricStripWidget::operator()(UiSpan<MetricStripItem> items) {
        operator()({}, items);
    }
}
