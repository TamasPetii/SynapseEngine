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

#include "ProfilerWidgets.h"
#include "Editor/Style/EditorTheme.h"
#include "Editor/Style/DrawPrimitives.h"
#include <algorithm>
#include <cmath>
#include <format>
#include <string>
#include <vector>

namespace Syn::UI {

    void DrawTimingStatsTooltip(
        const char* title,
        const char* subtitle,
        const TimingStats& stats,
        double totalRefMs,
        uint32_t windowCapacity,
        bool isCaptured)
    {
        const auto& theme = GetTheme();
        const auto& p = theme.palette;

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.0f, 8.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 7.0f);
        ImGui::PushStyleColor(ImGuiCol_PopupBg, p.bgPopup);
        ImGui::PushStyleColor(ImGuiCol_Border, p.borderControl);

        if (ImGui::BeginTooltip()) {
            {
                ScopedFont titleFont(theme.fonts.semiBold);
                ImGui::TextColored(p.textPrimary, "%s", title ? title : "");
            }

            if (subtitle && subtitle[0] != '\0') {
                ImGui::TextColored(p.textMuted, "%s", subtitle);
            }

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            const double pct = (totalRefMs > 0.0001) ? ((stats.meanMs / totalRefMs) * 100.0) : 0.0;

            if (ImGui::BeginTable("##TimingTooltipGrid", 4, ImGuiTableFlags_SizingFixedFit)) {
                auto addPair = [&](const char* k1, const std::string& v1, const char* k2, const std::string& v2) {
                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);
                    ImGui::TextColored(p.textMuted, "%s", k1);
                    ImGui::TableSetColumnIndex(1);
                    {
                        ScopedFont mono(theme.fonts.mono);
                        ImGui::TextColored(p.textPrimary, "%s  ", v1.c_str());
                    }
                    ImGui::TableSetColumnIndex(2);
                    ImGui::TextColored(p.textMuted, "%s", k2);
                    ImGui::TableSetColumnIndex(3);
                    {
                        ScopedFont mono(theme.fonts.mono);
                        ImGui::TextColored(p.textPrimary, "%s", v2.c_str());
                    }
                };

                addPair("Last",   std::format("{:.3f} ms", stats.lastMs),   "P50",   std::format("{:.3f} ms", stats.p50Ms));
                addPair("Mean",   std::format("{:.3f} ms", stats.meanMs),   "P80",   std::format("{:.3f} ms", stats.p80Ms));
                addPair("StdDev", std::format("{:.3f} ms", stats.stdDevMs), "P95",   std::format("{:.3f} ms", stats.p95Ms));
                addPair("Min",    std::format("{:.3f} ms", stats.minMs),    "P99",   std::format("{:.3f} ms", stats.p99Ms));
                addPair("Max",    std::format("{:.3f} ms", stats.maxMs),    "% Tot", std::format("{:.1f}%", pct));

                ImGui::EndTable();
            }

            ImGui::Spacing();
            if (windowCapacity > 0) {
                ImGui::TextColored(p.textMuted, "%s: %u / %u frames",
                    isCaptured ? "Captured" : "Window",
                    stats.sampleCount,
                    windowCapacity
                );
            } else {
                ImGui::TextColored(p.textMuted, "Samples: %u frames", stats.sampleCount);
            }

