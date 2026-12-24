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

#include "Popup.h"
#include "Editor/Widgets/Style/EditorTheme.h"
#include <cfloat>
#include <imgui_internal.h>
#include <string>

namespace Syn::UI
{
    void PopupWidget::PushStyle(const ImVec2& padding, float rounding) {
        const auto& p = GetTheme().palette;
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, padding);
        ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, rounding);
        ImGui::PushStyleColor(ImGuiCol_PopupBg, p.bgPopup);
        ImGui::PushStyleColor(ImGuiCol_Border, p.borderControl);
    }

    void PopupWidget::PopStyle() {
        ImGui::PopStyleColor(2);
        ImGui::PopStyleVar(2);
    }

    bool PopupWidget::operator()(const PopupProps& props, UiAction body) {
        PushStyle(props.padding, GetTheme().metrics.popupRounding);

        if (props.width > 0.0f) {
            const float outerW = props.width + props.padding.x * 2.0f;
            ImGui::SetNextWindowSizeConstraints(ImVec2(outerW, 0.0f), ImVec2(outerW, FLT_MAX));
        }

        const ImGuiID rootId = ImGui::GetCurrentWindow()->RootWindow->ID;
        ImGui::PushOverrideID(rootId);

        const std::string idStr(props.id.empty() ? "##Popup" : props.id);
        const bool opened = ImGui::BeginPopup(idStr.c_str(), props.flags);

        if (opened) {
            if (props.width > 0.0f) ImGui::PushItemWidth(props.width);
            if (body) body();
            if (props.width > 0.0f) ImGui::PopItemWidth();
            ImGui::EndPopup();
        }

        ImGui::PopID();
        PopStyle();
        return opened;
    }

    bool ContextMenuWidget::operator()(const ContextMenuProps& props, UiAction body) {
        const auto& p = GetTheme().palette;
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, props.padding);
        ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, GetTheme().metrics.popupRounding);
        ImGui::PushStyleColor(ImGuiCol_PopupBg, p.bgPopup);
        ImGui::PushStyleColor(ImGuiCol_Border, p.borderControl);

        const std::string idStr(props.id);
        const char* idPtr = idStr.empty() ? nullptr : idStr.c_str();
        const bool opened = props.onWindow
            ? ImGui::BeginPopupContextWindow(idPtr, ImGuiPopupFlags_MouseButtonRight | ImGuiPopupFlags_NoOpenOverItems)
            : ImGui::BeginPopupContextItem(idPtr);

        if (opened) {
            if (body) body();
            ImGui::EndPopup();
        }

        ImGui::PopStyleColor(2);
        ImGui::PopStyleVar(2);
        return opened;
    }

    bool ModalWidget::operator()(const ModalProps& props, UiAction body) {
        const auto& p = GetTheme().palette;
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, props.padding);
        ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, GetTheme().metrics.popupRounding);
        ImGui::PushStyleColor(ImGuiCol_PopupBg, p.bgPopup);
        ImGui::PushStyleColor(ImGuiCol_Border, p.borderControl);

        ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
        if (props.width > 0.0f) ImGui::SetNextWindowSizeConstraints(ImVec2(props.width, 0.0f), ImVec2(props.width * 2.0f, FLT_MAX));

        const ImGuiID rootId = ImGui::GetCurrentWindow()->RootWindow->ID;
        ImGui::PushOverrideID(rootId);

        const bool noTitle = (props.flags & ImGuiWindowFlags_NoTitleBar) != 0;
        const std::string label = (noTitle && !props.id.empty())
            ? std::string(props.id)
            : props.title.ToImGuiLabel(props.id);
        const bool opened = ImGui::BeginPopupModal(label.c_str(), props.open, props.flags);

        if (opened) {
            if (props.width > 0.0f) ImGui::PushItemWidth(props.width - props.padding.x * 2.0f);
            if (body) body();
            if (props.width > 0.0f) ImGui::PopItemWidth();
            if (props.closeOnEscape && ImGui::IsKeyPressed(ImGuiKey_Escape)) ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }

        ImGui::PopID();
        ImGui::PopStyleColor(2);
        ImGui::PopStyleVar(2);
        return opened;
    }

    bool SubMenuWidget::operator()(const SubMenuProps& props, UiAction body) {
        const std::string_view resolved = props.label.Resolve();
        const std::string_view stableId = props.label.StableId();

        std::string display;
        display.reserve(resolved.size() + stableId.size() + 16);
        if (props.icon && props.icon[0] != '\0') {
            display.append(props.icon);
            display.append("  ");
        }
        display.append(resolved);
        if (!stableId.empty()) {
            display.append("###");
            display.append(stableId);
        }

        const bool opened = ImGui::BeginMenu(display.c_str(), props.enabled);
        if (opened) {
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8.0f, 5.0f));
            if (body) body();
            ImGui::PopStyleVar();
            ImGui::EndMenu();
        }
        return opened;
    }

    bool MenuItemWidget::operator()(const MenuItemProps& props) {
        const auto& p = GetTheme().palette;
        const std::string_view resolved = props.label.Resolve();

        std::string display;
        display.reserve(resolved.size() + 12);
        if (props.icon && props.icon[0] != '\0') {
            display.append(props.icon);
            display.append("  ");
        }
        display.append(resolved);

        if (props.danger) ImGui::PushStyleColor(ImGuiCol_Text, p.error);
        const bool clicked = ImGui::MenuItem(display.c_str(), props.shortcut, props.selected, props.enabled);
        if (props.danger) ImGui::PopStyleColor();

        if (clicked && props.onClick) props.onClick();
        return clicked;
    }

    void CloseCurrentPopup() {
        ImGui::CloseCurrentPopup();
    }
}
