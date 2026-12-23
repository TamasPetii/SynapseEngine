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

#include "InfoTooltip.h"
#include "Editor/Widgets/Style/EditorTheme.h"
#include <imgui.h>

namespace Syn::UI
{
    void TooltipTable::Row(const TooltipRowProps& props) {
        const auto& theme = GetTheme();
        const auto& p = theme.palette;

        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);

        if (props.indent > 0) {
            ImGui::Dummy(ImVec2(static_cast<float>(props.indent) * 10.0f, 0.0f));
            ImGui::SameLine(0.0f, 0.0f);
        }

        const std::string_view labelText = props.label.Resolve();
        ImGui::PushStyleColor(ImGuiCol_Text, p.textMuted);
        ImGui::TextUnformatted(labelText.data(), labelText.data() + labelText.size());
        ImGui::PopStyleColor();

        ImGui::TableSetColumnIndex(1);
        {
            const std::string_view valueText = props.value.Resolve();
            ScopedFont mono(props.mono ? theme.fonts.mono : nullptr);
            ImGui::PushStyleColor(ImGuiCol_Text, props.highlight ? p.textPrimary : ResolveToneColor(props.valueTone));
            ImGui::TextUnformatted(valueText.data(), valueText.data() + valueText.size());
            ImGui::PopStyleColor();
        }
    }

    void TooltipTable::PairRow(const TooltipPairRowProps& props) {
        const auto& theme = GetTheme();
        const auto& p = theme.palette;

        ImGui::TableNextRow();

        ImGui::TableSetColumnIndex(0);
        {
            const std::string_view l = props.leftLabel.Resolve();
            ImGui::PushStyleColor(ImGuiCol_Text, p.textMuted);
            ImGui::TextUnformatted(l.data(), l.data() + l.size());
            ImGui::PopStyleColor();
        }

        ImGui::TableSetColumnIndex(1);
        {
            const std::string_view lv = props.leftValue.Resolve();
            ScopedFont mono(theme.fonts.mono);
            ImGui::TextColored(p.textPrimary, "%.*s  ", static_cast<int>(lv.size()), lv.data());
        }

        ImGui::TableSetColumnIndex(2);
        {
            const std::string_view r = props.rightLabel.Resolve();
            ImGui::PushStyleColor(ImGuiCol_Text, p.textMuted);
            ImGui::TextUnformatted(r.data(), r.data() + r.size());
            ImGui::PopStyleColor();
        }

        ImGui::TableSetColumnIndex(3);
        {
            const std::string_view rv = props.rightValue.Resolve();
            ScopedFont mono(theme.fonts.mono);
            ImGui::PushStyleColor(ImGuiCol_Text, p.textPrimary);
            ImGui::TextUnformatted(rv.data(), rv.data() + rv.size());
            ImGui::PopStyleColor();
        }
    }

    void TooltipScope::Section(UiFn<void(TooltipTable&)> tableBody) {
        RenderSectionTable(2, tableBody);
    }

    void TooltipScope::FourColumnSection(UiFn<void(TooltipTable&)> tableBody) {
        RenderSectionTable(4, tableBody);
    }

    void TooltipScope::RenderSectionTable(int columns, UiFn<void(TooltipTable&)> tableBody) {
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        ImGui::PushID(_sectionIndex++);
        if (ImGui::BeginTable("##InfoTipGrid", columns, ImGuiTableFlags_SizingFixedFit)) {
            TooltipTable table;
            if (tableBody) tableBody(table);
            ImGui::EndTable();
        }
        ImGui::PopID();
    }

    void TooltipScope::Text(const UiText& text, TextTone tone) {
        const std::string_view resolved = text.Resolve();
        if (resolved.empty()) return;

        ImGui::PushStyleColor(ImGuiCol_Text, ResolveToneColor(tone));
        ImGui::TextUnformatted(resolved.data(), resolved.data() + resolved.size());
        ImGui::PopStyleColor();
    }

    void TooltipScope::MonoBlock(const UiText& text, float wrapWidth) {
        const std::string_view resolved = text.Resolve();
        if (resolved.empty()) return;

        const auto& theme = GetTheme();
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        ScopedFont mono(theme.fonts.mono);
        ImGui::PushTextWrapPos(wrapWidth);
        ImGui::PushStyleColor(ImGuiCol_Text, theme.palette.textPrimary);
        ImGui::TextUnformatted(resolved.data(), resolved.data() + resolved.size());
        ImGui::PopStyleColor();
        ImGui::PopTextWrapPos();
    }

    void TooltipScope::Footer(const UiText& text) {
        const std::string_view resolved = text.Resolve();
        if (resolved.empty()) return;

        ImGui::Spacing();
        ImGui::PushStyleColor(ImGuiCol_Text, GetTheme().palette.textMuted);
        ImGui::TextUnformatted(resolved.data(), resolved.data() + resolved.size());
        ImGui::PopStyleColor();
    }

    void InfoTooltipWidget::operator()(const InfoTooltipProps& props, UiFn<void(TooltipScope&)> body) {
        const bool opened = Begin(props);
        if (opened && body) {
            TooltipScope scope;
            body(scope);
        }
        End(opened);
    }

    bool InfoTooltipWidget::Begin(const InfoTooltipProps& props) {
        const auto& theme = GetTheme();
        const auto& p = theme.palette;

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.0f, 8.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, theme.metrics.popupRounding);
        ImGui::PushStyleColor(ImGuiCol_PopupBg, p.bgPopup);
        ImGui::PushStyleColor(ImGuiCol_Border, p.borderControl);

        if (props.maxSize.x > 0.0f || props.maxSize.y > 0.0f) {
            ImGui::SetNextWindowSizeConstraints(props.minSize, props.maxSize);
        }

        const bool opened = ImGui::BeginTooltip();
        if (opened) {
            const std::string_view title = props.title.Resolve();
            if (!title.empty()) {
                ScopedFont titleFont(theme.fonts.semiBold);
                ImGui::PushStyleColor(ImGuiCol_Text, ResolveToneColor(props.titleTone));
                ImGui::TextUnformatted(title.data(), title.data() + title.size());
                ImGui::PopStyleColor();
            }

            const std::string_view subtitle = props.subtitle.Resolve();
            if (!subtitle.empty()) {
                ImGui::PushStyleColor(ImGuiCol_Text, p.textMuted);
                ImGui::TextUnformatted(subtitle.data(), subtitle.data() + subtitle.size());
                ImGui::PopStyleColor();
            }
        }

        return opened;
    }

    void InfoTooltipWidget::End(bool opened) {
        if (opened) ImGui::EndTooltip();
        ImGui::PopStyleColor(2);
        ImGui::PopStyleVar(2);
    }
}
