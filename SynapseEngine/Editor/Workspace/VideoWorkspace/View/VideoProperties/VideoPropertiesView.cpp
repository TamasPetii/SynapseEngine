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

#include "VideoPropertiesView.h"
#include "Editor/Manager/EditorIcons.h"
#include "Editor/Style/EditorTheme.h"
#include "Editor/Style/DrawPrimitives.h"
#include "Editor/Widgets/Controls.h"
#include "Editor/Widgets/PropertyGrid.h"
#include "Editor/Widgets/SurfaceWidgets.h"

#include <imgui.h>
#include <algorithm>
#include <cctype>
#include <cmath>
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

        std::string FormatTimecode(float seconds) {
            if (seconds <= 0.0f) return "00:00.00";
            const int totalCs = static_cast<int>(std::lround(seconds * 100.0f));
            const int mins = totalCs / 6000;
            const int secs = (totalCs / 100) % 60;
            const int cs = totalCs % 100;
            return std::format("{:02d}:{:02d}.{:02d}", mins, secs, cs);
        }

        std::string FormatAspectRatio(uint32_t w, uint32_t h) {
            if (w == 0 || h == 0) return {};
            const uint32_t g = std::gcd(w, h);
            return std::format("{}:{}", w / g, h / g);
        }

        std::string FormatBitrate(int64_t bps) {
            if (bps <= 0) return "-";
            if (bps >= 1'000'000) return std::format("{:.2f} Mbps", static_cast<double>(bps) / 1'000'000.0);
            if (bps >= 1'000)     return std::format("{:.0f} kbps", static_cast<double>(bps) / 1'000.0);
            return std::format("{} bps", bps);
        }

        std::string FormatCodecDisplay(const std::string& raw) {
            if (raw.empty()) return "Unknown";
            std::string up = raw;
            std::transform(up.begin(), up.end(), up.begin(),
                [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
            if (up == "H264") return "H.264 / AVC";
            if (up == "HEVC" || up == "H265") return "H.265 / HEVC";
            return up;
        }
    }

    void VideoPropertiesView::Draw(VideoPropertiesViewModel& vm) {
        const VideoPropertiesState& state = vm.GetState();

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));
        const ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;

        if (ImGui::Begin(SYN_ICON_INFO_CIRCLE " Video Properties", nullptr, windowFlags)) {
            Syn::UI::CardExpandCommand expandCmd = Syn::UI::CardExpandCommand::None;
            RenderTopBar(expandCmd);

            if (!state.hasSelection) {
                const auto& p = Syn::UI::GetTheme().palette;
                const char* msg = "Select a video clip to inspect its properties.";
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
            if (ImGui::BeginChild("##VideoPropsCardsScroll", ImVec2(0.0f, 0.0f), ImGuiChildFlags_AlwaysUseWindowPadding)) {
                Syn::UI::ScopedCardExpandCommand expandScope(expandCmd);

                RenderOverviewCard(state);
                RenderStreamCard(state);
                RenderDecoderCard(state);
                RenderMemoryCard(state);
            }
            ImGui::EndChild();
            ImGui::PopStyleVar();
        }

        ImGui::End();
        ImGui::PopStyleVar();
    }

    void VideoPropertiesView::RenderTopBar(UI::CardExpandCommand& outExpandCmd) {
        const float barH = ImGui::GetFrameHeight();
        const ImVec2 btnSize(barH + 2.0f, barH);

        ImGui::BeginChild("##VideoPropsTopBar", ImVec2(0.0f, barH), false,
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

        if (Syn::UI::IconButton("##ExpandAllVideoProps", SYN_ICON_EXPAND_ALL, "Expand All", false, btnSize)) {
            outExpandCmd = Syn::UI::CardExpandCommand::ExpandAll;
        }
        ImGui::SameLine(0.0f, 3.0f);
        if (Syn::UI::IconButton("##CollapseAllVideoProps", SYN_ICON_COLLAPSE_ALL, "Collapse All", false, btnSize)) {
            outExpandCmd = Syn::UI::CardExpandCommand::CollapseAll;
        }
        ImGui::SameLine(0.0f, 6.0f);
        Syn::UI::SearchInput("##SearchVideoProps", "Search properties...", _searchBuffer, sizeof(_searchBuffer));

        ImGui::EndChild();
        ImGui::Spacing();
    }

    void VideoPropertiesView::RenderOverviewCard(const VideoPropertiesState& state) {
        const auto& m = state.metadata;
        const bool showName = MatchesFilter("Asset Name", m.name);
        const bool showId   = MatchesFilter("Video ID", std::format("#{}", m.id));
        const bool showExt  = MatchesFilter("Container", m.extension);
        const bool showPath = !m.path.empty() && MatchesFilter("Source Path", m.path);
        const bool hasFilter = (_searchBuffer[0] != '\0');

        if (hasFilter && !showName && !showId && !showExt && !showPath) return;

        auto& open = _cardStates.try_emplace("Overview", true).first->second;
        if (Syn::UI::BeginCard("Overview", SYN_ICON_VIDEO, open)) {
            const auto& theme = Syn::UI::GetTheme();
            const auto& p = theme.palette;

            if (!hasFilter) {
                const float availW = std::max(80.0f, ImGui::GetContentRegionAvail().x);
                const float boxW = std::min(availW, 196.0f);
                const float boxH = 110.0f;
                ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0f, (availW - boxW) * 0.5f));
                const ImVec2 boxMin = ImGui::GetCursorScreenPos();
                const ImVec2 boxMax(boxMin.x + boxW, boxMin.y + boxH);
                ImDrawList* dl = ImGui::GetWindowDrawList();

                Syn::UI::DrawInsetWell(dl, boxMin, boxMax, Syn::UI::ToU32(p.bgDeepest), Syn::UI::ToU32(p.borderDark), 6.0f);

                if (state.previewHandle != InvalidTextureHandle) {
                    const float innerW = boxW - 4.0f;
                    const float innerH = boxH - 4.0f;
                    float drawW = innerW;
                    float drawH = innerH;
                    if (m.width > 0 && m.height > 0) {
                        const float aspect = static_cast<float>(m.width) / static_cast<float>(m.height);
                        if (innerW / innerH > aspect) {
                            drawW = innerH * aspect;
                        } else {
                            drawH = innerW / aspect;
                        }
                    }
                    const ImVec2 imgMin(boxMin.x + (boxW - drawW) * 0.5f, boxMin.y + (boxH - drawH) * 0.5f);
                    const ImVec2 imgMax(imgMin.x + drawW, imgMin.y + drawH);
                    dl->AddImageRounded(state.previewHandle, imgMin, imgMax, ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f), IM_COL32_WHITE, 4.0f);
                } else {
                    const ImVec2 gs = ImGui::CalcTextSize(SYN_ICON_VIDEO);
                    dl->AddText(ImVec2(boxMin.x + (boxW - gs.x) * 0.5f, boxMin.y + (boxH - gs.y) * 0.5f),
                        Syn::UI::ToU32(p.textMuted), SYN_ICON_VIDEO);
                }

                ImGui::Dummy(ImVec2(boxW, boxH));
                ImGui::Spacing();
            }

            if (Syn::UI::BeginPropertyGrid("##VideoOverviewGrid")) {
                if (showName) DrawReadOnlyRow("Asset Name", m.name, false, m.name.c_str());
                if (showId)   DrawReadOnlyRow("Video ID", std::format("#{}", m.id), true);
                if (showExt)  DrawReadOnlyRow("Container", m.extension, true);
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
                    if (Syn::UI::IconButton("##CopyVideoPath", SYN_ICON_COPY, "Copy full path", false, ImVec2(btnW, btnW))) {
                        ImGui::SetClipboardText(m.path.c_str());
                    }
                }
                Syn::UI::EndPropertyGrid();
            }
        }
        Syn::UI::EndCard();
    }

    void VideoPropertiesView::RenderStreamCard(const VideoPropertiesState& state) {
        const auto& m = state.metadata;

        std::string resStr = (m.width > 0 && m.height > 0) ? std::format("{} x {}", m.width, m.height) : "-";
        if (const std::string aspect = FormatAspectRatio(m.width, m.height); !aspect.empty()) {
            resStr += std::format(" ({})", aspect);
        }

        const std::string fpsStr = (m.frameRate > 0.0) ? std::format("{:.2f} fps", m.frameRate) : "-";
        const std::string durStr = (m.durationSeconds > 0.0f) ? FormatTimecode(m.durationSeconds) : "Live / Unknown";
        const std::string durTip = (m.durationSeconds > 0.0f) ? std::format("{:.3f} seconds", m.durationSeconds) : "";
        const uint64_t estFrames = (m.frameRate > 0.0 && m.durationSeconds > 0.0f)
            ? static_cast<uint64_t>(std::llround(m.frameRate * static_cast<double>(m.durationSeconds)))
            : 0;
        const std::string framesStr = (estFrames > 0) ? std::format("{}", estFrames) : "-";
        const std::string codecStr = FormatCodecDisplay(m.codecName);
        const std::string bitrateStr = FormatBitrate(m.bitRate);

        const bool showRes     = MatchesFilter("Resolution", resStr);
        const bool showFps     = MatchesFilter("Frame Rate", fpsStr);
        const bool showDur     = MatchesFilter("Duration", durStr);
        const bool showFrames  = MatchesFilter("Total Frames", framesStr);
        const bool showCodec   = MatchesFilter("Codec", codecStr);
        const bool showBitrate = MatchesFilter("Bitrate", bitrateStr);

        if (_searchBuffer[0] != '\0' &&
            !showRes && !showFps && !showDur && !showFrames && !showCodec && !showBitrate) {
            return;
        }

        auto& open = _cardStates.try_emplace("Video Stream", true).first->second;
        if (Syn::UI::BeginCard("Video Stream", SYN_ICON_FILM, open)) {
            if (Syn::UI::BeginPropertyGrid("##VideoStreamGrid")) {
                if (showRes)     DrawReadOnlyRow("Resolution", resStr, true);
                if (showFps)     DrawReadOnlyRow("Frame Rate", fpsStr, true);
                if (showDur)     DrawReadOnlyRow("Duration", durStr, true, durTip.empty() ? nullptr : durTip.c_str());
                if (showFrames)  DrawReadOnlyRow("Total Frames", framesStr, true);
                if (showCodec)   DrawReadOnlyRow("Codec", codecStr, false);
                if (showBitrate) DrawReadOnlyRow("Bitrate", bitrateStr, true);
                Syn::UI::EndPropertyGrid();
            }
        }
        Syn::UI::EndCard();
    }

    void VideoPropertiesView::RenderDecoderCard(const VideoPropertiesState& state) {
        const auto& m = state.metadata;

        const std::string pipeStr  = m.usesGpuDecode ? "GPU (Vulkan Video)" : "CPU (FFmpeg)";
        const std::string stateStr = m.isPlaying ? "Playing" : "Paused";
        const std::string posStr   = std::format("{} (Frame #{})", FormatTimecode(m.currentTimeSeconds), m.decodedFrameIndex);
        const std::string speedStr = std::format("{:.2g}x  ({})", m.playbackSpeed, m.isLooping ? "Loop" : "Once");

        const bool showFmt   = MatchesFilter("Pixel Format", state.pixelFormatName);
        const bool showPipe  = MatchesFilter("Decode Pipeline", pipeStr);
        const bool showState = MatchesFilter("Playback State", stateStr);
        const bool showPos   = MatchesFilter("Current Position", posStr);
        const bool showSpeed = MatchesFilter("Playback Mode", speedStr);

        if (_searchBuffer[0] != '\0' && !showFmt && !showPipe && !showState && !showPos && !showSpeed) {
            return;
        }

        auto& open = _cardStates.try_emplace("Decoder & Playback", true).first->second;
        if (Syn::UI::BeginCard("Decoder & Playback", SYN_ICON_SLIDERS_H, open)) {
            if (Syn::UI::BeginPropertyGrid("##VideoDecoderGrid")) {
                if (showFmt)   DrawReadOnlyRow("Pixel Format", state.pixelFormatName, true);
                if (showPipe)  DrawReadOnlyRow("Decode Pipeline", pipeStr, false);
                if (showState) DrawReadOnlyRow("Playback State", stateStr, false);
                if (showPos)   DrawReadOnlyRow("Current Position", posStr, true);
                if (showSpeed) DrawReadOnlyRow("Playback Mode", speedStr, true);
                Syn::UI::EndPropertyGrid();
            }
        }
        Syn::UI::EndCard();
    }

    void VideoPropertiesView::RenderMemoryCard(const VideoPropertiesState& state) {
        const auto& m = state.metadata;

        const std::string vramStr  = FormatByteSize(m.gpuMemoryBytes);
        const std::string vramTip  = std::format("{} bytes (active GPU frame)", m.gpuMemoryBytes);
        const std::string extraStr = FormatByteSize(m.extradataBytes);
        const std::string srcStr   = m.isNetworkStream ? "Network Stream" : "Local File";

        const bool showVram  = MatchesFilter("Active Frame VRAM", vramStr);
        const bool showExtra = MatchesFilter("Codec Extradata", extraStr);
        const bool showSrc   = MatchesFilter("Source Type", srcStr);

        if (_searchBuffer[0] != '\0' && !showVram && !showExtra && !showSrc) {
            return;
        }

        auto& open = _cardStates.try_emplace("GPU Memory & Storage", true).first->second;
        if (Syn::UI::BeginCard("GPU Memory & Storage", SYN_ICON_MEMORY, open)) {
            if (Syn::UI::BeginPropertyGrid("##VideoMemoryGrid")) {
                if (showVram)  DrawReadOnlyRow("Active Frame VRAM", vramStr, true, vramTip.c_str());
                if (showExtra) DrawReadOnlyRow("Codec Extradata", extraStr, true);
                if (showSrc)   DrawReadOnlyRow("Source Type", srcStr, false);
                Syn::UI::EndPropertyGrid();
            }
        }
        Syn::UI::EndCard();
    }

    void VideoPropertiesView::DrawReadOnlyRow(const char* label, const std::string& value, bool mono, const char* tooltip) const {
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

    bool VideoPropertiesView::MatchesFilter(std::string_view label, std::string_view value) const {
        if (_searchBuffer[0] == '\0') return true;
        const std::string q = ToLowerStr(_searchBuffer);
        if (ToLowerStr(label).find(q) != std::string::npos) return true;
        if (!value.empty() && ToLowerStr(value).find(q) != std::string::npos) return true;
        return false;
    }
}