            ImGui::EndTooltip();
        }

        ImGui::PopStyleColor(2);
        ImGui::PopStyleVar(2);
    }

    void DrawFrameTimeGraph(
        const float* historyData,
        int historySize,
        int historyOffset,
        int validCount,
        const char* overlayText,
        float height)
    {
        const auto& theme = GetTheme();
        const auto& p = theme.palette;
        const float width = std::max(60.0f, ImGui::GetContentRegionAvail().x);
        const ImVec2 min = ImGui::GetCursorScreenPos();
        const ImVec2 max(min.x + width, min.y + height);

        ImGui::InvisibleButton("##FrameTimeGraphArea", ImVec2(width, height));
        const bool hovered = ImGui::IsItemHovered();

        ImDrawList* dl = ImGui::GetWindowDrawList();
        DrawInsetWell(dl, min, max, ToU32(p.bgInset), ToU32(hovered ? p.borderControl : p.borderDark), theme.metrics.insetRounding);

        dl->PushClipRect(ImVec2(min.x + 2.0f, min.y + 2.0f), ImVec2(max.x - 2.0f, max.y - 2.0f), true);

        const float headerSpace = (overlayText && overlayText[0] != '\0') ? (ImGui::GetTextLineHeight() + 10.0f) : 6.0f;
        const float padX = 6.0f;
        const float padBot = 5.0f;
        const float plotTop = min.y + headerSpace;
        const float baseY = max.y - padBot;
        const float plotW = std::max(1.0f, width - padX * 2.0f);
        const float plotH = std::max(1.0f, baseY - plotTop);

        // Subtle horizontal grid lines inside plot area
        for (int g = 0; g < 3; ++g) {
            const float gy = std::floor(plotTop + plotH * (static_cast<float>(g) / 2.0f)) + 0.5f;
            dl->AddLine(ImVec2(min.x + padX, gy), ImVec2(max.x - padX, gy), WithAlphaU32(p.textMuted, 0.14f), 1.0f);
        }

        if (historyData && historySize > 1 && validCount > 1) {
            const int count = std::min(validCount, historySize);
            const int startIdx = (historyOffset - count + historySize * 2) % historySize;

            // Tight robust auto-range [minScale, maxScale] using P05..P95 so normal fluctuations fill the chart clearly
            std::vector<float> sorted;
            sorted.reserve(static_cast<size_t>(count));
            for (int i = 0; i < count; ++i) {
                sorted.push_back(historyData[(startIdx + i) % historySize]);
            }
            std::sort(sorted.begin(), sorted.end());

            const float p05 = sorted[static_cast<size_t>(std::floor(0.05f * static_cast<float>(count - 1)))];
            const float p95 = sorted[static_cast<size_t>(std::floor(0.95f * static_cast<float>(count - 1)))];
            const float med = sorted[static_cast<size_t>(count / 2)];
            const float coreSpan = std::max({ p95 - p05, med * 0.18f, 0.40f });

            const float minScaleMs = std::max(0.0f, p05 - coreSpan * 0.35f);
            const float maxScaleMs = p95 + coreSpan * 0.55f;
            const float scaleSpan = std::max(0.01f, maxScaleMs - minScaleMs);

            auto valueToY = [&](float ms) -> float {
                const float t = std::clamp((ms - minScaleMs) / scaleSpan, 0.0f, 1.0f);
                return baseY - t * plotH;
            };

            const float stepX = plotW / static_cast<float>(std::max(1, historySize - 1));
            const float startX = (max.x - padX) - stepX * static_cast<float>(count - 1);

            const ImU32 fillCol = WithAlphaU32(p.accent, 0.16f);
            const ImU32 lineCol = ToU32(p.accentHover);

            ImVec2 prevPt(startX, valueToY(historyData[startIdx]));
            for (int i = 1; i < count; ++i) {
                const float val = historyData[(startIdx + i) % historySize];
                const ImVec2 curPt(startX + stepX * static_cast<float>(i), valueToY(val));

                dl->AddQuadFilled(
                    prevPt,
                    curPt,
                    ImVec2(curPt.x, baseY),
                    ImVec2(prevPt.x, baseY),
                    fillCol
                );
                dl->AddLine(prevPt, curPt, lineCol, 1.6f);
                prevPt = curPt;
            }

            if (hovered) {
                const float mouseX = ImGui::GetMousePos().x;
                const int hoverIdx = std::clamp(
                    static_cast<int>(std::round((mouseX - startX) / stepX)),
                    0,
                    count - 1
                );
                const float hoverMs = historyData[(startIdx + hoverIdx) % historySize];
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

        if (overlayText && overlayText[0] != '\0') {
            ScopedFont labelFont(theme.fonts.semiBold);
            const ImVec2 ts = ImGui::CalcTextSize(overlayText);
            dl->AddText(
                ImGui::GetFont(),
                ImGui::GetFontSize(),
                ImVec2(min.x + (width - ts.x) * 0.5f, min.y + 5.0f),
                ToU32(p.textPrimary),
                overlayText
            );
        }

        dl->PopClipRect();
    }

    void DrawMemoryUsageGraph(
        const float* historyMB,
        int historySize,
        int historyOffset,
        int validCount,
        float budgetMB,
        const char* overlayText,
        float height)
    {
        const auto& theme = GetTheme();
        const auto& p = theme.palette;
        const float width = std::max(60.0f, ImGui::GetContentRegionAvail().x);
        const ImVec2 min = ImGui::GetCursorScreenPos();
        const ImVec2 max(min.x + width, min.y + height);

        ImGui::InvisibleButton("##MemoryUsageGraphArea", ImVec2(width, height));
        const bool hovered = ImGui::IsItemHovered();

        ImDrawList* dl = ImGui::GetWindowDrawList();
        DrawInsetWell(dl, min, max, ToU32(p.bgInset), ToU32(hovered ? p.borderControl : p.borderDark), theme.metrics.insetRounding);

        dl->PushClipRect(ImVec2(min.x + 2.0f, min.y + 2.0f), ImVec2(max.x - 2.0f, max.y - 2.0f), true);

        const float headerSpace = (overlayText && overlayText[0] != '\0') ? (ImGui::GetTextLineHeight() + 10.0f) : 6.0f;
        const float padX = 6.0f;
        const float padBot = 5.0f;
        const float plotTop = min.y + headerSpace;
        const float baseY = max.y - padBot;
        const float plotW = std::max(1.0f, width - padX * 2.0f);
        const float plotH = std::max(1.0f, baseY - plotTop);

        for (int g = 0; g < 3; ++g) {
            const float gy = std::floor(plotTop + plotH * (static_cast<float>(g) / 2.0f)) + 0.5f;
            dl->AddLine(ImVec2(min.x + padX, gy), ImVec2(max.x - padX, gy), WithAlphaU32(p.textMuted, 0.14f), 1.0f);
        }

        if (historyMB && historySize > 1 && validCount > 0) {
            const int count = std::min(validCount, historySize);
            const int startIdx = (historyOffset - count + historySize * 2) % historySize;

            float minVal = historyMB[startIdx];
            float maxVal = historyMB[startIdx];
            for (int i = 1; i < count; ++i) {
                const float v = historyMB[(startIdx + i) % historySize];
                minVal = std::min(minVal, v);
                maxVal = std::max(maxVal, v);
            }

            // Show clear headroom above usage while keeping fluctuations readable
            const float span = std::max({ maxVal - minVal, maxVal * 0.15f, 16.0f });
            const float minScale = std::max(0.0f, minVal - span * 0.50f);
            float maxScale = maxVal + span * 0.45f;
            if (budgetMB > 0.0f && maxScale > budgetMB * 1.15f) {
                maxScale = std::max(maxVal * 1.05f, budgetMB);
            }
            const float scaleSpan = std::max(1.0f, maxScale - minScale);

            auto valueToY = [&](float mb) -> float {
                const float t = std::clamp((mb - minScale) / scaleSpan, 0.0f, 1.0f);
                return baseY - t * plotH;
            };

            const float stepX = plotW / static_cast<float>(std::max(1, historySize - 1));
            const float startX = (max.x - padX) - stepX * static_cast<float>(count - 1);

            const ImU32 fillCol = WithAlphaU32(p.accent, 0.16f);
            const ImU32 lineCol = ToU32(p.accentHover);

            if (count == 1) {
                const float y = valueToY(historyMB[startIdx]);
                dl->AddRectFilled(ImVec2(min.x + padX, y), ImVec2(max.x - padX, baseY), fillCol);
                dl->AddLine(ImVec2(min.x + padX, y), ImVec2(max.x - padX, y), lineCol, 1.6f);
            } else {
                ImVec2 prevPt(startX, valueToY(historyMB[startIdx]));
                for (int i = 1; i < count; ++i) {
                    const float val = historyMB[(startIdx + i) % historySize];
                    const ImVec2 curPt(startX + stepX * static_cast<float>(i), valueToY(val));

                    dl->AddQuadFilled(
                        prevPt,
                        curPt,
                        ImVec2(curPt.x, baseY),
                        ImVec2(prevPt.x, baseY),
                        fillCol
                    );
                    dl->AddLine(prevPt, curPt, lineCol, 1.6f);
                    prevPt = curPt;
                }
            }

            if (hovered && count > 1) {
                const float mouseX = ImGui::GetMousePos().x;
                const int hoverIdx = std::clamp(
                    static_cast<int>(std::round((mouseX - startX) / stepX)),
                    0,
                    count - 1
                );
                const float hoverMB = historyMB[(startIdx + hoverIdx) % historySize];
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
                        if (hoverMB >= 1024.0f) {
                            ImGui::TextColored(p.textPrimary, "%.2f GB (%.1f MB)", hoverMB / 1024.0f, hoverMB);
                        } else {
                            ImGui::TextColored(p.textPrimary, "%.1f MB", hoverMB);
                        }
                    }
                    ImGui::EndTooltip();
                }
                ImGui::PopStyleColor(2);
                ImGui::PopStyleVar(2);
            }
        }

        if (overlayText && overlayText[0] != '\0') {
            ScopedFont labelFont(theme.fonts.semiBold);
            const ImVec2 ts = ImGui::CalcTextSize(overlayText);
            dl->AddText(
                ImGui::GetFont(),
                ImGui::GetFontSize(),
                ImVec2(min.x + (width - ts.x) * 0.5f, min.y + 5.0f),
                ToU32(p.textPrimary),
                overlayText
            );
        }

        dl->PopClipRect();
    }

}
