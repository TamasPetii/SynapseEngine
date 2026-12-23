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

#include "UiModifiers.h"
#include "Editor/Widgets/Style/DrawPrimitives.h"
#include "Editor/Widgets/Style/EditorTheme.h"
#include <algorithm>
#include <cfloat>
#include <imgui.h>
#include <imgui_internal.h>
#include <string>

namespace Syn::UI
{
    void Space(float pixels) {
        if (GetContext().Search().IsDryRun()) return;

        if (pixels < 0.0f) ImGui::Spacing();
        else ImGui::Dummy(ImVec2(0.0f, pixels));
    }

    void Divider() {
        if (GetContext().Search().IsDryRun()) return;

        ImGui::Spacing();
        const ImVec2 p0 = ImGui::GetCursorScreenPos();
        const float w = ImGui::GetContentRegionAvail().x;
        DrawEtchedSeparator(ImGui::GetWindowDrawList(), p0.x, p0.x + w, p0.y + 1.0f);
        ImGui::Dummy(ImVec2(0.0f, 4.0f));
    }

    void SameLine(float spacing) {
        if (GetContext().Search().IsDryRun()) return;

        if (spacing < 0.0f) ImGui::SameLine();
        else ImGui::SameLine(0.0f, spacing);
    }

    void FillWidth() {
        if (GetContext().Search().IsDryRun()) return;
        ImGui::SetNextItemWidth(-FLT_MIN);
    }

    void Group(UiAction body) {
        if (GetContext().Search().IsDryRun()) return;

        ImGui::BeginGroup();
        if (body) body();
        ImGui::EndGroup();
    }

    void Bullet(TextTone tone) {
        if (GetContext().Search().IsDryRun()) return;

        ImGui::PushStyleColor(ImGuiCol_Text, ResolveToneColor(tone));
        ImGui::Bullet();
        ImGui::PopStyleColor();
    }

    void TextWrap(float maxWidthEm, UiAction body) {
        if (GetContext().Search().IsDryRun()) return;

        ImGui::PushTextWrapPos(ImGui::GetFontSize() * maxWidthEm);
        if (body) body();
        ImGui::PopTextWrapPos();
    }

    void Tooltip(UiAction body) {
        if (GetContext().Search().IsDryRun() || !body) return;

        const auto& theme = GetTheme();
        const auto& p = theme.palette;
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.0f, 8.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, theme.metrics.popupRounding);
        ImGui::PushStyleColor(ImGuiCol_PopupBg, p.bgPopup);
        ImGui::PushStyleColor(ImGuiCol_Border, p.borderControl);

        if (ImGui::BeginTooltip()) {
            body();
            ImGui::EndTooltip();
        }

