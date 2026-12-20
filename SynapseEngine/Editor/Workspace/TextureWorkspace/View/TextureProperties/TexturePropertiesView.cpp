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

#include "TexturePropertiesView.h"
#include "Editor/Manager/EditorIcons.h"
#include "Editor/Style/EditorTheme.h"
#include "Editor/Style/DrawPrimitives.h"
#include "Editor/Widgets/Controls.h"
#include "Editor/Widgets/PropertyGrid.h"
#include "Editor/Widgets/SurfaceWidgets.h"

#include <imgui.h>
#include <algorithm>
#include <cctype>
#include <format>
#include <numeric>

namespace Syn {
    namespace {
        std::string ToLowerStr(std::string_view input) {
            std::string out(input);
            std::transform(out.begin(), out.end(), out.begin(),
                [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return out;
        }

        std::string FormatByteSize(uint64_t bytes) {
            if (bytes == 0) return "0 B";
            constexpr double kKB = 1024.0;
            constexpr double kMB = kKB * 1024.0;
            constexpr double kGB = kMB * 1024.0;
            if (bytes >= static_cast<uint64_t>(kGB)) return std::format("{:.2f} GB", static_cast<double>(bytes) / kGB);
            if (bytes >= static_cast<uint64_t>(kMB)) return std::format("{:.2f} MB", static_cast<double>(bytes) / kMB);
            if (bytes >= static_cast<uint64_t>(kKB)) return std::format("{:.1f} KB", static_cast<double>(bytes) / kKB);
            return std::format("{} B", bytes);
        }

        std::string FormatTexelCount(uint64_t texels) {
            if (texels >= 1'000'000ULL) return std::format("{:.2f} M", static_cast<double>(texels) / 1'000'000.0);
            if (texels >= 1'000ULL)     return std::format("{:.1f} K", static_cast<double>(texels) / 1'000.0);
            return std::format("{}", texels);
        }

        std::string FormatAspectRatio(uint32_t w, uint32_t h) {
            if (w == 0 || h == 0) return {};
            const uint32_t g = std::gcd(w, h);
            return std::format("{}:{}", w / g, h / g);
        }

        void DrawCheckerboard(ImDrawList* dl, const ImVec2& min, const ImVec2& max, float cell = 8.0f) {
            const ImU32 cA = IM_COL32(34, 33, 31, 255);
            const ImU32 cB = IM_COL32(46, 44, 41, 255);
            dl->PushClipRect(min, max, true);
            for (float y = min.y; y < max.y; y += cell) {
                const int row = static_cast<int>((y - min.y) / cell);
                for (float x = min.x; x < max.x; x += cell) {
                    const int col = static_cast<int>((x - min.x) / cell);
                    dl->AddRectFilled(
                        ImVec2(x, y),
                        ImVec2(std::min(x + cell, max.x), std::min(y + cell, max.y)),
                        ((row + col) & 1) ? cA : cB
                    );
                }
            }
            dl->PopClipRect();
        }
    }

    void TexturePropertiesView::Draw(TexturePropertiesViewModel& vm) {
        const TexturePropertiesState& state = vm.GetState();

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));
        const ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;

        if (ImGui::Begin(SYN_ICON_INFO_CIRCLE " Texture Properties", nullptr, windowFlags)) {
            Syn::UI::CardExpandCommand expandCmd = Syn::UI::CardExpandCommand::None;
            RenderTopBar(expandCmd);

            if (!state.hasSelection) {
                const auto& p = Syn::UI::GetTheme().palette;
                const char* msg = "Select a texture to inspect its properties.";
                const ImVec2 textSize = ImGui::CalcTextSize(msg);
                const ImVec2 avail = ImGui::GetContentRegionAvail();
                ImGui::SetCursorPos(ImVec2(
                    std::max(12.0f, (avail.x - textSize.x) * 0.5f),
                    std::max(24.0f, (avail.y - textSize.y) * 0.35f)
                ));
                ImGui::TextColored(p.textMuted, "%s", msg);
                ImGui::End();
                ImGui::PopStyleVar();
                return;
            }

            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(4.0f, 4.0f));
            if (ImGui::BeginChild("##TexturePropsCardsScroll", ImVec2(0.0f, 0.0f), ImGuiChildFlags_AlwaysUseWindowPadding)) {
                Syn::UI::ScopedCardExpandCommand expandScope(expandCmd);

                RenderOverviewCard(state);
                RenderFormatCard(state);
                RenderMemoryCard(state);
            }
            ImGui::EndChild();
            ImGui::PopStyleVar();
        }

