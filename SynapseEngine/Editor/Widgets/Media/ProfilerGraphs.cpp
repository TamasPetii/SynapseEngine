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

#include "ProfilerGraphs.h"
#include "Editor/Widgets/Style/DrawPrimitives.h"
#include "Editor/Widgets/Style/EditorTheme.h"
#include "Editor/Widgets/Core/UiContext.h"
#include <algorithm>
#include <cmath>
#include <imgui.h>
#include <string>
#include <vector>

namespace Syn::UI
{
    void FrameTimeGraphWidget::operator()(const FrameTimeGraphProps& props) {
        if (GetContext().Search().IsDryRun()) return;

        const auto& theme = GetTheme();
        const auto& p = theme.palette;
        const float width = std::max(60.0f, ImGui::GetContentRegionAvail().x);
        const ImVec2 min = ImGui::GetCursorScreenPos();
        const ImVec2 max(min.x + width, min.y + props.height);

        std::string btnId("##FTGraph_");
        btnId.append(props.id.empty() ? "default" : props.id);
        ImGui::InvisibleButton(btnId.c_str(), ImVec2(width, props.height));
        const bool hovered = ImGui::IsItemHovered();

        ImDrawList* dl = ImGui::GetWindowDrawList();
        DrawInsetWell(dl, min, max, ToU32(p.bgInset), ToU32(hovered ? p.borderControl : p.borderDark), theme.metrics.insetRounding);
        dl->PushClipRect(ImVec2(min.x + 2.0f, min.y + 2.0f), ImVec2(max.x - 2.0f, max.y - 2.0f), true);

        const std::string_view overlay = props.overlay.Resolve();
        const float headerSpace = !overlay.empty() ? (ImGui::GetTextLineHeight() + 10.0f) : 6.0f;
        constexpr float padX = 6.0f;
        const float plotTop = min.y + headerSpace;
        const float baseY = max.y - 5.0f;
        const float plotW = std::max(1.0f, width - padX * 2.0f);
        const float plotH = std::max(1.0f, baseY - plotTop);

        for (int g = 0; g < 3; ++g) {
            const float gy = std::floor(plotTop + plotH * (static_cast<float>(g) * 0.5f)) + 0.5f;
            dl->AddLine(ImVec2(min.x + padX, gy), ImVec2(max.x - padX, gy), WithAlphaU32(p.textMuted, 0.14f), 1.0f);
        }

        const int historySize = static_cast<int>(props.history.size());
        if (historySize > 1 && props.count > 1) {
            const int count = std::min(props.count, historySize);
            const int startIdx = (props.offset - count + historySize * 2) % historySize;

            std::vector<float> sorted;
            sorted.reserve(static_cast<size_t>(count));
            for (int i = 0; i < count; ++i) sorted.push_back(props.history[static_cast<size_t>((startIdx + i) % historySize)]);
            std::sort(sorted.begin(), sorted.end());

            const float p05 = sorted[static_cast<size_t>(std::floor(0.05f * static_cast<float>(count - 1)))];
            const float p95 = sorted[static_cast<size_t>(std::floor(0.95f * static_cast<float>(count - 1)))];
            const float med = sorted[static_cast<size_t>(count / 2)];
            const float coreSpan = std::max({ p95 - p05, med * 0.18f, 0.40f });

            const float minScaleMs = std::max(0.0f, p05 - coreSpan * 0.35f);
            const float scaleSpan = std::max(0.01f, (p95 + coreSpan * 0.55f) - minScaleMs);

            auto valueToY = [&](float ms) -> float {
                return baseY - std::clamp((ms - minScaleMs) / scaleSpan, 0.0f, 1.0f) * plotH;
            };

            const float stepX = plotW / static_cast<float>(std::max(1, historySize - 1));
            const float startX = (max.x - padX) - stepX * static_cast<float>(count - 1);
            const ImU32 fillCol = WithAlphaU32(p.accent, 0.16f);
            const ImU32 lineCol = ToU32(p.accentHover);

            ImVec2 prevPt(startX, valueToY(props.history[static_cast<size_t>(startIdx)]));
            for (int i = 1; i < count; ++i) {
                const float val = props.history[static_cast<size_t>((startIdx + i) % historySize)];
                const ImVec2 curPt(startX + stepX * static_cast<float>(i), valueToY(val));
                dl->AddQuadFilled(prevPt, curPt, ImVec2(curPt.x, baseY), ImVec2(prevPt.x, baseY), fillCol);
                dl->AddLine(prevPt, curPt, lineCol, 1.6f);
                prevPt = curPt;
            }

            if (hovered) {
                const int hoverIdx = std::clamp(static_cast<int>(std::round((ImGui::GetMousePos().x - startX) / stepX)), 0, count - 1);
                const float hoverMs = props.history[static_cast<size_t>((startIdx + hoverIdx) % historySize)];
                const float hx = startX + stepX * static_cast<float>(hoverIdx);
                const float hy = valueToY(hoverMs);

                dl->AddLine(ImVec2(hx, plotTop), ImVec2(hx, baseY), WithAlphaU32(p.textPrimary, 0.30f), 1.0f);
                dl->AddCircleFilled(ImVec2(hx, hy), 3.2f, ToU32(p.accentHover), 12);

                const float hoverFps = (hoverMs > 0.001f) ? (1000.0f / hoverMs) : 0.0f;
                ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 6.0f));
                ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 6.0f);
                ImGui::PushStyleColor(ImGuiCol_PopupBg, p.bgPopup);
                ImGui::PushStyleColor(ImGuiCol_Border, p.borderControl);

