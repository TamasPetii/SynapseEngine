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
#include "Editor/Widgets/New/Controls/Button.h"
#include "Editor/Widgets/New/Controls/Numeric.h"
#include "Editor/Widgets/New/Controls/Select.h"
#include "Editor/Widgets/New/Controls/Text.h"
#include "Editor/Widgets/New/Core/UiContext.h"
#include "Editor/Localization/Generated/Keys.h"
#include <algorithm>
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
}
