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

#include "PropertyGrid.h"
#include "Editor/Localization/Generated/Keys.h"
#include "Editor/Widgets/Style/DrawPrimitives.h"
#include "Editor/Widgets/Style/EditorTheme.h"
#include "Editor/Widgets/Containers/Card.h"
#include "Editor/Widgets/Controls/Button.h"
#include "Editor/Widgets/Core/UiContext.h"
#include "Editor/Widgets/Core/UiDrawHelpers.h"
#include "Editor/Widgets/Core/UiModifiers.h"
#include <algorithm>
#include <array>
#include <cfloat>
#include <imgui_internal.h>

namespace Syn::UI
{
    struct PropertyIndentTrack {
        static constexpr int MaxLevels = 8;
        ImGuiID tableId = 0;
        std::array<float, MaxLevels> prevMidY{};
        std::array<bool, MaxLevels> active{};
    };

    static PropertyIndentTrack s_indentTrack{};

    void PropertyGridWidget::operator()(UiFn<void(PropertyScope&)> body) {
        operator()(PropertyGridProps{}, body);
    }

    void PropertyGridWidget::operator()(const PropertyGridProps& props, UiFn<void(PropertyScope&)> body) {
        if (GetContext().Search().IsDryRun()) {
            PropertyScope scope(props.changed);
            if (body) body(scope);
            return;
        }

        if (Begin(props)) {
            PropertyScope scope(props.changed);
            if (body) body(scope);
            End();
        }
    }

    bool PropertyGridWidget::Begin(const PropertyGridProps& props) {
        const ImGuiTableFlags flags =
            ImGuiTableFlags_BordersInnerV |
            ImGuiTableFlags_SizingFixedFit |
            ImGuiTableFlags_NoSavedSettings;

        ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(8.0f, 4.0f));
        ImGui::PushStyleColor(ImGuiCol_TableBorderLight, ImVec4(0.220f, 0.204f, 0.186f, 0.35f));

        const float availW = std::max(1.0f, ImGui::GetContentRegionAvail().x);

        if (!props.id.empty()) ImGui::PushID(props.id.data(), props.id.data() + props.id.size());
        else ImGui::PushID("##PropGrid");