        ImGui::End();
        ImGui::PopStyleVar();
    }

    void TexturePropertiesView::RenderTopBar(UI::CardExpandCommand& outExpandCmd) {
        const float barH = ImGui::GetFrameHeight();
        const ImVec2 btnSize(barH + 2.0f, barH);

        ImGui::BeginChild("##TexturePropsTopBar", ImVec2(0.0f, barH), false,
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

        if (Syn::UI::IconButton("##ExpandAllTexProps", SYN_ICON_EXPAND_ALL, "Expand All", false, btnSize)) {
            outExpandCmd = Syn::UI::CardExpandCommand::ExpandAll;
        }
        ImGui::SameLine(0.0f, 3.0f);
        if (Syn::UI::IconButton("##CollapseAllTexProps", SYN_ICON_COLLAPSE_ALL, "Collapse All", false, btnSize)) {
            outExpandCmd = Syn::UI::CardExpandCommand::CollapseAll;
        }
        ImGui::SameLine(0.0f, 6.0f);
        Syn::UI::SearchInput("##SearchTexProps", "Search properties...", _searchBuffer, sizeof(_searchBuffer));

        ImGui::EndChild();
        ImGui::Spacing();
    }

    void TexturePropertiesView::RenderOverviewCard(const TexturePropertiesState& state) {
        const auto& m = state.metadata;
        const bool showName = MatchesFilter("Asset Name", m.name);
        const bool showId   = MatchesFilter("Texture ID", std::format("#{}", m.id));
        const bool showPath = !m.path.empty() && MatchesFilter("Source Path", m.path);
        const bool hasFilter = (_searchBuffer[0] != '\0');

        if (hasFilter && !showName && !showId && !showPath) return;

        auto& open = _cardStates.try_emplace("Overview", true).first->second;
        if (Syn::UI::BeginCard("Overview", SYN_ICON_IMAGE, open)) {
            const auto& theme = Syn::UI::GetTheme();
            const auto& p = theme.palette;

            if (!hasFilter) {
                // Centered aspect-preserving preview thumbnail with hover zoom tooltip
                constexpr float kBoxSize = 112.0f;
                const float availW = ImGui::GetContentRegionAvail().x;
                ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0f, (availW - kBoxSize) * 0.5f));
                const ImVec2 boxMin = ImGui::GetCursorScreenPos();
                const ImVec2 boxMax(boxMin.x + kBoxSize, boxMin.y + kBoxSize);
                ImDrawList* dl = ImGui::GetWindowDrawList();

                Syn::UI::DrawInsetWell(dl, boxMin, boxMax, Syn::UI::ToU32(p.bgInset), Syn::UI::ToU32(p.borderDark), 6.0f);
                DrawCheckerboard(dl, ImVec2(boxMin.x + 2.0f, boxMin.y + 2.0f), ImVec2(boxMax.x - 2.0f, boxMax.y - 2.0f));

                if (state.previewHandle != InvalidTextureHandle) {
                    const float innerMax = kBoxSize - 4.0f;
                    float drawW = innerMax;
                    float drawH = innerMax;
                    if (m.width > 0 && m.height > 0) {
                        const float aspect = static_cast<float>(m.width) / static_cast<float>(m.height);
                        if (aspect > 1.0f) drawH = innerMax / aspect;
                        else drawW = innerMax * aspect;
                    }
                    const ImVec2 imgMin(boxMin.x + (kBoxSize - drawW) * 0.5f, boxMin.y + (kBoxSize - drawH) * 0.5f);
                    const ImVec2 imgMax(imgMin.x + drawW, imgMin.y + drawH);
                    dl->AddImageRounded(state.previewHandle, imgMin, imgMax, ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f), IM_COL32_WHITE, 4.0f);
                }

                ImGui::InvisibleButton("##TexPropPreviewHover", ImVec2(kBoxSize, kBoxSize));
                if (ImGui::IsItemHovered() && state.previewHandle != InvalidTextureHandle) {
                    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));
                    ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 7.0f);
                    ImGui::PushStyleColor(ImGuiCol_PopupBg, p.bgPopup);
                    ImGui::PushStyleColor(ImGuiCol_Border, p.borderControl);
                    if (ImGui::BeginTooltip()) {
                        constexpr float kZoomMax = 240.0f;
                        float zw = kZoomMax;
                        float zh = kZoomMax;
                        if (m.width > 0 && m.height > 0) {
                            const float aspect = static_cast<float>(m.width) / static_cast<float>(m.height);
                            if (aspect > 1.0f) zh = kZoomMax / aspect;
                            else zw = kZoomMax * aspect;
                        }
                        ImGui::Image(state.previewHandle, ImVec2(zw, zh));
                        ImGui::Spacing();
                        {
                            Syn::UI::ScopedFont mono(theme.fonts.mono);
                            ImGui::TextColored(p.textSecondary, "%ux%u  %s", m.width, m.height, state.formatName.c_str());
                        }
                        ImGui::EndTooltip();
                    }
                    ImGui::PopStyleColor(2);
                    ImGui::PopStyleVar(2);
                }
                ImGui::Spacing();
            }

            if (Syn::UI::BeginPropertyGrid("##TexOverviewGrid")) {
                if (showName) DrawReadOnlyRow("Asset Name", m.name, false, m.name.c_str());
                if (showId)   DrawReadOnlyRow("Texture ID", std::format("#{}", m.id), true);
                if (showPath) {
                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);
                    ImGui::AlignTextToFramePadding();
                    ImGui::TextColored(p.textSecondary, "Source Path");

                    ImGui::TableSetColumnIndex(1);
                    const float btnW = ImGui::GetFrameHeight();
                    const float availW = std::max(40.0f, ImGui::GetContentRegionAvail().x - btnW - 4.0f);
                    const std::string shortPath = Syn::UI::EllipsizeText(m.path, availW);
                    ImGui::AlignTextToFramePadding();
                    {
                        Syn::UI::ScopedFont mono(theme.fonts.mono);
                        ImGui::TextColored(p.textMuted, "%s", shortPath.c_str());
                    }
                    if (ImGui::IsItemHovered()) {
                        ImGui::SetTooltip("%s", m.path.c_str());
                    }
                    ImGui::SameLine(0.0f, 4.0f);
                    if (Syn::UI::IconButton("##CopyTexPath", SYN_ICON_COPY, "Copy full path", false, ImVec2(btnW, btnW))) {
                        ImGui::SetClipboardText(m.path.c_str());
                    }
                }
                Syn::UI::EndPropertyGrid();
            }
        }
        Syn::UI::EndCard();
    }

    void TexturePropertiesView::RenderFormatCard(const TexturePropertiesState& state) {
        const auto& m = state.metadata;

        std::string dimsStr = std::format("{} x {}", m.width, m.height);
        if (m.depth > 1) dimsStr += std::format(" x {}", m.depth);
        if (const std::string aspect = FormatAspectRatio(m.width, m.height); !aspect.empty()) {
            dimsStr += std::format(" ({})", aspect);
        }

        const std::string mipsStr = std::format("{} {}", m.mipLevels, m.mipLevels == 1 ? "level" : "levels");
        const std::string layersStr = std::format("{}", m.arrayLayers);
        const std::string samplesStr = std::format("{}x", std::max(1u, m.samples));
        const std::string compStr = m.isCompressed ? "Block Compressed" : "Uncompressed";

        const bool showDims    = MatchesFilter("Dimensions", dimsStr);
        const bool showType    = MatchesFilter("Image Type", state.imageTypeName);
        const bool showFmt     = MatchesFilter("Pixel Format", state.formatName);
        const bool showSpace   = MatchesFilter("Color Space", state.colorSpace);
        const bool showComp    = MatchesFilter("Compression", compStr);
        const bool showMips    = MatchesFilter("Mip Levels", mipsStr);
        const bool showLayers  = MatchesFilter("Array Layers", layersStr);
        const bool showSamples = MatchesFilter("Samples", samplesStr);

        if (_searchBuffer[0] != '\0' &&
            !showDims && !showType && !showFmt && !showSpace && !showComp && !showMips && !showLayers && !showSamples) {
            return;
        }

        auto& open = _cardStates.try_emplace("Format & Resolution", true).first->second;
        if (Syn::UI::BeginCard("Format & Resolution", SYN_ICON_SLIDERS_H, open)) {
            if (Syn::UI::BeginPropertyGrid("##TexFormatGrid")) {
                if (showDims)    DrawReadOnlyRow("Dimensions", dimsStr, true);
                if (showType)    DrawReadOnlyRow("Image Type", state.imageTypeName, false);
                if (showFmt)     DrawReadOnlyRow("Pixel Format", state.formatName, true);
                if (showSpace)   DrawReadOnlyRow("Color Space", state.colorSpace, false);
                if (showComp)    DrawReadOnlyRow("Compression", compStr, false);
                if (showMips)    DrawReadOnlyRow("Mip Levels", mipsStr, true);
                if (showLayers)  DrawReadOnlyRow("Array Layers", layersStr, true);
                if (showSamples) DrawReadOnlyRow("Samples", samplesStr, true);
                Syn::UI::EndPropertyGrid();
            }
        }
        Syn::UI::EndCard();
    }

    void TexturePropertiesView::RenderMemoryCard(const TexturePropertiesState& state) {
        const auto& m = state.metadata;

        const uint64_t texels = static_cast<uint64_t>(m.width) * m.height * std::max(1u, m.depth) * std::max(1u, m.arrayLayers);
        const std::string vramStr = FormatByteSize(m.gpuMemoryBytes);
        const std::string vramTip = std::format("{} bytes", m.gpuMemoryBytes);
        const std::string texelStr = FormatTexelCount(texels);
        const std::string bppStr = (texels > 0 && m.gpuMemoryBytes > 0)
            ? std::format("{:.1f} bpp", (static_cast<double>(m.gpuMemoryBytes) * 8.0) / static_cast<double>(texels))
            : "-";
        const std::string cacheStr = m.autoCache ? "Enabled" : "Disabled";

        const bool showVram  = MatchesFilter("Allocated VRAM", vramStr);
        const bool showTexel = MatchesFilter("Texel Count", texelStr);
        const bool showBpp   = MatchesFilter("Effective Rate", bppStr);
        const bool showCache = MatchesFilter("Auto Cache", cacheStr);

        if (_searchBuffer[0] != '\0' && !showVram && !showTexel && !showBpp && !showCache) {
            return;
        }

        auto& open = _cardStates.try_emplace("GPU Memory & Storage", true).first->second;
        if (Syn::UI::BeginCard("GPU Memory & Storage", SYN_ICON_MEMORY, open)) {
            if (Syn::UI::BeginPropertyGrid("##TexMemoryGrid")) {
                if (showVram)  DrawReadOnlyRow("Allocated VRAM", vramStr, true, vramTip.c_str());
                if (showTexel) DrawReadOnlyRow("Texel Count", texelStr, true);
                if (showBpp)   DrawReadOnlyRow("Effective Rate", bppStr, true);
                if (showCache) DrawReadOnlyRow("Auto Cache", cacheStr, false);
                Syn::UI::EndPropertyGrid();
            }
        }
        Syn::UI::EndCard();
    }

    void TexturePropertiesView::DrawReadOnlyRow(const char* label, const std::string& value, bool mono, const char* tooltip) const {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;

        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::AlignTextToFramePadding();
        ImGui::TextColored(p.textSecondary, "%s", label);

        ImGui::TableSetColumnIndex(1);
        ImGui::AlignTextToFramePadding();
        const float availW = std::max(30.0f, ImGui::GetContentRegionAvail().x);
        {
            Syn::UI::ScopedFont font(mono ? theme.fonts.mono : theme.fonts.regular);
            const std::string fitted = Syn::UI::EllipsizeText(value, availW);
            ImGui::TextColored(p.textPrimary, "%s", fitted.c_str());
        }
        if (ImGui::IsItemHovered() && (tooltip || value.size() > 24)) {
            ImGui::SetTooltip("%s", tooltip ? tooltip : value.c_str());
        }
    }

    bool TexturePropertiesView::MatchesFilter(std::string_view label, std::string_view value) const {
        if (_searchBuffer[0] == '\0') return true;
        const std::string q = ToLowerStr(_searchBuffer);
        if (ToLowerStr(label).find(q) != std::string::npos) return true;
        if (!value.empty() && ToLowerStr(value).find(q) != std::string::npos) return true;
        return false;
    }
}
