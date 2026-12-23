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

#include "InspectorWindow.h"
#include "Editor/Widgets/New/Containers/Window.h"
#include "Editor/Widgets/New/Core/UiContext.h"
#include "Editor/Widgets/New/Layout/Toolbar.h"
#include <imgui.h>

namespace Syn::UI
{
    bool InspectorWindowWidget::operator()(const InspectorWindowProps& props, UiAction body) {
        return Window({
            .title   = props.title,
            .id      = props.id,
            .icon    = props.icon,
            .padding = ImVec2(8.0f, 8.0f),
            .flags   = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse,
        }, [&] {
            auto& ctx = GetContext();
            const std::string_view stableId = !props.id.empty() ? props.id : props.title.StableId();
            std::string& query = props.externalSearchQuery ? *props.externalSearchQuery : ctx.State().SearchQuery(stableId);

            if (props.isEmpty) {
                if (props.showToolbar && props.disableToolbarWhenEmpty) {
                    TreeToolbar({
                        .id          = stableId,
                        .searchValue = query,
                        .placeholder = props.searchPlaceholder,
                        .disabled    = true,
                        .prefix      = props.toolbarPrefix,
                    });
                }
                EmptyState(props.emptyState);
                return;
            }

            ExpandCommand expandCmd = ExpandCommand::None;
            if (props.showToolbar) {
                expandCmd = TreeToolbar({
                    .id          = stableId,
                    .searchValue = query,
                    .placeholder = props.searchPlaceholder,
                    .prefix      = props.toolbarPrefix,
                    .onSearch    = [&](std::string next) {
                        query = next;
                        if (props.onSearchChange) props.onSearchChange(std::move(next));
                    },
                });
            }

            UiSearchFilter filter(query);
            std::string scrollId("##InspScroll_");
            scrollId.append(stableId);

            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(4.0f, 4.0f));
            if (ImGui::BeginChild(scrollId.c_str(), ImVec2(0.0f, 0.0f), ImGuiChildFlags_AlwaysUseWindowPadding)) {
                auto& search = ctx.Search();
                ctx.PushExpandCommand(expandCmd);
                search.Push(filter.IsActive() ? &filter : nullptr);

                bool anyMatched = true;
                if (filter.IsActive()) {
                    search.BeginDryRun();
                    if (body) body();
                    anyMatched = (search.EndDryRun() > 0);
                }

                if (anyMatched && body) body();

                search.Pop();
                ctx.PopExpandCommand();

                if (filter.IsActive() && !anyMatched) EmptyState({ .icon = Icon::Search, .title = props.noResultsText });
            }
            ImGui::EndChild();
            ImGui::PopStyleVar();
        });
    }
}