        ImGui::PopStyleColor(2);
        ImGui::PopStyleVar(2);
    }

    void SectionHeader(const UiText& title) {
        if (GetContext().Search().IsDryRun()) return;

        const auto& theme = GetTheme();
        const std::string_view text = title.Resolve();

        ImGui::Spacing();
        {
            ScopedFont font(theme.fonts.semiBold);
            ImGui::PushStyleColor(ImGuiCol_Text, theme.palette.textSecondary);
            ImGui::TextUnformatted(text.data(), text.data() + text.size());
            ImGui::PopStyleColor();
        }

        const ImVec2 min = ImGui::GetCursorScreenPos();
        const float availX = ImGui::GetContentRegionAvail().x;
        DrawEtchedSeparator(ImGui::GetWindowDrawList(), min.x, min.x + availX, min.y + 1.0f);
        ImGui::Dummy(ImVec2(0.0f, 4.0f));
    }

    void OpenPopup(std::string_view id) {
        if (GetContext().Search().IsDryRun() || id.empty()) return;

        const ImGuiID rootId = ImGui::GetCurrentWindow()->RootWindow->ID;
        ImGui::PushOverrideID(rootId);
        const std::string owned(id);
        ImGui::OpenPopup(owned.c_str());
        ImGui::PopID();
    }

    void CopyToClipboard(std::string_view text, std::string_view feedbackId) {
        const std::string owned(text);
        ImGui::SetClipboardText(owned.c_str());

        if (!feedbackId.empty()) GetContext().State().TriggerCopyFeedback(feedbackId);
    }

    void ShowItemTooltip(const UiText& tooltip) {
        if (tooltip.IsEmpty() || !ImGui::IsItemHovered()) return;

        const std::string_view resolved = tooltip.Resolve();
        if (resolved.empty()) return;

        const auto& theme = GetTheme();
        const auto& p = theme.palette;
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(9.0f, 6.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, theme.metrics.popupRounding);
        ImGui::PushStyleColor(ImGuiCol_PopupBg, p.bgPopup);
        ImGui::PushStyleColor(ImGuiCol_Border, p.borderControl);

        if (ImGui::BeginTooltip()) {
            ImGui::TextUnformatted(resolved.data(), resolved.data() + resolved.size());
            ImGui::EndTooltip();
        }

        ImGui::PopStyleColor(2);
        ImGui::PopStyleVar(2);
    }

    void Disabled(bool disabled, UiAction body) {
        auto& ctx = GetContext();
        ctx.PushDisabled(disabled);

        if (!ctx.Search().IsDryRun()) ImGui::BeginDisabled(disabled);
        if (body) body();
        if (!ctx.Search().IsDryRun()) ImGui::EndDisabled();

        ctx.PopDisabled();
    }

    void WithExpandCommand(ExpandCommand cmd, UiAction body) {
        auto& ctx = GetContext();
        ctx.PushExpandCommand(cmd);
        if (body) body();
        ctx.PopExpandCommand();
    }

    void WithSearchFilter(const UiSearchFilter& filter, UiAction body) {
        auto& ctx = GetContext();
        ctx.Search().Push(&filter);
        if (body) body();
        ctx.Search().Pop();
    }

    void PushId(std::string_view id, UiAction body) {
        const bool active = !GetContext().Search().IsDryRun();
        if (active) ImGui::PushID(id.data(), id.data() + id.size());
        if (body) body();
        if (active) ImGui::PopID();
    }

    void PushId(int id, UiAction body) {
        const bool active = !GetContext().Search().IsDryRun();
        if (active) ImGui::PushID(id);
        if (body) body();
        if (active) ImGui::PopID();
    }

    void PushId(uint64_t id, UiAction body) {
        const bool active = !GetContext().Search().IsDryRun();
        if (active) {
            ImGui::PushID(static_cast<int>(id & 0xFFFFFFFFULL));
            ImGui::PushID(static_cast<int>(id >> 32));
        }

        if (body) body();

        if (active) {
            ImGui::PopID();
            ImGui::PopID();
        }
    }

    void OnHover(UiAction tooltipBody) {
        if (!GetContext().Search().IsDryRun() && ImGui::IsItemHovered() && tooltipBody) tooltipBody();
    }

    void OnEmptySpaceClick(UiAction onClick) {
        if (GetContext().Search().IsDryRun() || !onClick) return;
        if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && ImGui::IsWindowHovered() && !ImGui::IsAnyItemHovered()) onClick();
    }

    void OnWindowShortcut(ImGuiKey key, UiAction onPress) {
        if (GetContext().Search().IsDryRun() || !onPress) return;

        const bool active = ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows)
            || ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows);
        if (active && !ImGui::GetIO().WantTextInput && ImGui::IsKeyPressed(key, false)) onPress();
    }

    void ClippedList(int itemCount, float itemHeight, float rowSpacing, UiFn<void(int)> drawRow) {
        if (GetContext().Search().IsDryRun() || itemCount <= 0 || !drawRow) return;

        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, rowSpacing));
        ImGuiListClipper clipper;
        clipper.Begin(itemCount, itemHeight + rowSpacing);

        while (clipper.Step()) {
            for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i) drawRow(i);
        }

        ImGui::PopStyleVar();
    }

    void ScrollChild(std::string_view id, ImVec2 size, UiAction body) {
        if (GetContext().Search().IsDryRun()) return;

        std::string childId("##Scroll_");
        childId.append(id.empty() ? "default" : id);

        if (ImGui::BeginChild(childId.c_str(), size, false)) {
            if (body) body();
        }
        ImGui::EndChild();
    }

    void DragDropSource(std::string_view type, const void* payload, size_t size, UiAction previewBody) {
        if (GetContext().Search().IsDryRun() || type.empty()) return;

        const std::string typeOwned(type);
        ImGui::SetDragDropPayload(typeOwned.c_str(), payload, size);
        if (previewBody) previewBody();
    }

    void AcceptDragDropPayload(std::string_view type, UiFn<void(const void*, size_t)> onDrop) {
        if (GetContext().Search().IsDryRun() || type.empty() || !onDrop) return;

        const std::string typeOwned(type);
        if (const ImGuiPayload* p = ImGui::AcceptDragDropPayload(typeOwned.c_str())) {
            onDrop(p->Data, static_cast<size_t>(p->DataSize));
        }
    }

    void DragDropTarget(std::string_view type, UiFn<void(const void*, size_t)> onDrop) {
        if (GetContext().Search().IsDryRun() || type.empty() || !onDrop) return;

        if (ImGui::BeginDragDropTarget()) {
            AcceptDragDropPayload(type, onDrop);
            ImGui::EndDragDropTarget();
        }
    }

    float RemainingWidth(float reserveRight, float minWidth) {
        const float avail = ImGui::GetContentRegionAvail().x - reserveRight;
        return std::max(minWidth, avail);
    }

    float RemainingHeight(float bottomMargin, float minHeight) {
        const auto& ctx = GetContext();
        if (ctx.HasCardBottomY()) {
            const float avail = ctx.CurrentCardBottomY() - ImGui::GetCursorScreenPos().y - bottomMargin;
            return std::max(minHeight, avail);
        }

        const float avail = ImGui::GetContentRegionAvail().y - bottomMargin;
        return std::max(minHeight, avail);
    }

    float FrameHeight() {
        return ImGui::GetFrameHeight();
    }
}