        const bool isOpen = ImGui::BeginTable("##PropGrid", 2, flags, ImVec2(availW, 0.0f));
        if (isOpen) {
            ImGui::TableSetupColumn("Label", ImGuiTableColumnFlags_WidthFixed);
            ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch, 1.0f);
        } else {
            ImGui::PopID();
            ImGui::PopStyleColor();
            ImGui::PopStyleVar();
        }

        return isOpen;
    }

    void PropertyGridWidget::End() {
        s_indentTrack = {};
        ImGui::EndTable();
        ImGui::PopID();
        ImGui::PopStyleColor();
        ImGui::PopStyleVar();
    }

    bool PropertyCardWidget::operator()(const PropertyCardProps& props, UiFn<void(PropertyScope&)> body) {
        return Card({
            .title          = props.title,
            .id             = props.id,
            .icon           = props.icon,
            .defaultOpen    = props.defaultOpen,
            .collapsible    = props.collapsible,
            .open           = props.open,
            .filterBySearch = props.filterBySearch,
        }, [&] {
            PropertyGrid({
                .changed = props.changed,
            }, body);
        });
    }

    WidgetResult PropertyScope::Mark(WidgetResult res) {
        if (res.changed && _changed) *_changed = true;
        return res;
    }

    void PropertyScope::Separator() {
        auto& search = GetContext().Search();
        if (search.IsDryRun() || search.IsActive()) return;

        s_indentTrack = {};
        ImGui::TableNextRow();

        for (int col = 0; col < 2; ++col) {
            ImGui::TableSetColumnIndex(col);
            const ImVec2 p0 = ImGui::GetCursorScreenPos();
            DrawEtchedSeparator(ImGui::GetWindowDrawList(), p0.x, p0.x + ImGui::GetContentRegionAvail().x, p0.y + 3.0f);
            ImGui::Dummy(ImVec2(0.0f, 6.0f));
        }
    }

    void PropertyScope::SectionHeader(const UiText& title) {
        if (GetContext().Search().IsDryRun()) return;

        s_indentTrack = {};
        const auto& theme = GetTheme();
        const std::string_view text = title.Resolve();

        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::Spacing();
        {
            ScopedFont semiBold(theme.fonts.semiBold);
            ImGui::PushStyleColor(ImGuiCol_Text, theme.palette.textPrimary);
            ImGui::TextUnformatted(text.data(), text.data() + text.size());
            ImGui::PopStyleColor();
        }
    }

    void PropertyScope::Section(const UiText& title, UiAction body) {
        auto& search = GetContext().Search();
        const UiSearchFilter* filter = search.Current();
        const bool searchActive = (filter && filter->IsActive());

        if (search.IsDryRun()) {
            if (searchActive && filter->Matches(title.Resolve())) search.RecordMatch();
            if (body) body();
            return;
        }

        if (searchActive) {
            const bool titleMatches = filter->Matches(title.Resolve());
            int childMatches = 0;

            if (!titleMatches) {
                search.BeginDryRun();
                if (body) body();
                childMatches = search.EndDryRun();
            }

            if (!titleMatches && childMatches == 0) return;

            SectionHeader(title);
            if (titleMatches) {
                search.Push(nullptr);
                if (body) body();
                search.Pop();
                return;
            }

            if (body) body();
            return;
        }

        SectionHeader(title);
        if (body) body();
    }

    void PropertyScope::Indent(UiAction body) {
        auto& ctx = GetContext();
        ctx.PushIndent(1);
        if (body) body();
        ctx.PopIndent();
    }

    void PropertyScope::Disabled(bool disabled, UiAction body) {
        Syn::UI::Disabled(disabled, body);
    }

    void PropertyScope::Custom(const UiText& label, UiAction controlBody) {
        if (!BeginRow(label)) return;

        const std::string_view stableId = label.StableId();
        const bool pushed = !stableId.empty();
        if (pushed) ImGui::PushID(stableId.data(), stableId.data() + stableId.size());

        if (controlBody) controlBody();

        if (pushed) ImGui::PopID();
    }

    bool PropertyScope::BeginRow(const UiText& label, std::string_view extraSearchText) {
        auto& ctx = GetContext();
        auto& search = ctx.Search();
        const std::string_view labelText = label.Resolve();
        const UiSearchFilter* filter = search.Current();
        const bool matches = (!filter || !filter->IsActive()) || filter->MatchesAny(labelText, extraSearchText);

        if (search.IsDryRun()) {
            if (matches) search.RecordMatch();
            return false;
        }
        if (!matches) return false;

        const auto& p = GetTheme().palette;
        const int indentLevel = ctx.CurrentIndent();

        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);

        if (indentLevel > 0) {
            constexpr float baseX   = 10.0f;
            constexpr float step    = 18.0f;
            constexpr float branchW = 16.0f;
            constexpr float textGap = 8.0f;
            const float bxOffset = baseX + static_cast<float>(indentLevel - 1) * step;
            const float totalIndent = bxOffset + branchW + textGap;

            const ImVec2 cellStart = ImGui::GetCursorScreenPos();
            const float frameH = ImGui::GetFrameHeight();
            const float cellPadY = ImGui::GetStyle().CellPadding.y;
            const float cy = cellStart.y + frameH * 0.5f;
            const float botY = cellStart.y + frameH + cellPadY;
            const ImU32 guideCol = WithAlphaU32(p.textMuted, 0.42f);

            const float bx = cellStart.x + bxOffset;
            const ImGuiTable* curTable = ImGui::GetCurrentTable();
            const ImGuiID curTableId = curTable ? curTable->ID : 0;

            if (curTableId == 0 || s_indentTrack.tableId != curTableId) {
                s_indentTrack = {};
                s_indentTrack.tableId = curTableId;
            }

            const int lvl = indentLevel - 1;
            for (int k = lvl + 1; k < PropertyIndentTrack::MaxLevels; ++k) {
                s_indentTrack.active[k] = false;
            }

            const bool trackValid = (curTableId != 0 && lvl >= 0 && lvl < PropertyIndentTrack::MaxLevels);
            const bool continuesPrev = (trackValid && s_indentTrack.active[lvl] && cy > s_indentTrack.prevMidY[lvl]);
            const float topY = continuesPrev ? (s_indentTrack.prevMidY[lvl] - 3.0f) : (cellStart.y - cellPadY + 2.0f);

            DrawTreeBranchLine(ImGui::GetWindowDrawList(), bx, topY, botY, cy, branchW, guideCol, false, 3.0f);

            if (trackValid) {
                s_indentTrack.prevMidY[lvl] = cy;
                s_indentTrack.active[lvl] = true;
            }

            ImGui::Dummy(ImVec2(totalIndent, 0.0f));
            ImGui::SameLine(0.0f, 0.0f);
        } else {
            s_indentTrack = {};
        }

        ImGui::AlignTextToFramePadding();
        ImGui::PushStyleColor(ImGuiCol_Text, p.textSecondary);
        ImGui::TextUnformatted(labelText.data(), labelText.data() + labelText.size());
        ImGui::PopStyleColor();

        ImGui::TableSetColumnIndex(1);
        ImGui::SetNextItemWidth(-FLT_MIN);
        return true;
    }

    void PropertyScope::ReadOnly(const PropertyReadOnlyProps& props) {
        const std::string_view valText = props.value.Resolve();
        if (!BeginRow(props.label, valText)) return;

        const auto& theme = GetTheme();
        const float frameH = ImGui::GetFrameHeight();

        if (props.copyable) {
            const float btnW = frameH + 2.0f;
            const float textW = std::max(30.0f, ImGui::GetContentRegionAvail().x - btnW - 4.0f);

            ImGui::AlignTextToFramePadding();
            {
                ScopedFont font(props.mono ? theme.fonts.mono : nullptr);
                const std::string fitted = TruncateWithEllipsis(valText, textW);
                ImGui::PushStyleColor(ImGuiCol_Text, ResolveToneColor(props.tone));
                ImGui::TextUnformatted(fitted.data(), fitted.data() + fitted.size());
                ImGui::PopStyleColor();
            }

            if (props.onHover && ImGui::IsItemHovered()) props.onHover();
            else ShowItemTooltip(!props.tooltip.IsEmpty() ? props.tooltip : props.value);

            ImGui::SameLine(0.0f, 4.0f);
            const std::string_view copyId = props.label.StableId();
            const bool copied = GetContext().State().IsCopyFeedbackActive(copyId);

            IconButton({
                .id      = copyId,
                .icon    = copied ? Icon::Check : Icon::Copy,
                .tooltip = copied ? keys.common.copied : keys.common.copy,
                .active  = copied,
                .width   = btnW,
                .height  = frameH,
                .onClick = [&] { CopyToClipboard(valText, copyId); },
            });
            return;
        }

        const float availW = std::max(30.0f, ImGui::GetContentRegionAvail().x);
        bool wasEllipsized = false;
        ImGui::AlignTextToFramePadding();
        {
            ScopedFont font(props.mono ? theme.fonts.mono : nullptr);
            const std::string fitted = TruncateWithEllipsis(valText, availW);
            wasEllipsized = (fitted.size() != valText.size());
            ImGui::PushStyleColor(ImGuiCol_Text, ResolveToneColor(props.tone));
            ImGui::TextUnformatted(fitted.data(), fitted.data() + fitted.size());
            ImGui::PopStyleColor();
        }

        if (props.onHover && ImGui::IsItemHovered()) props.onHover();
        else if (!props.tooltip.IsEmpty()) ShowItemTooltip(props.tooltip);
        else if (wasEllipsized) ShowItemTooltip(props.value);
    }

    WidgetResult PropertyScope::Checkbox(const PropertyToggleProps& props) {
        if (!BeginRow(props.label)) return {};

        return Mark(Syn::UI::Checkbox({
            .id       = !props.id.empty() ? props.id : props.label.StableId(),
            .tooltip  = props.tooltip,
            .value    = props.value,
            .bind     = props.bind,
            .disabled = props.disabled,
            .onChange = props.onChange,
        }));
    }

    WidgetResult PropertyScope::ToggleSwitch(const PropertyToggleProps& props) {
        if (!BeginRow(props.label)) return {};

        return Mark(Syn::UI::ToggleSwitch({
            .id       = !props.id.empty() ? props.id : props.label.StableId(),
            .tooltip  = props.tooltip,
            .value    = props.value,
            .bind     = props.bind,
            .disabled = props.disabled,
            .onChange = props.onChange,
        }));
    }

    WidgetResult PropertyScope::SliderFloat(const PropertySliderFloatProps& props) {
        if (!BeginRow(props.label)) return {};

        return Mark(Syn::UI::SliderFloat({
            .id            = !props.id.empty() ? props.id : props.label.StableId(),
            .value         = props.value,
            .bind          = props.bind,
            .min           = props.min,
            .max           = props.max,
            .format        = props.format,
            .disabled      = props.disabled,
            .tooltip       = props.tooltip,
            .onChange      = props.onChange,
            .onActivated   = props.onActivated,
            .onDeactivated = props.onDeactivated,
        }));
    }

    WidgetResult PropertyScope::SliderInt(const PropertySliderIntProps& props) {
        if (!BeginRow(props.label)) return {};

        return Mark(Syn::UI::SliderInt({
            .id            = !props.id.empty() ? props.id : props.label.StableId(),
            .value         = props.value,
            .bind          = props.bind,
            .min           = props.min,
            .max           = props.max,
            .format        = props.format,
            .disabled      = props.disabled,
            .tooltip       = props.tooltip,
            .onChange      = props.onChange,
            .onActivated   = props.onActivated,
            .onDeactivated = props.onDeactivated,
        }));
    }

    WidgetResult PropertyScope::DragFloat(const PropertyDragFloatProps& props) {
        if (!BeginRow(props.label)) return {};

        return Mark(Syn::UI::DragFloat({
            .id            = !props.id.empty() ? props.id : props.label.StableId(),
            .value         = props.value,
            .bind          = props.bind,
            .speed         = props.speed,
            .min           = props.min,
            .max           = props.max,
            .format        = props.format,
            .disabled      = props.disabled,
            .tooltip       = props.tooltip,
            .onChange      = props.onChange,
            .onActivated   = props.onActivated,
            .onDeactivated = props.onDeactivated,
        }));
    }

    WidgetResult PropertyScope::DragInt(const PropertyDragIntProps& props) {
        if (!BeginRow(props.label)) return {};

        return Mark(Syn::UI::DragInt({
            .id            = !props.id.empty() ? props.id : props.label.StableId(),
            .value         = props.value,
            .bind          = props.bind,
            .speed         = props.speed,
            .min           = props.min,
            .max           = props.max,
            .format        = props.format,
            .disabled      = props.disabled,
            .tooltip       = props.tooltip,
            .onChange      = props.onChange,
            .onActivated   = props.onActivated,
            .onDeactivated = props.onDeactivated,
        }));
    }

    WidgetResult PropertyScope::DragVec2(const PropertyDragVec2Props& props) {
        if (!BeginRow(props.label)) return {};

        return Mark(Syn::UI::DragVec2({
            .id            = !props.id.empty() ? props.id : props.label.StableId(),
            .value         = props.value,
            .bind          = props.bind,
            .speed         = props.speed,
            .min           = props.min,
            .max           = props.max,
            .format        = props.format,
            .disabled      = props.disabled,
            .tooltip       = props.tooltip,
            .onChange      = props.onChange,
            .onActivated   = props.onActivated,
            .onDeactivated = props.onDeactivated,
        }));
    }

    WidgetResult PropertyScope::DragVec3(const PropertyDragVec3Props& props) {
        if (!BeginRow(props.label)) return {};

        return Mark(Syn::UI::DragVec3({
            .id            = !props.id.empty() ? props.id : props.label.StableId(),
            .value         = props.value,
            .bind          = props.bind,
            .speed         = props.speed,
            .min           = props.min,
            .max           = props.max,
            .format        = props.format,
            .disabled      = props.disabled,
            .tooltip       = props.tooltip,
            .onChange      = props.onChange,
            .onActivated   = props.onActivated,
            .onDeactivated = props.onDeactivated,
        }));
    }

    WidgetResult PropertyScope::DragVec4(const PropertyDragVec4Props& props) {
        if (!BeginRow(props.label)) return {};

        return Mark(Syn::UI::DragVec4({
            .id            = !props.id.empty() ? props.id : props.label.StableId(),
            .value         = props.value,
            .bind          = props.bind,
            .speed         = props.speed,
            .min           = props.min,
            .max           = props.max,
            .format        = props.format,
            .disabled      = props.disabled,
            .tooltip       = props.tooltip,
            .onChange      = props.onChange,
            .onActivated   = props.onActivated,
            .onDeactivated = props.onDeactivated,
        }));
    }

    WidgetResult PropertyScope::Vec3(const PropertyVec3Props& props) {
        if (!BeginRow(props.label)) return {};

        return Mark(Syn::UI::Vec3Control({
            .id            = !props.id.empty() ? props.id : props.label.StableId(),
            .value         = props.value,
            .bind          = props.bind,
            .resetValue    = props.resetValue,
            .speed         = props.speed,
            .format        = props.format,
            .disabled      = props.disabled,
            .onChange      = props.onChange,
            .onActivated   = props.onActivated,
            .onDeactivated = props.onDeactivated,
        }));
    }

    WidgetResult PropertyScope::Color3(const PropertyColor3Props& props) {
        if (!BeginRow(props.label)) return {};

        return Mark(Syn::UI::ColorEdit3({
            .id            = !props.id.empty() ? props.id : props.label.StableId(),
            .value         = props.value,
            .bind          = props.bind,
            .flags         = props.flags,
            .disabled      = props.disabled,
            .tooltip       = props.tooltip,
            .onChange      = props.onChange,
            .onActivated   = props.onActivated,
            .onDeactivated = props.onDeactivated,
        }));
    }

    WidgetResult PropertyScope::Color4(const PropertyColor4Props& props) {
        if (!BeginRow(props.label)) return {};

        return Mark(Syn::UI::ColorEdit4({
            .id            = !props.id.empty() ? props.id : props.label.StableId(),
            .value         = props.value,
            .bind          = props.bind,
            .flags         = props.flags,
            .disabled      = props.disabled,
            .tooltip       = props.tooltip,
            .onChange      = props.onChange,
            .onActivated   = props.onActivated,
            .onDeactivated = props.onDeactivated,
        }));
    }

    WidgetResult PropertyScope::InputText(const PropertyInputTextProps& props) {
        const std::string_view searchVal = props.bind ? std::string_view(*props.bind) : props.value;
        if (!BeginRow(props.label, searchVal)) return {};

        return Mark(Syn::UI::InputText({
            .id          = !props.id.empty() ? props.id : props.label.StableId(),
            .value       = props.value,
            .bind        = props.bind,
            .placeholder = props.placeholder,
            .readOnly    = props.readOnly,
            .disabled    = props.disabled,
            .onChange    = props.onChange,
            .onSubmit    = props.onSubmit,
        }));
    }
}
