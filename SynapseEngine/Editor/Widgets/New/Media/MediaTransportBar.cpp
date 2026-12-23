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

#include "MediaTransportBar.h"
#include "Editor/Localization/Generated/Keys.h"
#include "Editor/Style/DrawPrimitives.h"
#include "Editor/Style/EditorTheme.h"
#include "Editor/Widgets/New/Controls/Button.h"
#include "Editor/Widgets/New/Controls/Numeric.h"
#include "Editor/Widgets/New/Controls/Select.h"
#include "Editor/Widgets/New/Controls/Text.h"
#include "Editor/Widgets/New/Core/UiContext.h"
#include "Editor/Widgets/New/Core/UiDrawHelpers.h"
#include "Editor/Widgets/New/Core/UiModifiers.h"
#include <algorithm>
#include <cmath>
#include <format>
#include <imgui.h>

namespace Syn::UI
{
    void MediaTransportBarWidget::operator()(const MediaTransportProps& props) {
        if (GetContext().Search().IsDryRun()) return;

        const float rowH = ImGui::GetFrameHeight();
        const float btnW = rowH + 4.0f;
        constexpr float gap = 4.0f;

        if (!props.id.empty()) ImGui::PushID(props.id.data(), props.id.data() + props.id.size());
        else ImGui::PushID("##MediaTransport");

        const float startX = ImGui::GetCursorPosX();
        const float availW = ImGui::GetContentRegionAvail().x;

        ImGui::BeginGroup();
        for (size_t i = 0; i < props.leftMetaPills.size(); ++i) {
            if (i > 0) ImGui::SameLine(0.0f, gap);
            MetaPill({ .text = Raw(props.leftMetaPills[i]) });
        }
        ImGui::EndGroup();
        const float leftEndX = ImGui::GetCursorPosX() + ImGui::GetItemRectSize().x;

        const int centerBtnCount = 3 + (props.showStepButtons ? 2 : 0);
        const float centerW = static_cast<float>(centerBtnCount) * btnW + static_cast<float>(centerBtnCount - 1) * gap;
        const float centerX = std::max(leftEndX + 8.0f, startX + (availW - centerW) * 0.5f);

        ImGui::SameLine();
        ImGui::SetCursorPosX(centerX);
        ImGui::BeginGroup();
        {
            if (props.showStepButtons) {
                IconButton({ .id = "step_back", .icon = Icon::StepBackward, .tooltip = keys.common.step_backward, .width = btnW, .height = rowH, .onClick = props.onStepBackward });
                ImGui::SameLine(0.0f, gap);
            }

            IconButton({
                .id      = "play_pause",
                .icon    = props.isPlaying ? Icon::Pause : Icon::Play,
                .tooltip = props.isPlaying ? keys.common.pause : keys.common.play,
                .active  = props.isPlaying,
                .width   = btnW,
                .height  = rowH,
                .onClick = props.onTogglePlay,
            });
            ImGui::SameLine(0.0f, gap);

            IconButton({ .id = "stop", .icon = Icon::Stop, .tooltip = keys.common.stop, .width = btnW, .height = rowH, .onClick = props.onStop });
            ImGui::SameLine(0.0f, gap);

            if (props.showStepButtons) {
                IconButton({ .id = "step_fwd", .icon = Icon::StepForward, .tooltip = keys.common.step_forward, .width = btnW, .height = rowH, .onClick = props.onStepForward });
                ImGui::SameLine(0.0f, gap);
            }

            IconButton({
                .id      = "loop",
                .icon    = Icon::Loop,
                .tooltip = keys.common.loop,
                .active  = props.isLooping,
                .width   = btnW,
                .height  = rowH,
                .onClick = [&] { if (props.onToggleLoop) props.onToggleLoop(!props.isLooping); },
            });
        }
        ImGui::EndGroup();

        constexpr float volSliderW = 72.0f;
        constexpr float speedW = 68.0f;
        float rightW = speedW;
        if (props.showVolume) rightW += btnW + gap + volSliderW + gap;
        if (props.showSettingsButton) rightW += btnW + gap;

        const float rightX = startX + availW - rightW;
        if (rightX > centerX + centerW + 8.0f) {
            ImGui::SameLine();
            ImGui::SetCursorPosX(rightX);
        } else {
            ImGui::SameLine(0.0f, 8.0f);
        }

        ImGui::BeginGroup();
        {
            if (props.showVolume) {
                const char* volIcon = (props.isMuted || props.volume <= 0.001f) ? Icon::VolumeMute : (props.volume < 0.5f ? Icon::VolumeDown : Icon::VolumeUp);

                IconButton({
                    .id      = "mute",
                    .icon    = volIcon,
                    .tooltip = props.isMuted ? keys.common.unmute : keys.common.mute,
                    .active  = props.isMuted,
                    .width   = btnW,
                    .height  = rowH,
                    .onClick = [&] { if (props.onToggleMute) props.onToggleMute(!props.isMuted); },
                });
                ImGui::SameLine(0.0f, gap);

                SliderFloat({
                    .id       = "volume",
                    .value    = props.volume * 100.0f,
                    .min      = 0.0f,
                    .max      = 100.0f,
                    .format   = "%.0f%%",
                    .width    = volSliderW,
                    .tooltip  = keys.common.volume,
                    .onChange = [&](float pct) { if (props.onVolumeChange) props.onVolumeChange(std::clamp(pct / 100.0f, 0.0f, 1.0f)); },
                });
                ImGui::SameLine(0.0f, gap);
            }

            Select<float>({
                .id      = "speed",
                .value   = props.playbackSpeed,
                .options = {
                    { 0.25f, Raw("0.25x") },
                    { 0.50f, Raw("0.5x")  },
                    { 1.00f, Raw("1.0x")  },
                    { 1.50f, Raw("1.5x")  },
                    { 2.00f, Raw("2.0x")  },
                },
                .width    = speedW,
                .tooltip  = keys.common.speed,
                .onChange = props.onSpeedChange,
            });

            if (props.showSettingsButton) {
                ImGui::SameLine(0.0f, gap);
                IconButton({ .id = "settings", .icon = Icon::Cog, .tooltip = keys.common.settings, .width = btnW, .height = rowH, .onClick = props.onSettingsClick });
            }
        }
        ImGui::EndGroup();

        ImGui::PopID();
    }

