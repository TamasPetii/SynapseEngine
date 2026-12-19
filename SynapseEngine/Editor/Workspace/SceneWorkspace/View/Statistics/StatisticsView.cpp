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

#include "StatisticsView.h"
#include "Editor/Manager/EditorIcons.h"
#include "Editor/Style/EditorTheme.h"
#include "Editor/Style/DrawPrimitives.h"
#include "Editor/Widgets/CardWidget.h"
#include "Editor/Widgets/Controls.h"
#include "Editor/Widgets/PropertyGrid.h"
#include "Editor/Widgets/SurfaceWidgets.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <format>
#include <imgui.h>

namespace Syn
{
    namespace {
        // Unified geometry matching TreeRowWidget (Scene Hierarchy) and BenchmarkView
        constexpr float kTreeLeftPad    = 4.0f;
        constexpr float kTreeIndentStep = 18.0f;
        constexpr float kTreeChevronW   = 16.0f;
        constexpr float kTreeRowHeight  = 26.0f;

        const char* SpatialAccelLabel(SpatialAccelerationType mode, bool mixed) {
            if (mixed) return "Mixed";
            switch (mode) {
            case SpatialAccelerationType::StaticBvh: return "Static";
            case SpatialAccelerationType::MortonBvh: return "Morton";
            case SpatialAccelerationType::None:      return "Off";
            default:                                 return "Off";
            }
        }

        const char* CullingDeviceLabel(CullingDeviceType device) {
            return (device == CullingDeviceType::GPU) ? "GPU" : "CPU";
        }

