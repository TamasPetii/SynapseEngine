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

#include "TexturePreview.h"
#include "Editor/Widgets/Style/DrawPrimitives.h"
#include "Editor/Widgets/Style/EditorTheme.h"
#include "Editor/Widgets/Core/UiContext.h"
#include "Editor/Widgets/Core/UiDrawHelpers.h"
#include <algorithm>

namespace Syn::UI
{
    void TexturePreviewWidget::operator()(const TexturePreviewProps& props) {
        const auto& search = GetContext().Search();
        if (search.IsDryRun()) return;
        if (props.hideWhenSearching && search.IsActive()) return;

        const auto& theme = GetTheme();
        const auto& p = theme.palette;

        const float availW = std::max(40.0f, ImGui::GetContentRegionAvail().x);
        const float boxW = (props.maxWidth > 0.0f) ? std::min(availW, props.maxWidth) : availW;
        const float boxH = std::max(40.0f, props.maxHeight);

        if (boxW < availW) ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (availW - boxW) * 0.5f);

        const ImVec2 boxMin = ImGui::GetCursorScreenPos();
        const ImVec2 boxMax(boxMin.x + boxW, boxMin.y + boxH);

        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImU32 bgCol = ToU32(props.useDeepBg ? p.bgDeepest : p.bgInset);
        DrawInsetWell(dl, boxMin, boxMax, bgCol, ToU32(p.borderDark), theme.metrics.insetRounding);

        if (props.showCheckerboard) {
            DrawCheckerboard(dl, ImVec2(boxMin.x + 2.0f, boxMin.y + 2.0f), ImVec2(boxMax.x - 2.0f, boxMax.y - 2.0f), props.checkerCellSize, 4.0f);
        }

        const float aspect = std::max(0.01f, props.aspectRatio);
        if (props.texture != 0) {
            constexpr float pad = 2.0f;
            const float innerW = std::max(1.0f, boxW - pad * 2.0f);
            const float innerH = std::max(1.0f, boxH - pad * 2.0f);

            float drawW = innerW;
            float drawH = drawW / aspect;
            if (drawH > innerH) {
                drawH = innerH;
                drawW = drawH * aspect;
            }

            const ImVec2 imgMin(boxMin.x + (boxW - drawW) * 0.5f, boxMin.y + (boxH - drawH) * 0.5f);
            const ImVec2 imgMax(imgMin.x + drawW, imgMin.y + drawH);
            dl->AddImageRounded(props.texture, imgMin, imgMax, props.uv0, props.uv1, ToU32(props.tint), 4.0f);
        } else if (props.emptyIcon && props.emptyIcon[0] != '\0') {
            DrawCenteredGlyph(dl, boxMin, boxMax, props.emptyIcon, ToU32(p.textMuted), std::clamp(boxH * 0.28f, 16.0f, 34.0f));
        }

        if (props.hoverZoom && props.texture != 0) {
            ImGui::InvisibleButton("##TexPreviewHover", ImVec2(boxW, boxH));
            if (ImGui::IsItemHovered()) {
                ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));
                ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, theme.metrics.popupRounding);
                ImGui::PushStyleColor(ImGuiCol_PopupBg, p.bgPopup);
                ImGui::PushStyleColor(ImGuiCol_Border, p.borderControl);

                if (ImGui::BeginTooltip()) {
                    const float zoomMax = std::max(64.0f, props.hoverZoomMax);
                    float zw = zoomMax;
                    float zh = zoomMax;
                    if (aspect > 1.0f) zh = zoomMax / aspect;
                    else zw = zoomMax * aspect;

                    ImGui::Image(props.texture, ImVec2(zw, zh), props.uv0, props.uv1);

                    if (!props.hoverCaption.IsEmpty()) {
                        ImGui::Spacing();
                        const std::string_view cap = props.hoverCaption.Resolve();
                        ScopedFont mono(theme.fonts.mono);
                        ImGui::PushStyleColor(ImGuiCol_Text, p.textSecondary);
                        ImGui::TextUnformatted(cap.data(), cap.data() + cap.size());
                        ImGui::PopStyleColor();
                    }

                    ImGui::EndTooltip();
                }

                ImGui::PopStyleColor(2);
                ImGui::PopStyleVar(2);
            }
        } else {
            ImGui::Dummy(ImVec2(boxW, boxH));
        }

        ImGui::Spacing();
    }

    void WaveformPreviewWidget::operator()(const WaveformPreviewProps& props) {
        const auto& search = GetContext().Search();
        if (search.IsDryRun()) return;
        if (props.hideWhenSearching && search.IsActive()) return;
        if (props.chunkCount == 0 || !props.sampleAt) return;

        const auto& theme = GetTheme();
        const auto& p = theme.palette;

        const float availW = std::max(80.0f, ImGui::GetContentRegionAvail().x);
        const float boxH = std::max(28.0f, props.height);
        const ImVec2 boxMin = ImGui::GetCursorScreenPos();
        const ImVec2 boxMax(boxMin.x + availW, boxMin.y + boxH);
        ImDrawList* dl = ImGui::GetWindowDrawList();

        DrawInsetWell(dl, boxMin, boxMax, ToU32(p.bgInset), ToU32(p.borderDark), theme.metrics.insetRounding);

        constexpr float padX = 6.0f;
        constexpr float padY = 6.0f;
        const float drawW = std::max(1.0f, availW - padX * 2.0f);
        const float halfH = (boxH - padY * 2.0f) * 0.5f;
        const float midY = boxMin.y + boxH * 0.5f;

        dl->AddLine(ImVec2(boxMin.x + padX, midY), ImVec2(boxMax.x - padX, midY), WithAlphaU32(p.borderSubtle, 0.7f), 1.0f);

        const int cols = std::max(1, static_cast<int>(drawW / 2.0f));
        const ImU32 waveCol = ToU32(WithAlpha(p.accentHover, 0.85f));

        for (int c = 0; c < cols; ++c) {
            const size_t idx0 = (static_cast<size_t>(c) * props.chunkCount) / static_cast<size_t>(cols);
            const size_t idx1 = std::max(idx0 + 1, (static_cast<size_t>(c + 1) * props.chunkCount) / static_cast<size_t>(cols));
            float mn = 0.0f;
            float mx = 0.0f;

            for (size_t i = idx0; i < std::min(idx1, props.chunkCount); ++i) {
                const auto [lo, hi] = props.sampleAt(i);
                mn = std::min(mn, lo);
                mx = std::max(mx, hi);
            }

            const float x = boxMin.x + padX + static_cast<float>(c) * 2.0f + 0.5f;
            const float yTop = midY - std::clamp(mx, -1.0f, 1.0f) * halfH;
            const float yBot = midY - std::clamp(mn, -1.0f, 1.0f) * halfH;
            dl->AddLine(ImVec2(x, std::min(yTop, midY - 0.5f)), ImVec2(x, std::max(yBot, midY + 0.5f)), waveCol, 1.5f);
        }

        ImGui::Dummy(ImVec2(availW, boxH));
        ImGui::Spacing();
    }
}
