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
#include "Editor/Widgets/Style/DrawPrimitives.h"
#include "Editor/Widgets/Style/EditorTheme.h"
#include "Editor/Widgets/Controls/Button.h"
#include "Editor/Widgets/Controls/Text.h"
#include "Editor/Widgets/Core/UiContext.h"
#include "Editor/Widgets/Core/UiDrawHelpers.h"
#include "Editor/Localization/Generated/Keys.h"
#include <algorithm>
#include <cctype>
#include <string>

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

    static std::string ToLowerCopy(std::string_view text) {
        std::string out(text);
        std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        });
        return out;
    }

    void TextureChannelSlotWidget::operator()(const TextureChannelSlotProps& props) {
        auto& search = GetContext().Search();
        const std::string_view labelText = props.label.Resolve();
        const UiSearchFilter* filter = search.Current();
        const bool matches = (!filter || !filter->IsActive()) || filter->MatchesAny(labelText, props.textureName);

        if (search.IsDryRun()) {
            if (matches) search.RecordMatch();
            return;
        }
        if (!matches) return;

        const auto& theme = GetTheme();
        const auto& p = theme.palette;
        const bool hasTexture = (props.textureId != props.invalidTextureId);
        const bool hasPreview = (hasTexture && props.preview != 0);

        const std::string_view stableId = !props.id.empty() ? props.id : props.label.StableId();
        if (!stableId.empty()) ImGui::PushID(stableId.data(), stableId.data() + stableId.size());
        else ImGui::PushID("##TexChan");

        // 1. Channel header row
        const float headerStartY = ImGui::GetCursorPosY();
        constexpr float clearBtnSize = 20.0f;
        {
            ScopedFont semiBold(theme.fonts.semiBold);
            ImGui::PushStyleColor(ImGuiCol_Text, hasTexture ? p.textPrimary : p.textSecondary);
            ImGui::TextUnformatted(labelText.data(), labelText.data() + labelText.size());
            ImGui::PopStyleColor();
        }

        if (hasTexture) {
            const float rightX = ImGui::GetWindowContentRegionMax().x - clearBtnSize;
            if (rightX > ImGui::GetCursorPosX() + 6.0f) {
                ImGui::SameLine();
                ImGui::SetCursorPosX(rightX);
                ImGui::SetCursorPosY(headerStartY - 1.0f);
                IconButton({
                    .id      = "clear",
                    .icon    = Icon::Times,
                    .tooltip = props.clearTooltip,
                    .width   = clearBtnSize,
                    .height  = clearBtnSize,
                    .onClick = [&] { if (props.onTextureChange) props.onTextureChange(props.invalidTextureId); },
                });
            }
        }

        ImGui::Spacing();

        // 2. Preview thumbnail + Texture/Sampler selectors
        const float comboH = ImGui::GetFrameHeight();
        const float comboGapY = ImGui::GetStyle().ItemSpacing.y;
        const float previewSize = comboH * 2.0f + comboGapY;
        constexpr float previewGapX = 10.0f;
        constexpr float previewRounding = 5.0f;

        const ImVec2 prevMin = ImGui::GetCursorScreenPos();
        const ImVec2 prevMax(prevMin.x + previewSize, prevMin.y + previewSize);
        ImDrawList* dl = ImGui::GetWindowDrawList();

        ImGui::InvisibleButton("##TexPreviewHit", ImVec2(previewSize, previewSize));
        const bool previewHovered = ImGui::IsItemHovered();

        DrawInsetWell(dl, prevMin, prevMax, ToU32(p.bgInset), ToU32(previewHovered ? p.borderControl : p.borderDark), previewRounding);

        if (hasPreview) {
            dl->AddImageRounded(
                props.preview,
                ImVec2(prevMin.x + 1.0f, prevMin.y + 1.0f),
                ImVec2(prevMax.x - 1.0f, prevMax.y - 1.0f),
                ImVec2(0.0f, 0.0f),
                ImVec2(1.0f, 1.0f),
                IM_COL32_WHITE,
                std::max(1.0f, previewRounding - 1.0f)
            );
        } else {
            const float glyphSize = std::clamp(previewSize * 0.36f, 16.0f, 26.0f);
            DrawCenteredGlyph(dl, prevMin, prevMax, Icon::Image, WithAlphaU32(p.textMuted, 0.55f), glyphSize);
        }

        if (previewHovered) {
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.0f, 8.0f));
            ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, theme.metrics.popupRounding);
            ImGui::PushStyleColor(ImGuiCol_PopupBg, p.bgPopup);
            ImGui::PushStyleColor(ImGuiCol_Border, p.borderControl);

            if (ImGui::BeginTooltip()) {
                {
                    ScopedFont titleFont(theme.fonts.semiBold);
                    ImGui::PushStyleColor(ImGuiCol_Text, p.textPrimary);
                    ImGui::TextUnformatted(labelText.data(), labelText.data() + labelText.size());
                    ImGui::PopStyleColor();
                }

                {
                    ScopedFont mono(theme.fonts.mono);
                    if (hasTexture) {
                        ImGui::TextColored(p.textSecondary, "%.*s (#%u)", static_cast<int>(props.textureName.size()), props.textureName.data(), props.textureId);
                    } else {
                        const std::string_view noneMsg = props.noTextureText.Resolve();
                        ImGui::PushStyleColor(ImGuiCol_Text, p.textMuted);
                        ImGui::TextUnformatted(noneMsg.data(), noneMsg.data() + noneMsg.size());
                        ImGui::PopStyleColor();
                    }
                }

                if (hasPreview) {
                    ImGui::Spacing();
                    constexpr float largePreview = 192.0f;
                    const ImVec2 lpMin = ImGui::GetCursorScreenPos();
                    const ImVec2 lpMax(lpMin.x + largePreview, lpMin.y + largePreview);
                    ImDrawList* tipDl = ImGui::GetWindowDrawList();
                    DrawInsetWell(tipDl, lpMin, lpMax, ToU32(p.bgInset), ToU32(p.borderDark), 5.0f);
                    tipDl->AddImageRounded(
                        props.preview,
                        ImVec2(lpMin.x + 1.0f, lpMin.y + 1.0f),
                        ImVec2(lpMax.x - 1.0f, lpMax.y - 1.0f),
                        ImVec2(0.0f, 0.0f),
                        ImVec2(1.0f, 1.0f),
                        IM_COL32_WHITE,
                        4.0f
                    );
                    ImGui::Dummy(ImVec2(largePreview, largePreview));
                }

                ImGui::EndTooltip();
            }

            ImGui::PopStyleColor(2);
            ImGui::PopStyleVar(2);
        }

        ImGui::SameLine(0.0f, previewGapX);
        ImGui::BeginGroup();

        constexpr float fieldLabelW = 58.0f;
        const float comboAvailW = std::max(60.0f, ImGui::GetContentRegionAvail().x - fieldLabelW - 6.0f);

        // Row 1: Texture combo with inline filter
        {
            const std::string_view texLbl = props.textureLabel.Resolve();
            const float rowStartY = ImGui::GetCursorPosY();
            ImGui::AlignTextToFramePadding();
            ImGui::PushStyleColor(ImGuiCol_Text, p.textMuted);
            ImGui::TextUnformatted(texLbl.data(), texLbl.data() + texLbl.size());
            ImGui::PopStyleColor();
            ImGui::SameLine(0.0f, 0.0f);
            const float lblW = ImGui::CalcTextSize(texLbl.data(), texLbl.data() + texLbl.size()).x;
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0f, fieldLabelW - lblW) + 6.0f);
            ImGui::SetCursorPosY(rowStartY);
            ImGui::SetNextItemWidth(comboAvailW);

            const std::string texPreview(props.textureName);
            if (ImGui::BeginCombo("##TexCombo", texPreview.c_str(), ImGuiComboFlags_HeightLarge)) {
                static std::string s_comboFilter;
                if (ImGui::IsWindowAppearing()) s_comboFilter.clear();

                if (props.textures.size() > 8) {
                    SearchBar({
                        .id          = "tex.filter",
                        .value       = s_comboFilter,
                        .placeholder = props.filterPlaceholder,
                        .onChange    = [&](std::string q) { s_comboFilter = std::move(q); },
                    });
                    ImGui::Spacing();
                    ImGui::Separator();
                    ImGui::Spacing();
                }

                const std::string filterLow = ToLowerCopy(s_comboFilter);
                const std::string noneText(LanguageManager::Instance().Get(keys.common.none));

                if (filterLow.empty() || ToLowerCopy(noneText).find(filterLow) != std::string::npos) {
                    const bool isNone = (props.textureId == props.invalidTextureId);
                    if (ImGui::Selectable(noneText.c_str(), isNone) && !isNone) {
                        if (props.onTextureChange) props.onTextureChange(props.invalidTextureId);
                    }
                    if (isNone) ImGui::SetItemDefaultFocus();
                }

                for (const auto& opt : props.textures) {
                    if (!filterLow.empty() && ToLowerCopy(opt.name).find(filterLow) == std::string::npos) continue;

                    const bool isSelected = (props.textureId == opt.id);
                    ImGui::PushID(static_cast<int>(opt.id));
                    const std::string optName(opt.name);
                    if (ImGui::Selectable(optName.c_str(), isSelected) && !isSelected) {
                        if (props.onTextureChange) props.onTextureChange(opt.id);
                    }
                    if (isSelected) ImGui::SetItemDefaultFocus();
                    ImGui::PopID();
                }

                ImGui::EndCombo();
            }
        }

        // Row 2: Sampler combo
        {
            const std::string_view sampLbl = props.samplerLabel.Resolve();
            const float rowStartY = ImGui::GetCursorPosY();
            ImGui::AlignTextToFramePadding();
            ImGui::PushStyleColor(ImGuiCol_Text, p.textMuted);
            ImGui::TextUnformatted(sampLbl.data(), sampLbl.data() + sampLbl.size());
            ImGui::PopStyleColor();
            ImGui::SameLine(0.0f, 0.0f);
            const float lblW = ImGui::CalcTextSize(sampLbl.data(), sampLbl.data() + sampLbl.size()).x;
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0f, fieldLabelW - lblW) + 6.0f);
            ImGui::SetCursorPosY(rowStartY);
            ImGui::SetNextItemWidth(comboAvailW);

            const std::string sampPreview(props.samplerName);
            if (ImGui::BeginCombo("##SampCombo", sampPreview.c_str())) {
                const bool isDefault = (props.samplerId == props.invalidSamplerId || props.samplerId == props.defaultSamplerSentinel);
                const std::string defLabel(props.defaultLabel.Resolve());
                if (ImGui::Selectable(defLabel.c_str(), isDefault) && props.samplerId != props.invalidSamplerId) {
                    if (props.onSamplerChange) props.onSamplerChange(props.invalidSamplerId);
                }
                if (isDefault) ImGui::SetItemDefaultFocus();

                for (const auto& opt : props.samplers) {
                    const bool isSelected = (props.samplerId == opt.id);
                    ImGui::PushID(static_cast<int>(opt.id));
                    const std::string optName(opt.name);
                    if (ImGui::Selectable(optName.c_str(), isSelected) && !isSelected) {
                        if (props.onSamplerChange) props.onSamplerChange(opt.id);
                    }
                    if (isSelected) ImGui::SetItemDefaultFocus();
                    ImGui::PopID();
                }

                ImGui::EndCombo();
            }
        }

        ImGui::EndGroup();

        if (props.drawBottomDivider && !search.IsActive()) {
            ImGui::Spacing();
            const ImVec2 sepPos = ImGui::GetCursorScreenPos();
            const float sepW = ImGui::GetContentRegionAvail().x;
            DrawEtchedSeparator(ImGui::GetWindowDrawList(), sepPos.x, sepPos.x + sepW, sepPos.y + 3.0f);
            ImGui::Dummy(ImVec2(0.0f, 8.0f));
        } else if (props.drawBottomDivider) {
            ImGui::Spacing();
        }

        ImGui::PopID();
    }
}