                if (ImGui::BeginTooltip()) {
                    {
                        ScopedFont mono(theme.fonts.mono);
                        ImGui::TextColored(p.textPrimary, "%.2f ms  (%.1f FPS)", hoverMs, hoverFps);
                    }
                    ImGui::EndTooltip();
                }

                ImGui::PopStyleColor(2);
                ImGui::PopStyleVar(2);
            }
        }

        if (!overlay.empty()) {
            ScopedFont labelFont(theme.fonts.semiBold);
            const ImVec2 ts = ImGui::CalcTextSize(overlay.data(), overlay.data() + overlay.size());
            dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), ImVec2(min.x + (width - ts.x) * 0.5f, min.y + 5.0f), ToU32(p.textPrimary), overlay.data(), overlay.data() + overlay.size());
        }

        dl->PopClipRect();
    }

    void MemoryGraphWidget::operator()(const MemoryGraphProps& props) {
        if (GetContext().Search().IsDryRun()) return;

        const auto& theme = GetTheme();
        const auto& p = theme.palette;
        const float width = std::max(60.0f, ImGui::GetContentRegionAvail().x);
        const ImVec2 min = ImGui::GetCursorScreenPos();
        const ImVec2 max(min.x + width, min.y + props.height);

        std::string btnId("##MemGraph_");
        btnId.append(props.id.empty() ? "default" : props.id);
        ImGui::InvisibleButton(btnId.c_str(), ImVec2(width, props.height));
        const bool hovered = ImGui::IsItemHovered();

        ImDrawList* dl = ImGui::GetWindowDrawList();
        DrawInsetWell(dl, min, max, ToU32(p.bgInset), ToU32(hovered ? p.borderControl : p.borderDark), theme.metrics.insetRounding);
        dl->PushClipRect(ImVec2(min.x + 2.0f, min.y + 2.0f), ImVec2(max.x - 2.0f, max.y - 2.0f), true);

        const std::string_view overlay = props.overlay.Resolve();
        const float headerSpace = !overlay.empty() ? (ImGui::GetTextLineHeight() + 10.0f) : 6.0f;
        constexpr float padX = 6.0f;
        const float plotTop = min.y + headerSpace;
        const float baseY = max.y - 5.0f;
        const float plotW = std::max(1.0f, width - padX * 2.0f);
        const float plotH = std::max(1.0f, baseY - plotTop);

        for (int g = 0; g < 3; ++g) {
            const float gy = std::floor(plotTop + plotH * (static_cast<float>(g) * 0.5f)) + 0.5f;
            dl->AddLine(ImVec2(min.x + padX, gy), ImVec2(max.x - padX, gy), WithAlphaU32(p.textMuted, 0.14f), 1.0f);
        }

        const int historySize = static_cast<int>(props.historyMB.size());
        if (historySize > 1 && props.count > 0) {
            const int count = std::min(props.count, historySize);
            const int startIdx = (props.offset - count + historySize * 2) % historySize;

            float minVal = props.historyMB[static_cast<size_t>(startIdx)];
            float maxVal = minVal;
            for (int i = 1; i < count; ++i) {
                const float v = props.historyMB[static_cast<size_t>((startIdx + i) % historySize)];
                minVal = std::min(minVal, v);
                maxVal = std::max(maxVal, v);
            }

            const float span = std::max({ maxVal - minVal, maxVal * 0.15f, 16.0f });
            const float minScale = std::max(0.0f, minVal - span * 0.50f);
            float maxScale = maxVal + span * 0.45f;
            if (props.budgetMB > 0.0f && maxScale > props.budgetMB * 1.15f) maxScale = std::max(maxVal * 1.05f, props.budgetMB);
            const float scaleSpan = std::max(1.0f, maxScale - minScale);

            auto valueToY = [&](float mb) -> float {
                return baseY - std::clamp((mb - minScale) / scaleSpan, 0.0f, 1.0f) * plotH;
            };

            const float stepX = plotW / static_cast<float>(std::max(1, historySize - 1));
            const float startX = (max.x - padX) - stepX * static_cast<float>(count - 1);
            const ImU32 fillCol = WithAlphaU32(p.accent, 0.16f);
            const ImU32 lineCol = ToU32(p.accentHover);

            if (count == 1) {
                const float y = valueToY(props.historyMB[static_cast<size_t>(startIdx)]);
                dl->AddRectFilled(ImVec2(min.x + padX, y), ImVec2(max.x - padX, baseY), fillCol);
                dl->AddLine(ImVec2(min.x + padX, y), ImVec2(max.x - padX, y), lineCol, 1.6f);
            } else {
                ImVec2 prevPt(startX, valueToY(props.historyMB[static_cast<size_t>(startIdx)]));
                for (int i = 1; i < count; ++i) {
                    const float val = props.historyMB[static_cast<size_t>((startIdx + i) % historySize)];
                    const ImVec2 curPt(startX + stepX * static_cast<float>(i), valueToY(val));
                    dl->AddQuadFilled(prevPt, curPt, ImVec2(curPt.x, baseY), ImVec2(prevPt.x, baseY), fillCol);
                    dl->AddLine(prevPt, curPt, lineCol, 1.6f);
                    prevPt = curPt;
                }
            }

            if (hovered && count > 1) {
                const int hoverIdx = std::clamp(static_cast<int>(std::round((ImGui::GetMousePos().x - startX) / stepX)), 0, count - 1);
                const float hoverMB = props.historyMB[static_cast<size_t>((startIdx + hoverIdx) % historySize)];
                const float hx = startX + stepX * static_cast<float>(hoverIdx);
                const float hy = valueToY(hoverMB);

                dl->AddLine(ImVec2(hx, plotTop), ImVec2(hx, baseY), WithAlphaU32(p.textPrimary, 0.30f), 1.0f);
                dl->AddCircleFilled(ImVec2(hx, hy), 3.2f, ToU32(p.accentHover), 12);

                ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 6.0f));
                ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 6.0f);
                ImGui::PushStyleColor(ImGuiCol_PopupBg, p.bgPopup);
                ImGui::PushStyleColor(ImGuiCol_Border, p.borderControl);

                if (ImGui::BeginTooltip()) {
                    {
                        ScopedFont mono(theme.fonts.mono);
                        if (hoverMB >= 1024.0f) ImGui::TextColored(p.textPrimary, "%.2f GB (%.1f MB)", hoverMB / 1024.0f, hoverMB);
                        else ImGui::TextColored(p.textPrimary, "%.1f MB", hoverMB);
                    }
                    ImGui::EndTooltip();
                }

                ImGui::PopStyleColor(2);
                ImGui::PopStyleVar(2);
            }
        }

        if (!overlay.empty()) {
            ScopedFont labelFont(theme.fonts.semiBold);
            const ImVec2 ts = ImGui::CalcTextSize(overlay.data(), overlay.data() + overlay.size());
            dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), ImVec2(min.x + (width - ts.x) * 0.5f, min.y + 5.0f), ToU32(p.textPrimary), overlay.data(), overlay.data() + overlay.size());
        }

        dl->PopClipRect();
    }
}
