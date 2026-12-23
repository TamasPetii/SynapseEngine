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

#include "TextureSlot.h"
#include "Editor/Style/DrawPrimitives.h"
#include "Editor/Style/EditorTheme.h"
#include "Editor/Widgets/New/Controls/Button.h"
#include "Editor/Widgets/New/Core/UiContext.h"
#include "Editor/Widgets/New/Core/UiDrawHelpers.h"
#include "Editor/Localization/Generated/Keys.h"
#include <algorithm>

namespace Syn::UI
{
    void TextureSlotWidget::operator()(const TextureSlotProps& props) {
        DrawHeader(props);
    }

    void TextureSlotWidget::operator()(const TextureSlotProps& props, UiAction extraControls) {
        DrawHeader(props);
        if (extraControls) extraControls();
    }

    void TextureSlotWidget::DrawHeader(const TextureSlotProps& props) {
        if (GetContext().Search().IsDryRun()) return;

        const auto& theme = GetTheme();
        const auto& p = theme.palette;
        const float thumb = std::max(28.0f, props.previewSize);
        constexpr float rounding = 5.0f;

        std::string_view stableId = !props.id.empty() ? props.id : props.label.StableId();
        if (stableId.empty()) stableId = "tex_slot";
        ImGui::PushID(stableId.data(), stableId.data() + stableId.size());

        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 thumbMin = ImGui::GetCursorScreenPos();
        const ImVec2 thumbMax(thumbMin.x + thumb, thumbMin.y + thumb);

        const bool clickedThumb = ImGui::InvisibleButton("##TexThumb", ImVec2(thumb, thumb));
        const bool hoveredThumb = ImGui::IsItemHovered();

        if (props.onDragDropTarget && ImGui::BeginDragDropTarget()) {
            props.onDragDropTarget();
            ImGui::EndDragDropTarget();
        }

        if (props.hasTexture && props.texture != 0) {
            DrawCheckerboard(dl, thumbMin, thumbMax, 6.0f, rounding);
            dl->AddImageRounded(props.texture, thumbMin, thumbMax, ImVec2(0, 0), ImVec2(1, 1), IM_COL32_WHITE, rounding);
            dl->AddRect(thumbMin, thumbMax, ToU32(hoveredThumb ? p.accentBorder : p.borderDark), rounding, 0, 1.0f);
        } else {
            DrawInsetWell(dl, thumbMin, thumbMax, ToU32(p.bgInset), ToU32(hoveredThumb ? p.borderControl : p.borderDark), rounding);
            DrawCenteredGlyph(dl, thumbMin, thumbMax, Icon::Image, ToU32(p.textMuted), thumb * 0.42f);
        }

        if (clickedThumb && props.onPick) props.onPick();

        if (hoveredThumb) {
            if (props.onPreviewHover) {
                props.onPreviewHover();
            } else if (props.hasTexture && props.texture != 0) {
                ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));
                ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 7.0f);
                ImGui::PushStyleColor(ImGuiCol_PopupBg, p.bgPopup);
                ImGui::PushStyleColor(ImGuiCol_Border, p.borderControl);

                if (ImGui::BeginTooltip()) {
                    const ImVec2 pMin = ImGui::GetCursorScreenPos();
                    constexpr float large = 160.0f;
                    DrawCheckerboard(ImGui::GetWindowDrawList(), pMin, ImVec2(pMin.x + large, pMin.y + large), 8.0f, 4.0f);
                    ImGui::Image(props.texture, ImVec2(large, large));

                    if (!props.assetName.empty()) {
                        ImGui::Spacing();
                        ImGui::TextColored(p.textSecondary, "%.*s", static_cast<int>(props.assetName.size()), props.assetName.data());
                    }
                    ImGui::EndTooltip();
                }

                ImGui::PopStyleColor(2);
                ImGui::PopStyleVar(2);
            }
        }

        ImGui::SameLine(0.0f, 10.0f);
        ImGui::BeginGroup();
        {
            const std::string_view displayName = props.assetName.empty() ? LanguageManager::Instance().Get(keys.common.none) : props.assetName;

            if (!props.label.IsEmpty()) {
                const std::string_view title = props.label.Resolve();
                ScopedFont semiBold(theme.fonts.semiBold);
                ImGui::PushStyleColor(ImGuiCol_Text, p.textPrimary);
                ImGui::TextUnformatted(title.data(), title.data() + title.size());
                ImGui::PopStyleColor();
            }

            const float btnH = ImGui::GetFrameHeight();
            const float clearW = (props.hasTexture && props.onClear) ? (btnH + 4.0f) : 0.0f;
            const float pickW = std::max(60.0f, ImGui::GetContentRegionAvail().x - clearW);

            Button({
                .label   = Raw(displayName),
                .id      = "pick",
                .icon    = Icon::Image,
                .width   = pickW,
                .height  = btnH,
                .onClick = props.onPick,
            });

            if (props.hasTexture && props.onClear) {
                ImGui::SameLine(0.0f, 4.0f);
                IconButton({
                    .id      = "clear",
                    .icon    = Icon::Times,
                    .tooltip = keys.common.clear,
                    .width   = btnH,
                    .height  = btnH,
                    .onClick = props.onClear,
                });
            }
        }
        ImGui::EndGroup();

        ImGui::PopID();
    }
}
