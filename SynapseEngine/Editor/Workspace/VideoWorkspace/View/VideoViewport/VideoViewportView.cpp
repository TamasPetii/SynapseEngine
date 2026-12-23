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

#include "VideoViewportView.h"
#include "Editor/Widgets/New/UiWidgets.h"
#include <array>
#include <format>
#include <string>
#include <vector>

namespace Syn
{
    void VideoViewportView::Draw(VideoViewportViewModel& vm) {
        const VideoViewportState& state = vm.GetState();
        const bool hasVideo = (state.activeVideoId != INVALID_VIDEO_ID);

        UI::Window({
            .title   = keys.video.player.window,
            .id      = keys.video.player.window.id,
            .icon    = UI::Icon::Video,
            .padding = ImVec2(8.0f, 8.0f),
            .flags   = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse,
        }, [&] {
            if (hasVideo) {
                UI::OnWindowShortcut(ImGuiKey_Space, [&] { vm.Dispatch(VideoViewportTogglePlayIntent{}); });
                if (!state.isPlaying) {
                    UI::OnWindowShortcut(ImGuiKey_RightArrow, [&] { vm.Dispatch(VideoViewportStepFrameIntent{}); });
                }
            }

            std::vector<std::string> pills;
            if (hasVideo) {
                if (!state.extension.empty()) pills.push_back(state.extension);
                if (state.width > 0 && state.height > 0) pills.push_back(std::format("{}x{}", state.width, state.height));
                if (state.frameRate > 0.0) pills.push_back(std::format("{:.1f} fps", state.frameRate));
            }

            const std::string timecode = (state.duration > 0.0f)
                ? std::format("{} / {}", UI::FormatTimecode(state.currentTime), UI::FormatTimecode(state.duration))
                : UI::FormatTimecode(state.currentTime);
            const std::string backTip = std::vformat(LanguageManager::Instance().Get(keys.video.player.skip_back_fmt), std::make_format_args(_skipStepSeconds));
            const std::string fwdTip = std::vformat(LanguageManager::Instance().Get(keys.video.player.skip_forward_fmt), std::make_format_args(_skipStepSeconds));
            const bool isFill = (_fitMode == VideoDisplayFitMode::FillViewport);

            UI::MediaPlayerHeader({
                .id                              = keys.video.player.window.id,
                .hasMedia                        = hasVideo,
                .mediaIcon                       = UI::Icon::Film,
                .title                           = state.videoName.empty() ? UI::UiText(keys.video.player.default_title) : UI::Raw(state.videoName),
                .emptyTitle                      = keys.video.player.no_selection,
                .metaPills                       = pills,
                .timecode                        = timecode,
                .isPlaying                       = state.isPlaying,
                .isLooping                       = state.isLooping,
                .playbackSpeed                   = state.playbackSpeed,
                .disablePlaybackOptionsWhenEmpty = true,
                .fitActive                       = isFill,
                .jumpStartTip                    = keys.video.player.jump_start_tip,
                .skipBackTip                     = UI::Raw(backTip),
                .playTip                         = keys.video.player.play_tip,
                .pauseTip                        = keys.video.player.pause_tip,
                .stopTip                         = keys.video.player.stop_tip,
                .skipForwardTip                  = UI::Raw(fwdTip),
                .endActionTip                    = keys.video.player.step_frame_tip,
                .loopOnTip                       = keys.video.player.loop_on_tip,
                .loopOffTip                      = keys.video.player.loop_off_tip,
                .speedTip                        = keys.video.player.speed_tip,
                .fitTip                          = isFill ? keys.video.player.switch_aspect_fit_tip : keys.video.player.switch_fill_tip,
                .settingsTip                     = keys.video.player.settings_tip,
                .onJumpStart                     = [&] { vm.Dispatch(VideoViewportSeekIntent{ 0.0f }); },
                .onSkipBack                      = [&] { vm.Dispatch(VideoViewportSkipIntent{ -_skipStepSeconds }); },
                .onTogglePlay                    = [&] { vm.Dispatch(VideoViewportTogglePlayIntent{}); },
                .onStop                          = [&] { vm.Dispatch(VideoViewportStopIntent{}); },
                .onSkipForward                   = [&] { vm.Dispatch(VideoViewportSkipIntent{ _skipStepSeconds }); },
                .onEndAction                     = [&] { vm.Dispatch(VideoViewportStepFrameIntent{}); },
                .onToggleLoop                    = [&] { vm.Dispatch(VideoViewportToggleLoopIntent{}); },
                .onSpeedChange                   = [&](float spd) { vm.Dispatch(VideoViewportSetSpeedIntent{ spd }); },
                .onFitClick                      = [&] { _fitMode = isFill ? VideoDisplayFitMode::AspectFit : VideoDisplayFitMode::FillViewport; },
                .onSettingsClick                 = [&] { UI::OpenPopup(keys.video.player.settings_title.id); },
            });

            DrawSettingsPopup();
            UI::Space();

            UI::Card({
                .title = keys.video.player.playback_card,
                .id    = keys.video.player.playback_card.id,
                .icon  = UI::Icon::Film,
            }, [&] {
                const float areaH = UI::RemainingHeight(12.0f, 140.0f);

                UI::InsetPanel({
                    .id      = keys.video.player.playback_card.id,
                    .size    = ImVec2(0.0f, areaH),
                    .padding = ImVec2(0.0f, 0.0f),
                    .flags   = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse,
                }, [&] {
                    if (!hasVideo) {
                        UI::EmptyState({
                            .icon  = UI::Icon::Video,
                            .title = keys.video.player.empty,
                        });
                        return;
                    }

                    UI::VideoStage({
                        .id                = keys.video.player.playback_card.id,
                        .height            = areaH,
                        .frame             = state.frameHandle,
                        .width             = state.width,
                        .heightPx          = state.height,
                        .frameRate         = state.frameRate,
                        .decodedFrameIndex = state.decodedFrameIndex,
                        .currentTime       = state.currentTime,
                        .duration          = state.duration,
                        .fillViewport      = isFill,
                        .showSafeGuides    = _showSafeGuides,
                        .showFrameHud      = _showFrameHud,
                        .canSeek           = (state.duration > 0.0f && !state.isNetworkStream),
                        .decodingText      = keys.video.player.decoding,
                        .onSeek            = [&](float t) { vm.Dispatch(VideoViewportSeekIntent{ t }); },
                        .onDoubleClick     = [&] { vm.Dispatch(VideoViewportTogglePlayIntent{}); },
                    });
                });
            });
        });
    }