        void BeginStyledTooltip() {
            const auto& p = Syn::UI::GetTheme().palette;
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.0f, 8.0f));
            ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 7.0f);
            ImGui::PushStyleColor(ImGuiCol_PopupBg, p.bgPopup);
            ImGui::PushStyleColor(ImGuiCol_Border, p.borderControl);
        }

        void EndStyledTooltip() {
            ImGui::PopStyleColor(2);
            ImGui::PopStyleVar(2);
        }
    }

    std::string StatisticsView::FormatCompactCount(uint64_t value) {
        if (value >= 1'000'000'000ull) {
            return std::format("{:.2f}B", static_cast<double>(value) / 1'000'000'000.0);
        }
        if (value >= 1'000'000ull) {
            return std::format("{:.2f}M", static_cast<double>(value) / 1'000'000.0);
        }
        if (value >= 10'000ull) {
            return std::format("{:.1f}K", static_cast<double>(value) / 1'000.0);
        }
        return std::to_string(value);
    }

    std::string StatisticsView::FormatExactCount(uint64_t value) {
        std::string digits = std::to_string(value);
        std::string out;
        out.reserve(digits.size() + digits.size() / 3);
        const size_t len = digits.size();
        for (size_t i = 0; i < len; ++i) {
            if (i > 0 && ((len - i) % 3 == 0)) {
                out.push_back(',');
            }
            out.push_back(digits[i]);
        }
        return out;
    }

    std::string StatisticsView::FormatPercent(uint64_t part, uint64_t whole) {
        if (whole == 0 || part == 0) {
            return "0.0%";
        }
        if (part >= whole) {
            return "100.0%";
        }
        const double pct = (static_cast<double>(part) / static_cast<double>(whole)) * 100.0;
        if (pct >= 99.95) {
            return "99.9%";
        }
        if (pct < 0.05) {
            return "<0.1%";
        }
        return std::format("{:.1f}%", pct);
    }

    void StatisticsView::Draw(StatisticsViewModel& vm) {
        const StatisticsState& state = vm.GetState();

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));

        if (ImGui::Begin(SYN_ICON_TACHOMETER " Render Statistics")) {
            auto getCardState = [this](const char* name) -> bool& {
                std::string key(name);
                if (_cardStates.find(key) == _cardStates.end()) _cardStates[key] = true;
                return _cardStates[key];
            };

            constexpr const char* CardOverviewTitle = "Culling & Pipeline Overview";
            if (Syn::UI::BeginCard(CardOverviewTitle, SYN_ICON_CHART_BAR, getCardState(CardOverviewTitle))) {
                RenderOverviewCard(vm, state);
            }
            Syn::UI::EndCard();

            constexpr const char* CardPassesTitle = "Render Pass Statistics";
            if (Syn::UI::BeginCard(CardPassesTitle, SYN_ICON_MICROCHIP, getCardState(CardPassesTitle))) {
                RenderPassStatsCard(vm, state);
            }
            Syn::UI::EndCard();
        }
        ImGui::End();
        ImGui::PopStyleVar();
    }

    void StatisticsView::RenderOverviewCard(StatisticsViewModel& vm, const StatisticsState& state) {
        const float rowH = ImGui::GetFrameHeight();

        // 1. Top controls row: Domain ComboBox on the left, Pause / Copy / Settings on the right
        const bool showCopied = (ImGui::GetTime() < _copiedFeedbackUntil);
        const char* copyText  = showCopied ? (SYN_ICON_CHECK " Copied") : (SYN_ICON_COPY " Copy");
        const char* copyBtnId = showCopied ? (SYN_ICON_CHECK " Copied##StatsCopyCsv") : (SYN_ICON_COPY " Copy##StatsCopyCsv");

        const float pauseBtnW = rowH + 2.0f;
        const float copyBtnW  = ImGui::CalcTextSize(copyText).x + 20.0f;
        const float gearBtnW  = rowH + 2.0f;
        const float rightControlsW = pauseBtnW + 4.0f + copyBtnW + 4.0f + gearBtnW;
        const float availW = ImGui::GetContentRegionAvail().x;
        const float comboW = std::max(110.0f, availW - rightControlsW - 6.0f);

        static constexpr const char* kCategoryLabels[] = {
            SYN_ICON_LIST      " All Domains",
            SYN_ICON_GLOBE     " Main Scene",
            SYN_ICON_SUN       " Directional Shadows",
            SYN_ICON_LIGHTBULB " Point Shadows",
            SYN_ICON_SPOTLIGHT " Spot Shadows"
        };

        int currentCat = static_cast<int>(state.activeCategory);
        ImGui::PushItemWidth(comboW);
        if (ImGui::Combo("##StatsDomainCombo", &currentCat, kCategoryLabels, IM_ARRAYSIZE(kCategoryLabels))) {
            vm.Dispatch(StatisticsSetCategoryIntent{ static_cast<StatCategory>(currentCat) });
        }
        ImGui::PopItemWidth();

        ImGui::SameLine(0.0f, 6.0f);
        if (Syn::UI::IconButton(
                "##StatsPause",
                state.isPaused ? SYN_ICON_PLAY : SYN_ICON_PAUSE,
                state.isPaused ? "Resume statistics updates" : "Pause statistics updates",
                state.isPaused,
                ImVec2(pauseBtnW, rowH)))
        {
            vm.Dispatch(StatisticsTogglePauseIntent{ !state.isPaused });
        }

        ImGui::SameLine(0.0f, 4.0f);
        if (Syn::UI::BeveledButton(copyBtnId, ImVec2(copyBtnW, rowH), showCopied)) {
            const std::string csv = vm.GenerateCsvExport();
            ImGui::SetClipboardText(csv.c_str());
            _copiedFeedbackUntil = ImGui::GetTime() + 1.8;
        }
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Copy active domain culling & pass statistics (CSV)");
        }

        ImGui::SameLine(0.0f, 4.0f);
        if (Syn::UI::IconButton("##StatsSettings", SYN_ICON_COG, "Statistics Settings", false, ImVec2(gearBtnW, rowH))) {
            ImGui::OpenPopup("StatsSettingsPopup");
        }

        RenderSettingsPopup(vm, state);

        ImGui::Spacing();

        // 2. Culling Funnel Table (Chunks -> Models -> Meshes -> Meshlets -> Triangles)
        RenderCullingFunnelTable(state);

        ImGui::Spacing();

        // 3. Compact Scene Resources, Draw Commands, Lights & Forward+ Summary
        RenderResourceSummary(state);
    }

    void StatisticsView::RenderSettingsPopup(StatisticsViewModel& vm, const StatisticsState& state) {
        const auto& p = Syn::UI::GetTheme().palette;
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12.0f, 10.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 8.0f);
        ImGui::PushStyleColor(ImGuiCol_PopupBg, p.bgPopup);
        ImGui::PushStyleColor(ImGuiCol_Border, p.borderControl);

        if (ImGui::BeginPopup("StatsSettingsPopup")) {
            constexpr float kPopupW = 220.0f;
            ImGui::PushItemWidth(kPopupW);

            Syn::UI::DrawSectionHeader("UI Refresh Rate");
            const float intervals[] = { 0.0f, 0.1f, 0.25f, 0.5f, 1.0f, 2.0f };
            const char* labels[]    = { "Every Frame", "0.10 s", "0.25 s", "0.50 s", "1.00 s", "2.00 s" };
            int currentIdx = 2;
            for (int i = 0; i < IM_ARRAYSIZE(intervals); ++i) {
                if (std::abs(state.refreshIntervalSec - intervals[i]) < 0.02f) {
                    currentIdx = i;
                    break;
                }
            }
            if (ImGui::Combo("##StatsRefreshInterval", &currentIdx, labels, IM_ARRAYSIZE(labels))) {
                vm.Dispatch(StatisticsSetRefreshIntervalIntent{ intervals[currentIdx] });
            }

            ImGui::PopItemWidth();
            ImGui::EndPopup();
        }

        ImGui::PopStyleColor(2);
        ImGui::PopStyleVar(2);
    }

    void StatisticsView::RenderCullingFunnelTable(const StatisticsState& state) {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;
        const auto& cull = state.culling;

        ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(8.0f, 3.0f));
        ImGui::PushStyleColor(ImGuiCol_TableHeaderBg, p.bgInset);

        const ImGuiWindowFlags insetFlags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;
        if (Syn::UI::BeginInsetPanel("CullingFunnelContainer", ImVec2(0.0f, 0.0f), ImVec2(6.0f, 6.0f), insetFlags, true)) {
            const ImGuiTableFlags flags =
                ImGuiTableFlags_BordersInnerV |
                ImGuiTableFlags_PadOuterX |
                ImGuiTableFlags_NoSavedSettings;

            if (ImGui::BeginTable("CullingFunnelTable", 3, flags)) {
                ImGui::TableSetupColumn("Stage", ImGuiTableColumnFlags_WidthStretch, 1.0f);
                ImGui::TableSetupColumn("Visible / Total", ImGuiTableColumnFlags_WidthFixed, 134.0f);
                ImGui::TableSetupColumn("Culled", ImGuiTableColumnFlags_WidthFixed, 68.0f);

                ImGui::TableNextRow(ImGuiTableRowFlags_Headers);
                for (int i = 0; i < 3; ++i) {
                    ImGui::TableSetColumnIndex(i);
                    {
                        Syn::UI::ScopedFont headerFont(theme.fonts.semiBold);
                        ImGui::PushStyleColor(ImGuiCol_Text, p.textSecondary);
                        ImGui::TableHeader(ImGui::TableGetColumnName(i));
                        ImGui::PopStyleColor();
                    }
                }

                // Subtle etched divider under header
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                {
                    const ImVec2 p0 = ImGui::GetCursorScreenPos();
                    const float fullW = ImGui::GetWindowWidth() - 12.0f;
                    Syn::UI::DrawEtchedSeparator(ImGui::GetWindowDrawList(), p0.x - 4.0f, p0.x - 4.0f + fullW, p0.y + 1.0f);
                    ImGui::Dummy(ImVec2(0.0f, 4.0f));
                }

                auto beginFunnelRow = [&](const char* id, const char* label, const std::string& ratioText, const std::string& pctText, bool isActive) -> bool {
                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);

                    const ImVec2 cellMin = ImGui::GetCursorScreenPos();
                    const float cellW = std::max(1.0f, ImGui::GetContentRegionAvail().x);
                    const float h = kTreeRowHeight;
                    const ImVec2 cellMax(cellMin.x + cellW, cellMin.y + h);
                    ImDrawList* dl = ImGui::GetWindowDrawList();

                    ImGui::InvisibleButton(id, ImVec2(cellW, h));
                    const bool hovered = ImGui::IsItemHovered();
                    if (hovered) {
                        dl->AddRectFilled(cellMin, cellMax, Syn::UI::ToU32(p.bgSurfaceHover), 4.0f);
                        dl->AddRect(cellMin, cellMax, Syn::UI::ToU32(p.borderSubtle), 4.0f, 0, 1.0f);
                    }

                    const float vTextY = cellMin.y + (h - ImGui::GetTextLineHeight()) * 0.5f;
                    dl->AddText(
                        ImGui::GetFont(),
                        ImGui::GetFontSize(),
                        ImVec2(cellMin.x + 4.0f, vTextY),
                        Syn::UI::ToU32(isActive ? (hovered ? p.textPrimary : p.textSecondary) : p.textMuted),
                        label
                    );

                    const float vOffset = std::max(0.0f, (h - ImGui::GetTextLineHeight()) * 0.5f);
                    ImGui::TableSetColumnIndex(1);
                    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + vOffset);
                    {
                        Syn::UI::ScopedFont mono(theme.fonts.mono);
                        ImGui::TextColored(isActive ? p.textPrimary : p.textMuted, "%s", ratioText.c_str());
                    }

                    ImGui::TableSetColumnIndex(2);
                    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + vOffset);
                    {
                        Syn::UI::ScopedFont mono(theme.fonts.mono);
                        ImGui::TextColored(p.textMuted, "%s", pctText.c_str());
                    }

                    return hovered;
                };

                // Row 1: Chunks (Static / Morton)
                {
                    const std::string chunkLabel = std::format("Chunks ({})", SpatialAccelLabel(cull.spatialAcceleration, cull.mixedSpatialModes));
                    const std::string ratio = cull.activeChunks.active
                        ? std::format("{} / {}", FormatCompactCount(cull.activeChunks.visible), FormatCompactCount(cull.activeChunks.total))
                        : "Disabled";
                    const std::string pct = cull.activeChunks.active
                        ? FormatPercent(cull.activeChunks.culled, cull.activeChunks.total)
                        : "-";

                    if (beginFunnelRow("##FunnelChunks", chunkLabel.c_str(), ratio, pct, cull.activeChunks.active)) {
                        BeginStyledTooltip();
                        if (ImGui::BeginTooltip()) {
                            {
                                Syn::UI::ScopedFont titleFont(theme.fonts.semiBold);
                                ImGui::TextColored(p.textPrimary, "Spatial Chunk Culling");
                            }
                            ImGui::TextColored(p.textMuted, "Mode: %s  |  Device: %s",
                                SpatialAccelLabel(cull.spatialAcceleration, cull.mixedSpatialModes),
                                CullingDeviceLabel(cull.cullingDevice));
                            ImGui::Spacing();
                            ImGui::Separator();
                            ImGui::Spacing();

                            if (ImGui::BeginTable("##ChunkTipGrid", 2, ImGuiTableFlags_SizingFixedFit)) {
                                auto tipRow = [&](const char* k, const std::string& v) {
                                    ImGui::TableNextRow();
                                    ImGui::TableSetColumnIndex(0);
                                    ImGui::TextColored(p.textMuted, "%s  ", k);
                                    ImGui::TableSetColumnIndex(1);
                                    {
                                        Syn::UI::ScopedFont mono(theme.fonts.mono);
                                        ImGui::TextColored(p.textPrimary, "%s", v.c_str());
                                    }
                                };
                                tipRow("Static BVH Chunks", cull.staticChunks.active
                                    ? std::format("{} / {} ({} culled)", FormatExactCount(cull.staticChunks.visible), FormatExactCount(cull.staticChunks.total), FormatPercent(cull.staticChunks.culled, cull.staticChunks.total))
                                    : std::format("Inactive ({} in scene)", FormatExactCount(state.resources.staticChunkCount)));
                                tipRow("Morton BVH Chunks", cull.mortonChunks.active
                                    ? std::format("{} / {} ({} culled)", FormatExactCount(cull.mortonChunks.visible), FormatExactCount(cull.mortonChunks.total), FormatPercent(cull.mortonChunks.culled, cull.mortonChunks.total))
                                    : std::format("Inactive ({} in scene)", FormatExactCount(state.resources.mortonChunkCount)));
                                if (cull.activeChunks.active) {
                                    tipRow("Visible (Surviving)", std::format("{} ({})", FormatExactCount(cull.activeChunks.visible), FormatPercent(cull.activeChunks.visible, cull.activeChunks.total)));
                                    tipRow("Culled Total",        std::format("{} ({})", FormatExactCount(cull.activeChunks.culled), FormatPercent(cull.activeChunks.culled, cull.activeChunks.total)));
                                    if (cull.shaderCountersEnabled) {
                                        tipRow("Culled (Frustum)", std::format("{} ({})", FormatExactCount(cull.activeChunks.culledFrustum), FormatPercent(cull.activeChunks.culledFrustum, cull.activeChunks.total)));
                                        if (cull.cullingDevice == CullingDeviceType::GPU) {
                                            tipRow("Culled (Hi-Z Occl.)", std::format("{} ({})", FormatExactCount(cull.activeChunks.culledHiz), FormatPercent(cull.activeChunks.culledHiz, cull.activeChunks.total)));
                                        } else {
                                            tipRow("Culled (Hi-Z Occl.)", "N/A (CPU)");
                                        }
                                    }
                                }
                                ImGui::EndTable();
                            }
                            ImGui::EndTooltip();
                        }
                        EndStyledTooltip();
                    }
                }

                // Row 2: Models
                {
                    const std::string ratio = cull.models.active
                        ? std::format("{} / {}", FormatCompactCount(cull.models.visible), FormatCompactCount(cull.models.total))
                        : "0 / 0";
                    const std::string pct = cull.models.active
                        ? FormatPercent(cull.models.culled, cull.models.total)
                        : "-";

                    if (beginFunnelRow("##FunnelModels", "Models", ratio, pct, cull.models.active)) {
                        BeginStyledTooltip();
                        if (ImGui::BeginTooltip()) {
                            {
                                Syn::UI::ScopedFont titleFont(theme.fonts.semiBold);
                                ImGui::TextColored(p.textPrimary, "Model Culling");
                            }
                            ImGui::TextColored(p.textMuted, "Device: %s  |  %s",
                                CullingDeviceLabel(cull.cullingDevice),
                                (cull.cullingDevice == CullingDeviceType::GPU) ? "Fast-Path + Deferred" : "CPU Frustum + Skinned Bounds");
                            ImGui::Spacing();
                            ImGui::Separator();
                            ImGui::Spacing();
                            if (ImGui::BeginTable("##ModelTipGrid", 2, ImGuiTableFlags_SizingFixedFit)) {
                                auto tipRow = [&](const char* k, const std::string& v) {
                                    ImGui::TableNextRow();
                                    ImGui::TableSetColumnIndex(0);
                                    ImGui::TextColored(p.textMuted, "%s  ", k);
                                    ImGui::TableSetColumnIndex(1);
                                    {
                                        Syn::UI::ScopedFont mono(theme.fonts.mono);
                                        ImGui::TextColored(p.textPrimary, "%s", v.c_str());
                                    }
                                };
                                tipRow("Visible Models",  std::format("{} ({})", FormatExactCount(cull.models.visible), FormatPercent(cull.models.visible, cull.models.total)));
                                tipRow("Total in Domain", FormatExactCount(cull.models.total));
                                tipRow("Culled Total",    std::format("{} ({})", FormatExactCount(cull.models.culled), FormatPercent(cull.models.culled, cull.models.total)));
                                if (cull.shaderCountersEnabled) {
                                    tipRow("Culled (Frustum)", std::format("{} ({})", FormatExactCount(cull.models.culledFrustum), FormatPercent(cull.models.culledFrustum, cull.models.total)));
                                    if (cull.cullingDevice == CullingDeviceType::GPU) {
                                        tipRow("Culled (Hi-Z Occl.)", std::format("{} ({})", FormatExactCount(cull.models.culledHiz), FormatPercent(cull.models.culledHiz, cull.models.total)));
                                    } else {
                                        tipRow("Culled (Hi-Z Occl.)", "N/A (CPU)");
                                    }
                                    if (cull.models.culledSmall > 0) {
                                        tipRow("Culled (Sub-pixel)", std::format("{} ({})", FormatExactCount(cull.models.culledSmall), FormatPercent(cull.models.culledSmall, cull.models.total)));
                                    }
                                    const uint64_t directCulled = cull.models.culledFrustum + cull.models.culledHiz + cull.models.culledSmall;
                                    if (cull.models.culled > directCulled) {
                                        const uint64_t parentCulled = cull.models.culled - directCulled;
                                        tipRow("Culled (Parent/Skip)", std::format("{} ({})", FormatExactCount(parentCulled), FormatPercent(parentCulled, cull.models.total)));
                                    }
                                }
                                tipRow("Unique Assets",  FormatExactCount(state.resources.uniqueModels));
                                ImGui::EndTable();
                            }
                            ImGui::EndTooltip();
                        }
                        EndStyledTooltip();
                    }
                }

                // Row 3: Meshes
                {
                    const std::string ratio = cull.meshes.active
                        ? std::format("{} / {}", FormatCompactCount(cull.meshes.visible), FormatCompactCount(cull.meshes.total))
                        : "0 / 0";
                    const std::string pct = cull.meshes.active
                        ? FormatPercent(cull.meshes.culled, cull.meshes.total)
                        : "-";

                    if (beginFunnelRow("##FunnelMeshes", "Meshes", ratio, pct, cull.meshes.active)) {
                        BeginStyledTooltip();
                        if (ImGui::BeginTooltip()) {
                            {
                                Syn::UI::ScopedFont titleFont(theme.fonts.semiBold);
                                ImGui::TextColored(p.textPrimary, "Submesh Instance Culling");
                            }
                            ImGui::TextColored(p.textMuted, "Surviving indirect draw instances");
                            ImGui::Spacing();
                            ImGui::Separator();
                            ImGui::Spacing();
                            if (ImGui::BeginTable("##MeshTipGrid", 2, ImGuiTableFlags_SizingFixedFit)) {
                                auto tipRow = [&](const char* k, const std::string& v) {
                                    ImGui::TableNextRow();
                                    ImGui::TableSetColumnIndex(0);
                                    ImGui::TextColored(p.textMuted, "%s  ", k);
                                    ImGui::TableSetColumnIndex(1);
                                    {
                                        Syn::UI::ScopedFont mono(theme.fonts.mono);
                                        ImGui::TextColored(p.textPrimary, "%s", v.c_str());
                                    }
                                };
                                tipRow("Visible Meshes",    std::format("{} ({})", FormatExactCount(cull.meshes.visible), FormatPercent(cull.meshes.visible, cull.meshes.total)));
                                tipRow("Total Instances",   FormatExactCount(cull.meshes.total));
                                tipRow("Culled Total",      std::format("{} ({})", FormatExactCount(cull.meshes.culled), FormatPercent(cull.meshes.culled, cull.meshes.total)));
                                if (cull.shaderCountersEnabled) {
                                    tipRow("Culled (Frustum)", std::format("{} ({})", FormatExactCount(cull.meshes.culledFrustum), FormatPercent(cull.meshes.culledFrustum, cull.meshes.total)));
                                    if (cull.cullingDevice == CullingDeviceType::GPU) {
                                        tipRow("Culled (Hi-Z Occl.)", std::format("{} ({})", FormatExactCount(cull.meshes.culledHiz), FormatPercent(cull.meshes.culledHiz, cull.meshes.total)));
                                    } else {
                                        tipRow("Culled (Hi-Z Occl.)", "N/A (CPU)");
                                    }
                                    if (cull.meshes.culledSmall > 0) {
                                        tipRow("Culled (Sub-pixel)", std::format("{} ({})", FormatExactCount(cull.meshes.culledSmall), FormatPercent(cull.meshes.culledSmall, cull.meshes.total)));
                                    }
                                    const uint64_t directCulled = cull.meshes.culledFrustum + cull.meshes.culledHiz + cull.meshes.culledSmall;
                                    if (cull.meshes.culled > directCulled) {
                                        const uint64_t parentCulled = cull.meshes.culled - directCulled;
                                        tipRow("Culled (Parent/Skip)", std::format("{} ({})", FormatExactCount(parentCulled), FormatPercent(parentCulled, cull.meshes.total)));
                                    }
                                }
                                tipRow("Unique Submeshes",  FormatExactCount(state.resources.uniqueMeshes));
                                tipRow("Draw Commands",     std::format("{} ({} Trad / {} Meshlet)",
                                    FormatExactCount(state.resources.totalDrawCommands),
                                    FormatExactCount(state.resources.traditionalDrawCommands),
                                    FormatExactCount(state.resources.meshletDrawCommands)));
                                ImGui::EndTable();
                            }
                            ImGui::EndTooltip();
                        }
                        EndStyledTooltip();
                    }
                }

                // Row 4: Meshlets (Task Shader Atomic Counter)
                {
                    const auto& ml = cull.meshlets;
                    const bool active = cull.shaderCountersEnabled && ml.active;
                    const std::string ratio = !cull.shaderCountersEnabled
                        ? "Dist (Off)"
                        : (ml.active
                            ? std::format("{} / {}", FormatCompactCount(ml.visible), FormatCompactCount(ml.total))
                            : "0 / 0");
                    const std::string pct = active
                        ? FormatPercent(ml.culled, ml.total)
                        : "-";

                    if (beginFunnelRow("##FunnelMeshlets", "Meshlets", ratio, pct, active)) {
                        BeginStyledTooltip();
                        if (ImGui::BeginTooltip()) {
                            {
                                Syn::UI::ScopedFont titleFont(theme.fonts.semiBold);
                                ImGui::TextColored(p.textPrimary, "Task Shader Meshlet Culling");
                            }
                            ImGui::TextColored(p.textMuted, cull.shaderCountersEnabled
                                ? "Measured via lightweight task-shader counters"
                                : "Disabled in SYN_DIST builds");
                            ImGui::Spacing();
                            ImGui::Separator();
                            ImGui::Spacing();

                            if (ImGui::BeginTable("##MeshletTipGrid", 2, ImGuiTableFlags_SizingFixedFit)) {
                                auto tipRow = [&](const char* k, const std::string& v) {
                                    ImGui::TableNextRow();
                                    ImGui::TableSetColumnIndex(0);
                                    ImGui::TextColored(p.textMuted, "%s  ", k);
                                    ImGui::TableSetColumnIndex(1);
                                    {
                                        Syn::UI::ScopedFont mono(theme.fonts.mono);
                                        ImGui::TextColored(p.textPrimary, "%s", v.c_str());
                                    }
                                };
                                tipRow("Scene LOD0 Meshlets", FormatExactCount(state.resources.totalMeshletInstances));
                                tipRow("Task Tested",         FormatExactCount(ml.total));
                                tipRow("Emitted (Surviving)", std::format("{} ({})", FormatExactCount(ml.visible), FormatPercent(ml.visible, ml.total)));
                                tipRow("Culled (Backface)",   std::format("{} ({})", FormatExactCount(ml.culledCone), FormatPercent(ml.culledCone, ml.total)));
                                tipRow("Culled (Frustum)",    std::format("{} ({})", FormatExactCount(ml.culledFrustum), FormatPercent(ml.culledFrustum, ml.total)));
                                tipRow("Culled (Hi-Z Occl.)", std::format("{} ({})", FormatExactCount(ml.culledHiz), FormatPercent(ml.culledHiz, ml.total)));
                                ImGui::EndTable();
                            }
                            ImGui::EndTooltip();
                        }
                        EndStyledTooltip();
                    }
                }

                // Row 5: Triangles (Clipper In -> Rasterized Visible)
                {
                    const uint64_t clipIn  = state.totalClippingInvocations;
                    const uint64_t clipOut = state.totalClippingPrimitives;
                    const bool active = (clipIn > 0 || clipOut > 0);
                    const std::string ratio = std::format("{} / {}", FormatCompactCount(clipOut), FormatCompactCount(clipIn));

                    std::string pct = "-";
                    if (clipIn > 0) {
                        const int64_t diff = static_cast<int64_t>(clipIn) - static_cast<int64_t>(clipOut);
                        if (diff >= 0) {
                            pct = FormatPercent(static_cast<uint64_t>(diff), clipIn);
                        } else {
                            const double addPct = (static_cast<double>(-diff) / static_cast<double>(clipIn)) * 100.0;
                            pct = (addPct < 0.05) ? "+<0.1%" : std::format("+{:.1f}%", addPct);
                        }
                    }

                    if (beginFunnelRow("##FunnelTriangles", "Triangles", ratio, pct, active)) {
                        DrawPassStatsTooltip(
                            "Hardware Pipeline & Clipping",
                            "Aggregated across active domain passes",
                            state.totalInputVertices,
                            state.totalInputPrimitives,
                            state.totalVSInvocations,
                            state.totalFSInvocations,
                            clipIn,
                            clipOut,
                            clipOut
                        );
                    }
                }

                ImGui::EndTable();
            }
        }
        Syn::UI::EndInsetPanel();

        ImGui::PopStyleColor();
        ImGui::PopStyleVar();
    }

    void StatisticsView::RenderResourceSummary(const StatisticsState& state) {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;
        const auto& res = state.resources;
        const auto& lights = state.lights;
        const auto& fp = state.forwardPlus;
        const bool countersEnabled = state.culling.shaderCountersEnabled;

        // Uses the exact same Syn::UI::BeginPropertyGrid, font sizing, row height, padding,
        // and continuous tree-branch indents as Graphics & Environment (SettingsView).
        if (Syn::UI::BeginPropertyGrid("StatsResourcePropertyGrid")) {
            auto addValueRow = [&](const char* label, const std::string& value, int indentLevel = 0, const std::string& tooltip = {}, bool muted = false) {
                Syn::UI::BeginProperty(label, indentLevel);
                ImGui::AlignTextToFramePadding();
                {
                    Syn::UI::ScopedFont mono(theme.fonts.mono);
                    ImGui::TextColored(muted ? p.textMuted : p.textPrimary, "%s", value.c_str());
                }
                if (!tooltip.empty() && ImGui::IsItemHovered()) {
                    BeginStyledTooltip();
                    if (ImGui::BeginTooltip()) {
                        ImGui::TextColored(p.textPrimary, "%s", tooltip.c_str());
                        ImGui::EndTooltip();
                    }
                    EndStyledTooltip();
                }
            };

            // 1. Scene Geometry & Indirect Draw Commands
            Syn::UI::PropertySectionHeader("Scene & Draw Commands");
            addValueRow("Unique Models", FormatExactCount(res.uniqueModels), 0,
                "Distinct model assets currently referenced by active entities");
            addValueRow("Unique Meshes", FormatExactCount(res.uniqueMeshes), 0,
                "Distinct submeshes across all unique scene models");
            addValueRow("Max Triangles", FormatCompactCount(res.maxPossibleTriangles), 0,
                std::format("Unpadded LOD0 triangle budget for this domain: {}", FormatExactCount(res.maxPossibleTriangles)));
            addValueRow("Max Vertices", FormatCompactCount(res.maxPossibleVertices), 0,
                std::format("Unpadded LOD0 vertex budget for this domain: {}", FormatExactCount(res.maxPossibleVertices)));

            addValueRow("Draw Commands", FormatExactCount(res.totalDrawCommands), 0,
                "Total indirect draw descriptors allocated for the scene");
            addValueRow("Traditional", FormatExactCount(res.traditionalDrawCommands), 1,
                "Traditional vertex/index indirect draw commands");
            addValueRow("Mesh Shader", FormatExactCount(res.meshletDrawCommands), 1,
                "Task/Mesh shader indirect draw commands");

            // 2. Lights, Shadows & Forward+ Clusters
            Syn::UI::PropertySeparator();
            Syn::UI::PropertySectionHeader("Lighting & Clustering");
            addValueRow("Lights (Vis / Tot)",
                std::format("{} / {}", FormatExactCount(lights.visibleLights), FormatExactCount(lights.totalLights)),
                0,
                std::format("Visible lights: {}  |  Total lights in domain: {}", FormatExactCount(lights.visibleLights), FormatExactCount(lights.totalLights)));
            addValueRow("Shadow-Casting", FormatExactCount(lights.shadowCastingLights), 1,
                "Visible lights actively rendering shadow maps this frame");
            addValueRow("Shadow Views", FormatExactCount(lights.activeShadowViews), 1,
                "Active shadow projections (cascades / spot frustums / cubemap faces)");

            if ((state.activeCategory == StatCategory::All || state.activeCategory == StatCategory::Scene) && fp.pipelineActive && fp.opaqueMaxClusters > 0) {
                const uint64_t totalClusters = static_cast<uint64_t>(fp.opaqueEnabled ? fp.opaqueActiveClusters : 0u)
                    + static_cast<uint64_t>((fp.separatedTransparent && fp.transparentEnabled) ? fp.transparentActiveClusters : 0u);
                addValueRow("Forward+ Clusters", FormatExactCount(totalClusters), 0,
                    "Total active screen-space depth clusters processed by light culling");

                if (fp.opaqueEnabled) {
                    addValueRow("Opaque",
                        std::format("{} / {} ({})",
                            FormatCompactCount(fp.opaqueActiveClusters),
                            FormatCompactCount(fp.opaqueMaxClusters),
                            FormatPercent(fp.opaqueActiveClusters, fp.opaqueMaxClusters)),
                        1,
                        std::format("Active opaque clusters: {} / {}", FormatExactCount(fp.opaqueActiveClusters), FormatExactCount(fp.opaqueMaxClusters)));
                } else {
                    addValueRow("Opaque", "Off", 1, "Opaque Forward+ light culling disabled in Settings", true);
                }

                if (!fp.separatedTransparent) {
                    addValueRow("Transparent", "Shared", 1, "Current Forward+ technique shares opaque cluster list for transparents", true);
                } else if (fp.transparentEnabled) {
                    addValueRow("Transparent",
                        std::format("{} / {} ({})",
                            FormatCompactCount(fp.transparentActiveClusters),
                            FormatCompactCount(fp.transparentMaxClusters),
                            FormatPercent(fp.transparentActiveClusters, fp.transparentMaxClusters)),
                        1,
                        std::format("Active transparent clusters: {} / {}", FormatExactCount(fp.transparentActiveClusters), FormatExactCount(fp.transparentMaxClusters)));
                } else {
                    addValueRow("Transparent", "Off", 1, "Transparent Forward+ light culling disabled in Settings", true);
                }
            }

            // 3. Shader Invocations (Vertex, Fragment, Task, Mesh)
            Syn::UI::PropertySeparator();
            Syn::UI::PropertySectionHeader("Shader Invocations");
            addValueRow("Vertex Shader", FormatCompactCount(state.totalVSInvocations), 1,
                std::format("Hardware VS invocations: {}", FormatExactCount(state.totalVSInvocations)));
            addValueRow("Fragment Shader", FormatCompactCount(state.totalFSInvocations), 1,
                std::format("Hardware FS invocations: {}", FormatExactCount(state.totalFSInvocations)));

            if (countersEnabled) {
                addValueRow("Task Shader", FormatCompactCount(state.totalTaskInvocations), 1,
                    std::format("{} invocations ({} workgroups x 32 threads)",
                        FormatExactCount(state.totalTaskInvocations),
                        FormatExactCount(state.totalTaskWorkgroups)));
                addValueRow("Mesh Shader", FormatCompactCount(state.totalMeshInvocations), 1,
                    std::format("{} invocations ({} surviving meshlets x 32 threads)",
                        FormatExactCount(state.totalMeshInvocations),
                        FormatExactCount(state.totalMeshWorkgroups)));
            } else {
                addValueRow("Task Shader", "Dist (Off)", 1, "Task shader counters stripped in SYN_DIST builds", true);
                addValueRow("Mesh Shader", "Dist (Off)", 1, "Mesh shader counters stripped in SYN_DIST builds", true);
            }

            Syn::UI::EndPropertyGrid();
        }
    }

    void StatisticsView::RenderPassStatsCard(StatisticsViewModel& vm, const StatisticsState& state) {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;

        // 1. Filter toolbar (Expand All / Collapse All / Search) — identical to BenchmarkView
        TreeExpandCommand expandCmd = TreeExpandCommand::None;
        const float barH = ImGui::GetFrameHeight();

        ImGui::BeginChild("##StatsFilterBar", ImVec2(0.0f, barH), false, ImGuiWindowFlags_NoScrollbar);
        if (Syn::UI::IconButton("##StatsExpandAll", SYN_ICON_EXPAND_ALL, "Expand All Groups")) {
            expandCmd = TreeExpandCommand::ExpandAll;
        }
        ImGui::SameLine(0.0f, 3.0f);
        if (Syn::UI::IconButton("##StatsCollapseAll", SYN_ICON_COLLAPSE_ALL, "Collapse All Groups")) {
            expandCmd = TreeExpandCommand::CollapseAll;
        }
        ImGui::SameLine(0.0f, 5.0f);

        char searchBuffer[256] = {};
        const size_t copyLen = std::min(state.searchQuery.size(), sizeof(searchBuffer) - 1);
        std::copy_n(state.searchQuery.data(), copyLen, searchBuffer);
        searchBuffer[copyLen] = '\0';

        if (Syn::UI::SearchInput("##StatsSearch", "Filter passes...", searchBuffer, IM_ARRAYSIZE(searchBuffer))) {
            vm.Dispatch(StatisticsSetSearchQueryIntent{ std::string(searchBuffer) });
        }
        ImGui::EndChild();
        ImGui::Spacing();

        // 2. Auto-resizing inset table (no inner scrollbar, no row striping, clickable sortable headers)
        ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(8.0f, 2.0f));
        ImGui::PushStyleColor(ImGuiCol_TableHeaderBg, p.bgInset);

        const ImGuiWindowFlags insetFlags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;
        if (Syn::UI::BeginInsetPanel("StatsTableContainer", ImVec2(0.0f, 0.0f), ImVec2(6.0f, 6.0f), insetFlags, true)) {
            if (state.groupedGpuStats.empty()) {
                ImGui::SetCursorPos(ImVec2(10.0f, 10.0f));
                ImGui::TextDisabled("No render passes match the current domain or filter.");
                ImGui::Dummy(ImVec2(0.0f, 8.0f));
            } else {
                const ImGuiTableFlags flags =
                    ImGuiTableFlags_BordersInnerV |
                    ImGuiTableFlags_PadOuterX |
                    ImGuiTableFlags_Resizable |
                    ImGuiTableFlags_Sortable |
                    ImGuiTableFlags_SortTristate |
                    ImGuiTableFlags_NoSavedSettings;

                if (ImGui::BeginTable("GpuStatsTable", 3, flags)) {
                    ImGui::TableSetupColumn("Pass", ImGuiTableColumnFlags_WidthStretch, 1.0f, 0);
                    ImGui::TableSetupColumn("Tris", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_PreferSortDescending, 86.0f, 1);
                    ImGui::TableSetupColumn("Share (%)", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_PreferSortDescending, 80.0f, 2);

                    if (ImGuiTableSortSpecs* sortSpecs = ImGui::TableGetSortSpecs()) {
                        if (sortSpecs->SpecsDirty) {
                            sortSpecs->SpecsDirty = false;
                            if (sortSpecs->SpecsCount == 0) {
                                vm.Dispatch(StatisticsSetSortModeIntent{ StatSortMode::ExecutionOrder });
                            } else {
                                const ImGuiTableColumnSortSpecs& spec = sortSpecs->Specs[0];
                                const bool ascending = (spec.SortDirection == ImGuiSortDirection_Ascending);
                                if (spec.ColumnUserID == 0) {
                                    vm.Dispatch(StatisticsSetSortModeIntent{ ascending ? StatSortMode::NameAsc : StatSortMode::NameDesc });
                                } else {
                                    vm.Dispatch(StatisticsSetSortModeIntent{ ascending ? StatSortMode::TrianglesAsc : StatSortMode::TrianglesDesc });
                                }
                            }
                        }
                    }

                    ImGui::TableNextRow(ImGuiTableRowFlags_Headers);
                    for (int i = 0; i < 3; ++i) {
                        ImGui::TableSetColumnIndex(i);
                        {
                            Syn::UI::ScopedFont headerFont(theme.fonts.semiBold);
                            ImGui::PushStyleColor(ImGuiCol_Text, p.textSecondary);
                            ImGui::TableHeader(ImGui::TableGetColumnName(i));
                            ImGui::PopStyleColor();
                        }
                    }

                    // Subtle etched divider separating table headers from rows
                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);
                    {
                        const ImVec2 p0 = ImGui::GetCursorScreenPos();
                        const float fullW = ImGui::GetWindowWidth() - 12.0f;
                        Syn::UI::DrawEtchedSeparator(ImGui::GetWindowDrawList(), p0.x - 4.0f, p0.x - 4.0f + fullW, p0.y + 1.0f);
                        ImGui::Dummy(ImVec2(0.0f, 4.0f));
                    }

                    for (const auto& group : state.groupedGpuStats) {
                        RenderGroupRow(group, state.totalClippingPrimitives, expandCmd);
                    }

                    ImGui::EndTable();
                }
            }
        }
        Syn::UI::EndInsetPanel();

        ImGui::PopStyleColor();
        ImGui::PopStyleVar();
    }

    bool StatisticsView::DrawHierarchyTreeCell(
        const char* id,
        const char* label,
        int depth,
        bool hasChildren,
        bool& isExpanded,
        bool isLastSibling,
        bool isBold)
    {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;

        const ImVec2 cellMin = ImGui::GetCursorScreenPos();
        const float cellW = std::max(1.0f, ImGui::GetContentRegionAvail().x);
        const float h = kTreeRowHeight;
        const ImVec2 cellMax(cellMin.x + cellW, cellMin.y + h);

        ImDrawList* dl = ImGui::GetWindowDrawList();

        ImGui::InvisibleButton(id, ImVec2(cellW, h));
        const bool hovered = ImGui::IsItemHovered();
        const bool clicked = ImGui::IsItemClicked(ImGuiMouseButton_Left);
        if (clicked && hasChildren) {
            isExpanded = !isExpanded;
        }

        if (hovered) {
            dl->AddRectFilled(cellMin, cellMax, Syn::UI::ToU32(p.bgSurfaceHover), 5.0f);
            dl->AddRect(cellMin, cellMax, Syn::UI::ToU32(p.borderSubtle), 5.0f, 0, 1.0f);
        }

        if (depth > 0) {
            const float cellPadY = ImGui::GetStyle().CellPadding.y;
            const float topY = cellMin.y - cellPadY;
            const float botY = cellMax.y + cellPadY;
            const float cy = cellMin.y + h * 0.5f;
            const ImU32 guideCol = Syn::UI::WithAlphaU32(p.textMuted, 0.42f);

            const float bx = cellMin.x + kTreeLeftPad + static_cast<float>(depth - 1) * kTreeIndentStep + kTreeChevronW * 0.5f;
            const float branchW = hasChildren ? 8.0f : (kTreeIndentStep - 2.0f);
            Syn::UI::DrawTreeBranchLine(dl, bx, topY, botY, cy, branchW, guideCol, !isLastSibling, 3.0f);
        }

        const float chevronX = cellMin.x + kTreeLeftPad + static_cast<float>(depth) * kTreeIndentStep;
        if (hasChildren) {
            const float cx = std::floor(chevronX + kTreeChevronW * 0.5f) + 0.5f;
            const float cy = std::floor(cellMin.y + h * 0.5f) + 0.5f;
            const ImU32 chevCol = Syn::UI::ToU32(hovered ? p.textPrimary : p.textMuted);

            if (isExpanded) {
                const ImVec2 pts[3] = {
                    ImVec2(cx - 3.5f, cy - 1.5f),
                    ImVec2(cx,        cy + 2.2f),
                    ImVec2(cx + 3.5f, cy - 1.5f)
                };
                dl->AddPolyline(pts, 3, chevCol, ImDrawFlags_None, 1.5f);
            } else {
                const ImVec2 pts[3] = {
                    ImVec2(cx - 1.5f, cy - 3.5f),
                    ImVec2(cx + 2.2f, cy),
                    ImVec2(cx - 1.5f, cy + 3.5f)
                };
                dl->AddPolyline(pts, 3, chevCol, ImDrawFlags_None, 1.5f);
            }
        }

        const float textX = chevronX + (hasChildren ? (kTreeChevronW + 4.0f) : 8.0f);
        if (cellMax.x > textX + 4.0f) {
            dl->PushClipRect(ImVec2(textX, cellMin.y), ImVec2(cellMax.x - 4.0f, cellMax.y), true);
            {
                Syn::UI::ScopedFont font(isBold ? theme.fonts.semiBold : theme.fonts.regular);
                const ImVec2 ts = ImGui::CalcTextSize(label);
                const ImVec4 textCol = isBold ? p.textPrimary : (hovered ? p.textPrimary : p.textSecondary);
                dl->AddText(
                    ImGui::GetFont(),
                    ImGui::GetFontSize(),
                    ImVec2(textX, cellMin.y + (h - ts.y) * 0.5f),
                    Syn::UI::ToU32(textCol),
                    label
                );
            }
            dl->PopClipRect();
        }

        return hovered;
    }

    void StatisticsView::DrawPassStatsTooltip(
        const char* title,
        const char* subtitle,
        uint64_t iaVertices,
        uint64_t iaPrimitives,
        uint64_t vsInvocations,
        uint64_t fsInvocations,
        uint64_t clipIn,
        uint64_t clipOut,
        uint64_t domainTotalTriangles,
        size_t passCount)
    {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;

        BeginStyledTooltip();
        if (ImGui::BeginTooltip()) {
            {
                Syn::UI::ScopedFont titleFont(theme.fonts.semiBold);
                ImGui::TextColored(p.textPrimary, "%s", title ? title : "");
            }
            if (subtitle && subtitle[0] != '\0') {
                ImGui::TextColored(p.textMuted, "%s", subtitle);
            }

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            if (ImGui::BeginTable("##PassStatsTooltipGrid", 2, ImGuiTableFlags_SizingFixedFit)) {
                auto addRow = [&](const char* k, const std::string& v) {
                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);
                    ImGui::TextColored(p.textMuted, "%s  ", k);
                    ImGui::TableSetColumnIndex(1);
                    {
                        Syn::UI::ScopedFont mono(theme.fonts.mono);
                        ImGui::TextColored(p.textPrimary, "%s", v.c_str());
                    }
                };

                addRow("Final Visible Triangles", FormatExactCount(clipOut));
                addRow("Clipper Input Prims",     FormatExactCount(clipIn));

                const int64_t diff = static_cast<int64_t>(clipIn) - static_cast<int64_t>(clipOut);
                if (clipIn > 0) {
                    std::string diffStr;
                    if (diff >= 0) {
                        diffStr = std::format("{} culled ({})", FormatExactCount(static_cast<uint64_t>(diff)), FormatPercent(static_cast<uint64_t>(diff), clipIn));
                    } else {
                        const double addPct = (static_cast<double>(-diff) / static_cast<double>(clipIn)) * 100.0;
                        const std::string addPctStr = (addPct < 0.05) ? "<0.1%" : std::format("{:.1f}%", addPct);
                        diffStr = std::format("+{} added via clip ({})", FormatExactCount(static_cast<uint64_t>(-diff)), addPctStr);
                    }
                    addRow("Clipper Delta", diffStr);
                } else {
                    addRow("Clipper Delta", "0");
                }

                addRow("IA Primitives",           FormatExactCount(iaPrimitives));
                addRow("IA Vertices",             FormatExactCount(iaVertices));
                addRow("Vertex Shader Invoc.",    FormatExactCount(vsInvocations));
                addRow("Fragment Shader Invoc.",  FormatExactCount(fsInvocations));

                ImGui::EndTable();
            }

            ImGui::Spacing();
            const std::string shareStr = FormatPercent(clipOut, domainTotalTriangles);
            if (passCount > 0) {
                ImGui::TextColored(p.textMuted, "Domain Share: %s  |  %zu passes", shareStr.c_str(), passCount);
            } else {
                ImGui::TextColored(p.textMuted, "Domain Share: %s", shareStr.c_str());
            }

            ImGui::EndTooltip();
        }
        EndStyledTooltip();
    }

    void StatisticsView::RenderGroupRow(const UiStatGroup& group, uint64_t totalDomainTriangles, TreeExpandCommand expandCmd) {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;

        auto renderMetricCells = [&](uint64_t tris, bool isPrimary) {
            const std::string shareStr = FormatPercent(tris, totalDomainTriangles);
            const float vOffset = std::max(0.0f, (kTreeRowHeight - ImGui::GetTextLineHeight()) * 0.5f);

            ImGui::TableNextColumn();
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() + vOffset);
            {
                Syn::UI::ScopedFont mono(theme.fonts.mono);
                ImGui::TextColored(isPrimary ? p.textPrimary : p.textSecondary, "%s", FormatCompactCount(tris).c_str());
            }

            ImGui::TableNextColumn();
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() + vOffset);
            {
                Syn::UI::ScopedFont mono(theme.fonts.mono);
                ImGui::TextColored(p.textMuted, "%s", shareStr.c_str());
            }
        };

        const std::string groupKey = "G:" + group.name;
        if (_expandedNodes.find(groupKey) == _expandedNodes.end()) _expandedNodes[groupKey] = true;
        if (expandCmd == TreeExpandCommand::ExpandAll) _expandedNodes[groupKey] = true;
        else if (expandCmd == TreeExpandCommand::CollapseAll) _expandedNodes[groupKey] = false;
        bool& groupExpanded = _expandedNodes[groupKey];

        ImGui::PushID(group.name.c_str());
        ImGui::TableNextRow();
        ImGui::TableNextColumn();

        const bool groupHovered = DrawHierarchyTreeCell(
            "##StatGroupRow",
            group.name.c_str(),
            0,
            !group.passes.empty(),
            groupExpanded,
            true,
            true
        );
        if (groupHovered) {
            DrawPassStatsTooltip(
                group.name.c_str(),
                "Pass Group Summary",
                group.inputAssemblyVertices,
                group.inputAssemblyPrimitives,
                group.vertexShaderInvocations,
                group.fragmentShaderInvocations,
                group.clippingInvocations,
                group.clippingPrimitives,
                totalDomainTriangles,
                group.passes.size()
            );
        }

        renderMetricCells(group.clippingPrimitives, true);

        if (groupExpanded && !group.passes.empty()) {
            for (size_t i = 0; i < group.passes.size(); ++i) {
                const auto& pass = group.passes[i];
                const bool isLast = (i + 1 == group.passes.size());

                ImGui::PushID(static_cast<int>(i));
                ImGui::TableNextRow();
                ImGui::TableNextColumn();

                bool leafExpanded = false;
                const bool passHovered = DrawHierarchyTreeCell(
                    "##StatPassRow",
                    pass.passName.c_str(),
                    1,
                    false,
                    leafExpanded,
                    isLast,
                    false
                );
                if (passHovered) {
                    DrawPassStatsTooltip(
                        pass.passName.c_str(),
                        group.name.c_str(),
                        pass.inputAssemblyVertices,
                        pass.inputAssemblyPrimitives,
                        pass.vertexShaderInvocations,
                        pass.fragmentShaderInvocations,
                        pass.clippingInvocations,
                        pass.clippingPrimitives,
                        totalDomainTriangles
                    );
                }

                renderMetricCells(pass.clippingPrimitives, false);
                ImGui::PopID();
            }
        }

        ImGui::PopID();
    }
}