    static void DrawHeaderMetaPill(ImDrawList* dl, ImVec2& cursor, float barMidY, float pillH, std::string_view text) {
        const auto& theme = GetTheme();
        const auto& p = theme.palette;
        ScopedFont mono(theme.fonts.mono);
        const ImVec2 ts = ImGui::CalcTextSize(text.data(), text.data() + text.size());
        const float pillW = std::ceil(ts.x) + 12.0f;
        const ImVec2 pMin(std::floor(cursor.x), std::round(barMidY - pillH * 0.5f));
        const ImVec2 pMax(pMin.x + pillW, pMin.y + pillH);
        DrawInsetWell(dl, pMin, pMax, ToU32(p.bgInset), ToU32(p.borderSubtle), 4.0f);
        dl->AddText(ImVec2(pMin.x + 6.0f, std::round(barMidY - ts.y * 0.5f)), ToU32(p.textMuted), text.data(), text.data() + text.size());
        cursor.x += pillW + 5.0f;
    }

    void MediaPlayerHeaderWidget::operator()(const MediaPlayerHeaderProps& props) {
        if (GetContext().Search().IsDryRun()) return;

        const auto& theme = GetTheme();
        const auto& p = theme.palette;
        const float barH = ImGui::GetFrameHeight();
        const float btnW = barH + 2.0f;
        constexpr float gap = 3.0f;
        constexpr float speedW = 54.0f;
        constexpr float volSliderW = 92.0f;

        std::string childId("##MediaHdr_");
        childId.append(props.id.empty() ? "default" : props.id);

        ImGui::BeginChild(childId.c_str(), ImVec2(0.0f, barH), false,
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 origin = ImGui::GetCursorScreenPos();
        const float availW = ImGui::GetContentRegionAvail().x;
        const float midY = std::floor(origin.y + barH * 0.5f);
        const float pillH = std::max(20.0f, barH - 6.0f);

        const float centerClusterW = (btnW * 6.0f) + (gap * 5.0f);

        ImVec2 timeTs{};
        if (!props.timecode.empty()) {
            ScopedFont mono(theme.fonts.mono);
            timeTs = ImGui::CalcTextSize(props.timecode.data(), props.timecode.data() + props.timecode.size());
        }

        float playbackOptsW = btnW + gap + speedW + 8.0f + btnW + gap + btnW;
        if (props.showVolume) playbackOptsW += btnW + 4.0f + volSliderW + 8.0f;

        const float idealCenterX = std::floor((availW - centerClusterW) * 0.5f);
        const float rightSpaceFromCenter = availW - (idealCenterX + centerClusterW + 12.0f);
        const bool showTime = !props.timecode.empty() && (rightSpaceFromCenter >= playbackOptsW + timeTs.x + 12.0f);
        const float rightClusterW = playbackOptsW + (showTime ? (timeTs.x + 12.0f) : 0.0f);

        float centerX = idealCenterX;
        if (centerX + centerClusterW + 10.0f > availW - rightClusterW) {
            centerX = std::max(0.0f, availW - rightClusterW - centerClusterW - 10.0f);
        }

        // 1. Left cluster: icon + bold ellipsized title + metadata pills
        const float leftMaxX = origin.x + std::max(0.0f, centerX - 12.0f);
        ImVec2 leftCursor(origin.x + 2.0f, origin.y);

        if (leftMaxX > leftCursor.x + 40.0f) {
            dl->PushClipRect(origin, ImVec2(leftMaxX, origin.y + barH), true);
            if (props.hasMedia) {
                if (props.mediaIcon && props.mediaIcon[0] != '\0') {
                    const ImVec2 iconSz = ImGui::CalcTextSize(props.mediaIcon);
                    dl->AddText(ImVec2(std::floor(leftCursor.x), std::round(midY - iconSz.y * 0.5f)), ToU32(p.accentText), props.mediaIcon);
                    leftCursor.x += std::ceil(iconSz.x) + 8.0f;
                }

                const std::string_view titleStr = props.title.Resolve();
                float titleW = 0.0f;
                {
                    ScopedFont bold(theme.fonts.semiBold);
                    const float availTitleW = std::max(40.0f, leftMaxX - leftCursor.x - 4.0f);
                    const std::string fitted = TruncateWithEllipsis(titleStr, availTitleW);
                    const ImVec2 ts = ImGui::CalcTextSize(fitted.c_str(), fitted.c_str() + fitted.size());
                    dl->AddText(ImVec2(std::floor(leftCursor.x), std::round(midY - ts.y * 0.5f)), ToU32(p.textPrimary), fitted.c_str(), fitted.c_str() + fitted.size());
                    titleW = ts.x;
                }
                leftCursor.x += std::ceil(titleW) + 10.0f;

                for (const std::string& pill : props.metaPills) {
                    if (pill.empty()) continue;
                    float estW = 0.0f;
                    {
                        ScopedFont mono(theme.fonts.mono);
                        estW = std::ceil(ImGui::CalcTextSize(pill.c_str(), pill.c_str() + pill.size()).x) + 14.0f;
                    }
                    if (leftCursor.x + estW >= leftMaxX) break;
                    DrawHeaderMetaPill(dl, leftCursor, midY, pillH, pill);
                }
            } else {
                const std::string_view emptyStr = props.emptyTitle.Resolve();
                const ImVec2 ts = ImGui::CalcTextSize(emptyStr.data(), emptyStr.data() + emptyStr.size());
                dl->AddText(ImVec2(std::floor(leftCursor.x), std::round(midY - ts.y * 0.5f)), ToU32(p.textMuted), emptyStr.data(), emptyStr.data() + emptyStr.size());
            }
            dl->PopClipRect();
        }

        // 2. Center cluster: 6-button transport
        ImGui::SetCursorPos(ImVec2(centerX, 0.0f));
        ImGui::BeginDisabled(!props.hasMedia);

        IconButton({
            .id      = "jump_start",
            .icon    = Icon::FastBackward,
            .tooltip = props.jumpStartTip,
            .width   = btnW,
            .height  = barH,
            .onClick = props.onJumpStart,
        });
        ImGui::SameLine(0.0f, gap);

        IconButton({
            .id      = "skip_back",
            .icon    = Icon::StepBackward,
            .tooltip = props.skipBackTip,
            .width   = btnW,
            .height  = barH,
            .onClick = props.onSkipBack,
        });
        ImGui::SameLine(0.0f, gap);

        IconButton({
            .id        = "play_pause",
            .icon      = props.isPlaying ? Icon::Pause : Icon::Play,
            .tooltip   = props.isPlaying ? props.pauseTip : props.playTip,
            .width     = btnW,
            .height    = barH,
            .iconColor = props.isPlaying ? std::optional<ImVec4>(p.success) : std::nullopt,
            .onClick   = props.onTogglePlay,
        });
        ImGui::SameLine(0.0f, gap);

        IconButton({
            .id      = "stop",
            .icon    = Icon::Stop,
            .tooltip = props.stopTip,
            .width   = btnW,
            .height  = barH,
            .onClick = props.onStop,
        });
        ImGui::SameLine(0.0f, gap);

        IconButton({
            .id      = "skip_fwd",
            .icon    = Icon::StepForward,
            .tooltip = props.skipForwardTip,
            .width   = btnW,
            .height  = barH,
            .onClick = props.onSkipForward,
        });
        ImGui::SameLine(0.0f, gap);

        IconButton({
            .id      = "end_action",
            .icon    = Icon::FastForward,
            .tooltip = props.endActionTip,
            .width   = btnW,
            .height  = barH,
            .onClick = props.onEndAction,
        });

        ImGui::EndDisabled();

        // 3. Right cluster: timecode + loop + speed + optional volume + fit + settings
        const float rightStartX = std::max(centerX + centerClusterW + 8.0f, availW - rightClusterW);
        float rx = rightStartX;

        if (showTime) {
            ScopedFont mono(theme.fonts.mono);
            dl->AddText(
                ImVec2(std::floor(origin.x + rx), std::round(midY - timeTs.y * 0.5f)),
                ToU32(props.isPlaying ? p.textPrimary : p.textSecondary),
                props.timecode.data(),
                props.timecode.data() + props.timecode.size()
            );
            rx += timeTs.x + 12.0f;
        }

        ImGui::SetCursorPos(ImVec2(rx, 0.0f));
        const bool disablePlayback = props.disablePlaybackOptionsWhenEmpty && !props.hasMedia;
        if (disablePlayback) ImGui::BeginDisabled(true);

        IconButton({
            .id        = "loop",
            .icon      = Icon::Loop,
            .tooltip   = props.isLooping ? props.loopOnTip : props.loopOffTip,
            .active    = props.isLooping,
            .width     = btnW,
            .height    = barH,
            .iconColor = props.isLooping ? std::optional<ImVec4>(p.accentHover) : std::nullopt,
            .onClick   = props.onToggleLoop,
        });

        ImGui::SameLine(0.0f, gap);
        ImGui::SetNextItemWidth(speedW);
        const std::string speedLabel = std::format("{:.2g}x", props.playbackSpeed);
        if (ImGui::BeginCombo("##MediaSpeed", speedLabel.c_str(), ImGuiComboFlags_NoArrowButton)) {
            constexpr float speeds[] = { 0.25f, 0.5f, 0.75f, 1.0f, 1.25f, 1.5f, 2.0f };
            for (float spd : speeds) {
                const bool isSel = (std::abs(props.playbackSpeed - spd) < 0.01f);
                const std::string opt = std::format("{:.2g}x", spd);
                if (ImGui::Selectable(opt.c_str(), isSel)) {
                    if (props.onSpeedChange) props.onSpeedChange(spd);
                }
                if (isSel) ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }
        ShowItemTooltip(props.speedTip);

        if (disablePlayback) ImGui::EndDisabled();

        if (props.showVolume) {
            ImGui::SameLine(0.0f, 8.0f);
            const char* volIcon = (props.isMuted || props.volume <= 0.001f) ? Icon::VolumeMute : (props.volume < 0.5f ? Icon::VolumeDown : Icon::VolumeUp);

            IconButton({
                .id        = "mute",
                .icon      = volIcon,
                .tooltip   = props.isMuted ? keys.common.unmute : keys.common.mute,
                .active    = props.isMuted,
                .width     = btnW,
                .height    = barH,
                .iconColor = props.isMuted ? std::optional<ImVec4>(p.warning) : std::nullopt,
                .onClick   = props.onToggleMute,
            });

            ImGui::SameLine(0.0f, 4.0f);
            SliderFloat({
                .id       = "volume",
                .value    = props.isMuted ? 0.0f : (props.volume * 100.0f),
                .min      = 0.0f,
                .max      = 100.0f,
                .format   = "%.0f%%",
                .width    = volSliderW,
                .onChange = [&](float pct) { if (props.onVolumeChange) props.onVolumeChange(std::clamp(pct / 100.0f, 0.0f, 1.0f)); },
            });
        }

        ImGui::SameLine(0.0f, 8.0f);
        const bool disableFit = props.disableFitWhenEmpty && !props.hasMedia;
        if (disableFit) ImGui::BeginDisabled(true);

        IconButton({
            .id        = "fit",
            .icon      = Icon::FitView,
            .tooltip   = props.fitTip,
            .active    = props.fitActive,
            .width     = btnW,
            .height    = barH,
            .iconColor = props.fitActive ? std::optional<ImVec4>(p.accentHover) : std::nullopt,
            .onClick   = props.onFitClick,
        });

        if (disableFit) ImGui::EndDisabled();

        ImGui::SameLine(0.0f, gap);
        IconButton({
            .id      = "settings",
            .icon    = Icon::Cog,
            .tooltip = props.settingsTip,
            .width   = btnW,
            .height  = barH,
            .onClick = props.onSettingsClick,
        });

        ImGui::EndChild();
    }
}