    void VideoViewportView::DrawSettingsPopup() {
        UI::Popup({
            .id      = keys.video.player.settings_title.id,
            .width   = 260.0f,
            .padding = ImVec2(10.0f, 9.0f),
        }, [&] {
            UI::Text({
                .text     = keys.video.player.settings_title,
                .tone     = UI::TextTone::Primary,
                .semiBold = true,
            });
            UI::Divider();

            UI::Text({
                .text = keys.video.player.viewport_scaling,
                .tone = UI::TextTone::Secondary,
            });

            static const std::array<UI::SegmentedTabOption<VideoDisplayFitMode>, 2> fitOptions{{
                { VideoDisplayFitMode::AspectFit,    keys.video.player.aspect_fit },
                { VideoDisplayFitMode::FillViewport, keys.video.player.fill       },
            }};

            UI::SegmentedTabs<VideoDisplayFitMode>({
                .id       = keys.video.player.viewport_scaling.id,
                .value    = _fitMode,
                .height   = 26.0f,
                .options  = fitOptions,
                .onChange = [&](VideoDisplayFitMode mode) { _fitMode = mode; },
            });

            UI::Space();

            UI::Text({
                .text = keys.video.player.skip_step,
                .tone = UI::TextTone::Secondary,
            });

            static const std::array<UI::SegmentedTabOption<float>, 3> skipOptions{{
                { 1.0f,  UI::Raw("1s")  },
                { 5.0f,  UI::Raw("5s")  },
                { 10.0f, UI::Raw("10s") },
            }};

            UI::SegmentedTabs<float>({
                .id       = keys.video.player.skip_step.id,
                .value    = _skipStepSeconds,
                .height   = 24.0f,
                .options  = skipOptions,
                .onChange = [&](float step) { _skipStepSeconds = step; },
            });

            UI::Divider();

            UI::ToggleSwitch({
                .label = keys.video.player.frame_hud,
                .bind  = &_showFrameHud,
            });

            UI::Space();

            UI::ToggleSwitch({
                .label = keys.video.player.safe_guides,
                .bind  = &_showSafeGuides,
            });
        });
    }
}
