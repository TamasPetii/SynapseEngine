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

#include "AudioPropertiesView.h"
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
            if (seconds <= 0.0f) return "00:00.000";
            const int totalMs = static_cast<int>(std::lround(seconds * 1000.0f));
            const int mins = (totalMs / 60000);
            const int secs = (totalMs / 1000) % 60;
            const int ms = totalMs % 1000;
            return std::format("{:02d}:{:02d}.{:03d}", mins, secs, ms);
        }

        std::string FormatCount(uint64_t count) {
            if (count >= 1'000'000ULL) return std::format("{:.2f} M", static_cast<double>(count) / 1'000'000.0);
            if (count >= 1'000ULL)     return std::format("{:.1f} K", static_cast<double>(count) / 1'000.0);
            return std::format("{}", count);
        }

        std::string FormatChannelsVerbose(uint32_t ch) {
            if (ch == 1) return "Mono (1 ch)";
            if (ch == 2) return "Stereo (2 ch)";
            if (ch == 6) return "5.1 Surround (6 ch)";
            if (ch == 8) return "7.1 Surround (8 ch)";
            if (ch == 0) return "-";
            return std::format("{} channels", ch);
        }

        float LinearToDb(float amp) {
            if (amp <= 1e-6f) return -120.0f;
            return 20.0f * std::log10(amp);
        }

        std::string FormatDb(float amp) {
            if (amp <= 1e-6f) return "-inf dBFS";
            return std::format("{:+.1f} dBFS", LinearToDb(amp));
        }
    }

    void AudioPropertiesView::Draw(AudioPropertiesViewModel& vm) {
        const AudioPropertiesState& state = vm.GetState();

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));
        const ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;

        if (ImGui::Begin(SYN_ICON_INFO_CIRCLE " Audio Properties", nullptr, windowFlags)) {
            Syn::UI::CardExpandCommand expandCmd = Syn::UI::CardExpandCommand::None;
            RenderTopBar(expandCmd);

            if (!state.hasSelection) {
                const auto& p = Syn::UI::GetTheme().palette;
                const char* msg = "Select an audio clip to inspect its properties.";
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
            if (ImGui::BeginChild("##AudioPropsCardsScroll", ImVec2(0.0f, 0.0f), ImGuiChildFlags_AlwaysUseWindowPadding)) {
                Syn::UI::ScopedCardExpandCommand expandScope(expandCmd);

                RenderOverviewCard(state);
                RenderFormatCard(state);
                RenderSignalCard(state);
                RenderMemoryCard(state);
            }
            ImGui::EndChild();
            ImGui::PopStyleVar();
        }

        ImGui::End();
        ImGui::PopStyleVar();
    }

    void AudioPropertiesView::RenderTopBar(UI::CardExpandCommand& outExpandCmd) {
        const float barH = ImGui::GetFrameHeight();
        const ImVec2 btnSize(barH + 2.0f, barH);

        ImGui::BeginChild("##AudioPropsTopBar", ImVec2(0.0f, barH), false,
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

        if (Syn::UI::IconButton("##ExpandAllAudioProps", SYN_ICON_EXPAND_ALL, "Expand All", false, btnSize)) {
            outExpandCmd = Syn::UI::CardExpandCommand::ExpandAll;
        }
        ImGui::SameLine(0.0f, 3.0f);
        if (Syn::UI::IconButton("##CollapseAllAudioProps", SYN_ICON_COLLAPSE_ALL, "Collapse All", false, btnSize)) {
            outExpandCmd = Syn::UI::CardExpandCommand::CollapseAll;
        }
        ImGui::SameLine(0.0f, 6.0f);
        Syn::UI::SearchInput("##SearchAudioProps", "Search properties...", _searchBuffer, sizeof(_searchBuffer));

        ImGui::EndChild();
        ImGui::Spacing();
    }

    void AudioPropertiesView::RenderOverviewCard(const AudioPropertiesState& state) {
        const auto& m = state.metadata;
        const bool showName = MatchesFilter("Asset Name", m.name);
        const bool showId   = MatchesFilter("Audio ID", std::format("#{}", m.id));
        const bool showExt  = MatchesFilter("Container", m.extension);
        const bool showPath = !m.path.empty() && MatchesFilter("Source Path", m.path);
        const bool hasFilter = (_searchBuffer[0] != '\0');

        if (hasFilter && !showName && !showId && !showExt && !showPath) return;

        auto& open = _cardStates.try_emplace("Overview", true).first->second;
        if (Syn::UI::BeginCard("Overview", SYN_ICON_AUDIO, open)) {
            const auto& theme = Syn::UI::GetTheme();
            const auto& p = theme.palette;

            if (!hasFilter && state.cpuData && !state.cpuData->waveform.empty()) {
                const float availW = std::max(80.0f, ImGui::GetContentRegionAvail().x);
                constexpr float kBoxH = 56.0f;
                const ImVec2 boxMin = ImGui::GetCursorScreenPos();
                const ImVec2 boxMax(boxMin.x + availW, boxMin.y + kBoxH);
                ImDrawList* dl = ImGui::GetWindowDrawList();

                Syn::UI::DrawInsetWell(dl, boxMin, boxMax, Syn::UI::ToU32(p.bgInset), Syn::UI::ToU32(p.borderDark), 6.0f);

                const float padX = 6.0f;
                const float padY = 6.0f;
                const float drawW = std::max(1.0f, availW - padX * 2.0f);
                const float halfH = (kBoxH - padY * 2.0f) * 0.5f;
                const float midY = boxMin.y + kBoxH * 0.5f;

                // Subtle zero-crossing center line
                dl->AddLine(ImVec2(boxMin.x + padX, midY), ImVec2(boxMax.x - padX, midY),
                    Syn::UI::WithAlphaU32(p.borderSubtle, 0.7f), 1.0f);

                const auto& wf = state.cpuData->waveform;
                const int cols = std::max(1, static_cast<int>(drawW / 2.0f));
                const ImU32 waveCol = Syn::UI::ToU32(Syn::UI::WithAlpha(p.accentHover, 0.85f));

                for (int c = 0; c < cols; ++c) {
                    const size_t idx0 = (static_cast<size_t>(c) * wf.size()) / static_cast<size_t>(cols);
                    const size_t idx1 = std::max(idx0 + 1, (static_cast<size_t>(c + 1) * wf.size()) / static_cast<size_t>(cols));
                    float mn = 0.0f;
                    float mx = 0.0f;
                    for (size_t i = idx0; i < std::min(idx1, wf.size()); ++i) {
                        mn = std::min(mn, wf[i].minAmp);
                        mx = std::max(mx, wf[i].maxAmp);
                    }
                    const float x = boxMin.x + padX + static_cast<float>(c) * 2.0f + 0.5f;
                    const float yTop = midY - std::clamp(mx, -1.0f, 1.0f) * halfH;
                    const float yBot = midY - std::clamp(mn, -1.0f, 1.0f) * halfH;
                    dl->AddLine(ImVec2(x, std::min(yTop, midY - 0.5f)), ImVec2(x, std::max(yBot, midY + 0.5f)), waveCol, 1.5f);
                }

                ImGui::Dummy(ImVec2(availW, kBoxH));
                ImGui::Spacing();
            }

            if (Syn::UI::BeginPropertyGrid("##AudioOverviewGrid")) {
                if (showName) DrawReadOnlyRow("Asset Name", m.name, false, m.name.c_str());
                if (showId)   DrawReadOnlyRow("Audio ID", std::format("#{}", m.id), true);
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
                    if (Syn::UI::IconButton("##CopyAudioPath", SYN_ICON_COPY, "Copy full path", false, ImVec2(btnW, btnW))) {
                        ImGui::SetClipboardText(m.path.c_str());
                    }
                }
                Syn::UI::EndPropertyGrid();
            }
        }
        Syn::UI::EndCard();
    }

    void AudioPropertiesView::RenderFormatCard(const AudioPropertiesState& state) {
        const auto& m = state.metadata;

        const std::string durStr = FormatTimecode(m.durationSeconds);
        const std::string durTip = std::format("{:.4f} seconds", m.durationSeconds);
        const std::string rateStr = (m.sampleRate > 0)
            ? std::format("{} Hz ({:.1f} kHz)", m.sampleRate, static_cast<double>(m.sampleRate) / 1000.0)
            : "-";
        const std::string chStr = FormatChannelsVerbose(m.channels);
        const std::string framesStr = FormatCount(m.totalFrames);
        const std::string framesTip = std::format("{} PCM frames", m.totalFrames);
        const std::string bitStr = "32-bit Float PCM";
        const double kbps = (static_cast<double>(m.sampleRate) * m.channels * 32.0) / 1000.0;
        const std::string bitrateStr = (kbps > 0.0) ? std::format("{:.0f} kbps", kbps) : "-";

        const bool showDur    = MatchesFilter("Duration", durStr);
        const bool showRate   = MatchesFilter("Sample Rate", rateStr);
        const bool showCh     = MatchesFilter("Channels", chStr);
        const bool showFrames = MatchesFilter("Total Frames", framesStr);
        const bool showBit    = MatchesFilter("Sample Format", bitStr);
        const bool showRateBp = MatchesFilter("Decoded Bitrate", bitrateStr);

        if (_searchBuffer[0] != '\0' &&
            !showDur && !showRate && !showCh && !showFrames && !showBit && !showRateBp) {
            return;
        }

        auto& open = _cardStates.try_emplace("Audio Format", true).first->second;
        if (Syn::UI::BeginCard("Audio Format", SYN_ICON_SLIDERS_H, open)) {
            if (Syn::UI::BeginPropertyGrid("##AudioFormatGrid")) {
                if (showDur)    DrawReadOnlyRow("Duration", durStr, true, durTip.c_str());
                if (showRate)   DrawReadOnlyRow("Sample Rate", rateStr, true);
                if (showCh)     DrawReadOnlyRow("Channels", chStr, false);
                if (showFrames) DrawReadOnlyRow("Total Frames", framesStr, true, framesTip.c_str());
                if (showBit)    DrawReadOnlyRow("Sample Format", bitStr, false);
                if (showRateBp) DrawReadOnlyRow("Decoded Bitrate", bitrateStr, true);
                Syn::UI::EndPropertyGrid();
            }
        }
        Syn::UI::EndCard();
    }

    void AudioPropertiesView::RenderSignalCard(const AudioPropertiesState& state) {
        const auto& m = state.metadata;

        const std::string peakStr = FormatDb(m.peakAmplitude);
        const std::string peakTip = std::format("Linear peak: {:.4f}", m.peakAmplitude);
        const std::string rmsStr  = FormatDb(m.rmsAmplitude);
        const std::string rmsTip  = std::format("Linear RMS: {:.4f}", m.rmsAmplitude);
        const float crestDb = (m.peakAmplitude > 1e-6f && m.rmsAmplitude > 1e-6f)
            ? std::max(0.0f, LinearToDb(m.peakAmplitude) - LinearToDb(m.rmsAmplitude))
            : 0.0f;
        const std::string crestStr = (m.rmsAmplitude > 1e-6f) ? std::format("{:.1f} dB", crestDb) : "-";
        const std::string wfResStr = std::format("{} chunks", m.waveformResolution);

        const bool showPeak  = MatchesFilter("Peak Level", peakStr);
        const bool showRms   = MatchesFilter("RMS Loudness", rmsStr);
        const bool showCrest = MatchesFilter("Crest Factor", crestStr);
        const bool showWfRes = MatchesFilter("Waveform Cache", wfResStr);

        if (_searchBuffer[0] != '\0' && !showPeak && !showRms && !showCrest && !showWfRes) {
            return;
        }

        auto& open = _cardStates.try_emplace("Signal Analysis", true).first->second;
        if (Syn::UI::BeginCard("Signal Analysis", SYN_ICON_WAVEFORM, open)) {
            if (Syn::UI::BeginPropertyGrid("##AudioSignalGrid")) {
                if (showPeak)  DrawReadOnlyRow("Peak Level", peakStr, true, peakTip.c_str());
                if (showRms)   DrawReadOnlyRow("RMS Loudness", rmsStr, true, rmsTip.c_str());
                if (showCrest) DrawReadOnlyRow("Crest Factor", crestStr, true);
                if (showWfRes) DrawReadOnlyRow("Waveform Cache", wfResStr, true);
                Syn::UI::EndPropertyGrid();
            }
        }
        Syn::UI::EndCard();
    }

    void AudioPropertiesView::RenderMemoryCard(const AudioPropertiesState& state) {
        const auto& m = state.metadata;

        const uint64_t totalMem = m.pcmMemoryBytes + m.waveformMemoryBytes;
        const std::string totalStr = FormatByteSize(totalMem);
        const std::string totalTip = std::format("{} bytes", totalMem);
        const std::string pcmStr   = FormatByteSize(m.pcmMemoryBytes);
        const std::string wfStr    = FormatByteSize(m.waveformMemoryBytes);
        const std::string spatStr  = m.isSpatialized ? "3D Spatialized" : "2D Non-Spatialized";

        const bool showTotal = MatchesFilter("Total CPU RAM", totalStr);
        const bool showPcm   = MatchesFilter("PCM Buffer", pcmStr);
        const bool showWf    = MatchesFilter("Waveform Buffer", wfStr);
        const bool showSpat  = MatchesFilter("Spatialization", spatStr);

        if (_searchBuffer[0] != '\0' && !showTotal && !showPcm && !showWf && !showSpat) {
            return;
        }

        auto& open = _cardStates.try_emplace("Memory & Playback", true).first->second;
        if (Syn::UI::BeginCard("Memory & Playback", SYN_ICON_MEMORY, open)) {
            if (Syn::UI::BeginPropertyGrid("##AudioMemoryGrid")) {
                if (showTotal) DrawReadOnlyRow("Total CPU RAM", totalStr, true, totalTip.c_str());
                if (showPcm)   DrawReadOnlyRow("PCM Buffer", pcmStr, true);
                if (showWf)    DrawReadOnlyRow("Waveform Buffer", wfStr, true);
                if (showSpat)  DrawReadOnlyRow("Spatialization", spatStr, false);
                Syn::UI::EndPropertyGrid();
            }
        }
        Syn::UI::EndCard();
    }

    void AudioPropertiesView::DrawReadOnlyRow(const char* label, const std::string& value, bool mono, const char* tooltip) const {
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

    bool AudioPropertiesView::MatchesFilter(std::string_view label, std::string_view value) const {
        if (_searchBuffer[0] == '\0') return true;
        const std::string q = ToLowerStr(_searchBuffer);
        if (ToLowerStr(label).find(q) != std::string::npos) return true;
        if (!value.empty() && ToLowerStr(value).find(q) != std::string::npos) return true;
        return false;
    }
}
