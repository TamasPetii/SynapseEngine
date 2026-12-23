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

#include "ViewportView.h"
#include "Editor/Widgets/Style/EditorTheme.h"
#include "Editor/Widgets/UiWidgets.h"
#include "Engine/Scene/DrawData/SceneDrawData.h"
#include "Engine/Vk/Image/ImageUtils.h"
#include <algorithm>
#include <array>
#include <utility>

namespace Syn
{
    ViewportView::ViewportView(ViewportConfig config)
        : _config(std::move(config)) {}

    void ViewportView::Draw(ViewportViewModel& vm) {
        const ViewportState& state = vm.GetState();

        UI::Window({
            .title   = _config.title,
            .id      = _config.id,
            .icon    = _config.icon,
            .padding = ImVec2(0.0f, 0.0f),
        }, [&] {
            auto onPick = [&](uint32_t px, uint32_t py, float u, float v) {
                vm.Dispatch(PickViewportIntent{ px, py, u, v });
            };
            auto onShortcut = [&](ImGuizmo::OPERATION op) {
                vm.Dispatch(ChangeGizmoOperationIntent{ op });
            };

            UI::ViewportCanvas({
                .texture             = state.textureId,
                .renderWidth         = state.renderWidth,
                .renderHeight        = state.renderHeight,
                .renderResolution    = state.renderResolution,
                .displayMode         = state.viewportDisplayMode,
                .unavailableText     = keys.viewport.target_unavailable,
                .gizmo               = {
                    .enabled         = _config.enableGizmo,
                    .hasTarget       = state.hasGizmoTarget,
                    .cameraView      = state.cameraView,
                    .cameraProj      = state.cameraProj,
                    .targetTransform = state.activeGizmoTransform,
                    .operation       = state.gizmoOperation,
                    .mode            = state.gizmoMode,
                    .useSnap         = state.useSnap,
                    .snapTranslate   = state.snapTranslate,
                    .snapAngle       = state.snapAngle,
                    .snapScale       = state.snapScale,
                    .onTransform     = [&](const glm::mat4& m) { vm.Dispatch(ApplyGizmoTransformIntent{ m }); },
                },
                .onResize            = [&](uint32_t w, uint32_t h) { vm.Dispatch(ResizeViewportIntent{ w, h }); },
                .onPick              = _config.enablePicking ? UI::UiFn<void(uint32_t, uint32_t, float, float)>(onPick) : UI::UiFn<void(uint32_t, uint32_t, float, float)>{},
                .onShortcutOperation = _config.enableGizmo ? UI::UiFn<void(ImGuizmo::OPERATION)>(onShortcut) : UI::UiFn<void(ImGuizmo::OPERATION)>{},
            }, [&](const UI::ViewportCanvasLayout& layout) {
                if (_config.showSettingsToolbar) DrawSettingsToolbar(vm, state, layout.panelPos, layout.panelSize);
                if (_config.showSimulationToolbar) DrawSimulationToolbar(vm, state, layout.panelPos, layout.panelSize);
            });
        });
    }

    void ViewportView::DrawSimulationToolbar(ViewportViewModel& vm, const ViewportState& state, ImVec2 startPos, ImVec2 size) {
        const auto& p = UI::GetTheme().palette;
        constexpr float toolbarW = 114.0f;
        constexpr float toolbarH = 42.0f;
        const ImVec2 barPos(startPos.x + (size.x - toolbarW) * 0.5f, startPos.y + 10.0f);

        UI::FloatingToolbar({
            .id        = "viewport.sim",
            .screenPos = barPos,
            .size      = ImVec2(toolbarW, toolbarH),
            .padding   = ImVec2(6.0f, 6.0f),
        }, [&] {
            const bool isPlaying = (state.simState == SimulationState::Playing);
            const bool isPaused = (state.simState == SimulationState::Paused);

            UI::IconButton({
                .id        = keys.common.play.id,
                .icon      = UI::Icon::Play,
                .tooltip   = keys.common.play,
                .width     = 30.0f,
                .height    = 30.0f,
                .iconColor = isPlaying ? std::optional<ImVec4>(p.success) : std::nullopt,
                .onClick   = [&] { vm.Dispatch(PlaySimulationIntent{}); },
            });

            UI::SameLine(6.0f);

            UI::IconButton({
                .id        = keys.common.pause.id,
                .icon      = UI::Icon::Pause,
                .tooltip   = keys.common.pause,
                .width     = 30.0f,
                .height    = 30.0f,
                .iconColor = isPaused ? std::optional<ImVec4>(p.warning) : std::nullopt,
                .onClick   = [&] { vm.Dispatch(PauseSimulationIntent{}); },
            });

            UI::SameLine(6.0f);

            UI::IconButton({
                .id      = keys.common.stop.id,
                .icon    = UI::Icon::Stop,
                .tooltip = keys.common.stop,
                .width   = 30.0f,
                .height  = 30.0f,
                .onClick = [&] { vm.Dispatch(StopSimulationIntent{}); },
            });
        });
    }

    void ViewportView::DrawSettingsToolbar(ViewportViewModel& vm, const ViewportState& state, ImVec2 startPos, ImVec2 size) {
        constexpr float toolbarW = 44.0f;
        const float toolbarH = _config.enableGizmo ? 114.0f : 78.0f;
        const ImVec2 barPos(startPos.x + size.x - toolbarW - 10.0f, startPos.y + 10.0f);

        UI::FloatingToolbar({
            .id        = "viewport.settings",
            .screenPos = barPos,
            .size      = ImVec2(toolbarW, toolbarH),
            .padding   = ImVec2(6.0f, 6.0f),
        }, [&] {
            if (_config.enableGizmo) {
                UI::IconButton({
                    .id      = keys.viewport.gizmo_tip.id,
                    .icon    = UI::Icon::ArrowsAlt,
                    .tooltip = keys.viewport.gizmo_tip,
                    .width   = 32.0f,
                    .height  = 30.0f,
                    .onClick = [&] { UI::OpenPopup(keys.viewport.gizmo_tip.id); },
                });
            }

            UI::IconButton({
                .id      = keys.viewport.image_tip.id,
                .icon    = UI::Icon::LayerGroup,
                .tooltip = keys.viewport.image_tip,
                .width   = 32.0f,
                .height  = 30.0f,
                .onClick = [&] { UI::OpenPopup(keys.viewport.image_tip.id); },
            });

            UI::IconButton({
                .id      = keys.viewport.debug_tip.id,
                .icon    = UI::Icon::Bug,
                .tooltip = keys.viewport.debug_tip,
                .width   = 32.0f,
                .height  = 30.0f,
                .onClick = [&] { UI::OpenPopup(keys.viewport.debug_tip.id); },
            });
        });

        if (_config.enableGizmo) DrawGizmoPopup(vm, state);
        DrawImagePopup(vm, state);
        DrawDebugPopup(vm, state);
    }

    void ViewportView::DrawGizmoPopup(ViewportViewModel& vm, const ViewportState& state) {
        static const std::array<UI::SegmentedTabOption<ViewportSelectionMode>, 2> selModeOptions{{
            { ViewportSelectionMode::Mesh,   keys.viewport.gizmo.mesh   },
            { ViewportSelectionMode::Entity, keys.viewport.gizmo.entity },
        }};

        static const std::array<UI::SegmentedTabOption<ImGuizmo::MODE>, 2> spaceOptions{{
            { ImGuizmo::LOCAL, keys.viewport.gizmo.local },
            { ImGuizmo::WORLD, keys.viewport.gizmo.world },
        }};

        static const std::array<UI::SegmentedTabOption<ImGuizmo::OPERATION>, 3> opOptions{{
            { ImGuizmo::TRANSLATE, keys.viewport.gizmo.translate },
            { ImGuizmo::ROTATE,    keys.viewport.gizmo.rotate    },
            { ImGuizmo::SCALE,     keys.viewport.gizmo.scale     },
        }};

        UI::Popup({
            .id    = keys.viewport.gizmo_tip.id,
            .width = 280.0f,
        }, [&] {
            if (_config.enableMeshSelectionMode) {
                UI::SectionHeader(keys.viewport.gizmo.selection_target);
                UI::SegmentedTabs<ViewportSelectionMode>({
                    .id       = keys.viewport.gizmo.selection_target.id,
                    .value    = state.selectionMode,
                    .height   = 28.0f,
                    .options  = selModeOptions,
                    .onChange = [&](ViewportSelectionMode m) { vm.Dispatch(ChangeSelectionModeIntent{ m }); },
                });
                UI::Space();
            }

            UI::SectionHeader(keys.viewport.gizmo.transform_space);
            UI::SegmentedTabs<ImGuizmo::MODE>({
                .id       = keys.viewport.gizmo.transform_space.id,
                .value    = state.gizmoMode,
                .height   = 28.0f,
                .options  = spaceOptions,
                .onChange = [&](ImGuizmo::MODE m) { vm.Dispatch(ChangeGizmoModeIntent{ m }); },
            });

            UI::Space();
            UI::SectionHeader(keys.viewport.gizmo.operation);
            UI::SegmentedTabs<ImGuizmo::OPERATION>({
                .id       = keys.viewport.gizmo.operation.id,
                .value    = state.gizmoOperation,
                .height   = 28.0f,
                .options  = opOptions,
                .onChange = [&](ImGuizmo::OPERATION op) { vm.Dispatch(ChangeGizmoOperationIntent{ op }); },
            });

            UI::Space();
            UI::SectionHeader(keys.viewport.gizmo.snapping);
            UI::Checkbox({
                .label    = keys.viewport.gizmo.enable_snapping,
                .value    = state.useSnap,
                .onChange = [&](bool v) { vm.Dispatch(ToggleSnapIntent{ v }); },
            });

            UI::Disabled(!state.useSnap, [&] {
                UI::PropertyGrid({
                    .id = keys.viewport.gizmo.snapping.id,
                }, [&](UI::PropertyScope& g) {
                    g.DragVec3({
                        .label    = keys.viewport.gizmo.translate,
                        .value    = state.snapTranslate,
                        .speed    = 0.1f,
                        .onChange = [&](glm::vec3 v) { vm.Dispatch(ChangeSnapTranslateIntent{ v }); },
                    });

                    g.DragFloat({
                        .label    = keys.viewport.gizmo.rotate,
                        .value    = state.snapAngle,
                        .speed    = 1.0f,
                        .onChange = [&](float v) { vm.Dispatch(ChangeSnapRotateIntent{ v }); },
                    });

                    g.DragFloat({
                        .label    = keys.viewport.gizmo.scale,
                        .value    = state.snapScale,
                        .speed    = 0.1f,
                        .onChange = [&](float v) { vm.Dispatch(ChangeSnapScaleIntent{ v }); },
                    });
                });
            });
        });
    }

    void ViewportView::DrawImagePopup(ViewportViewModel& vm, const ViewportState& state) {
        UI::Popup({
            .id = keys.viewport.image_tip.id,
        }, [&] {
            UI::ScrollChild(keys.viewport.image_tip.id, ImVec2(310.0f, 420.0f), [&] {
                auto drawTarget = [&](TextKey label, const std::string& group, const std::string& target, const std::string& view) {
                    const bool isActive = (state.currentTarget == target && state.currentView == view);
                    UI::RadioButton({
                        .label   = label,
                        .active  = isActive,
                        .onClick = [&] { vm.Dispatch(ChangeTargetIntent{ group, target, view }); },
                    });
                };

                auto drawMipTarget = [&](TextKey label, const std::string& target, const std::string& baseView, int& mipVal, int maxMip, bool matchByTargetOnly) {
                    mipVal = std::clamp(mipVal, 0, std::max(0, maxMip));
                    const std::string fullView = baseView + Vk::ImageViewNames::Mip + std::to_string(mipVal);
                    drawTarget(label, RenderTargetGroupNames::Main, target, fullView);

                    const bool isSelected = matchByTargetOnly
                        ? (state.currentTarget == target)
                        : state.currentView.contains(baseView);

                    if (isSelected && maxMip > 0) {
                        UI::SliderInt({
                            .id       = label.id,
                            .value    = mipVal,
                            .min      = 0,
                            .max      = maxMip,
                            .format   = "Mip %d",
                            .width    = 260.0f,
                            .onChange = [&](int nextMip) {
                                mipVal = nextMip;
                                const std::string nextView = baseView + Vk::ImageViewNames::Mip + std::to_string(mipVal);
                                vm.Dispatch(ChangeTargetIntent{ RenderTargetGroupNames::Main, target, nextView });
                            },
                        });
                    }
                };

                UI::SectionHeader(keys.viewport.image.viewport_scaling);
                UI::RadioButton({
                    .label   = keys.viewport.image.aspect_fit,
                    .active  = (state.viewportDisplayMode == ViewportDisplayMode::AspectFit),
                    .onClick = [&] { vm.Dispatch(ChangeViewportDisplayModeIntent{ ViewportDisplayMode::AspectFit }); },
                });
                UI::SameLine();
                UI::RadioButton({
                    .label   = keys.viewport.image.fill_viewport,
                    .active  = (state.viewportDisplayMode == ViewportDisplayMode::FillViewport),
                    .onClick = [&] { vm.Dispatch(ChangeViewportDisplayModeIntent{ ViewportDisplayMode::FillViewport }); },
                });

                UI::SectionHeader(keys.viewport.image.render_target);
                drawTarget(keys.viewport.image.main, RenderTargetGroupNames::Main, RenderTargetNames::Main, Vk::ImageViewNames::Default);

                UI::SectionHeader(keys.viewport.image.gbuffer_section);
                UI::Disabled(state.pipelineType != PipelineType::Deferred, [&] {
                    drawTarget(keys.viewport.image.color,             RenderTargetGroupNames::Main, RenderTargetNames::ColorMetallic,   RenderTargetViewNames::Color);
                    drawTarget(keys.viewport.image.metallic,          RenderTargetGroupNames::Main, RenderTargetNames::ColorMetallic,   RenderTargetViewNames::Metallic);
                    drawTarget(keys.viewport.image.normal,            RenderTargetGroupNames::Main, RenderTargetNames::NormalRoughness, RenderTargetViewNames::Normal);
                    drawTarget(keys.viewport.image.roughness,         RenderTargetGroupNames::Main, RenderTargetNames::NormalRoughness, RenderTargetViewNames::Roughness);
                    drawTarget(keys.viewport.image.emissive,          RenderTargetGroupNames::Main, RenderTargetNames::EmissiveAo,      RenderTargetViewNames::Emissive);
                    drawTarget(keys.viewport.image.ambient_occlusion, RenderTargetGroupNames::Main, RenderTargetNames::EmissiveAo,      RenderTargetViewNames::AmbientOcclusion);
                });
                drawTarget(keys.viewport.image.ssao, RenderTargetGroupNames::Main, RenderTargetNames::SsaoAo, Vk::ImageViewNames::Default);

                UI::SectionHeader(keys.viewport.image.wboit_section);
                drawTarget(keys.viewport.image.transparent_accum,  RenderTargetGroupNames::Main, RenderTargetNames::TransparentAccum,  Vk::ImageViewNames::Default);
                drawTarget(keys.viewport.image.transparent_reveal, RenderTargetGroupNames::Main, RenderTargetNames::TransparentReveal, Vk::ImageViewNames::Default);

                UI::SectionHeader(keys.viewport.image.mipchain_section);
                int maxMipIndex = 0;
                const uint32_t mipW = state.renderWidth > 0 ? state.renderWidth : state.width;
                const uint32_t mipH = state.renderHeight > 0 ? state.renderHeight : state.height;
                if (mipW > 0 && mipH > 0) maxMipIndex = std::max(0, static_cast<int>(Vk::ImageUtils::CalculateMipLevels(mipW, mipH)) - 1);

                drawMipTarget(keys.viewport.image.bloom,             RenderTargetNames::Bloom,        Vk::ImageViewNames::Default,                _bloomMip,    maxMipIndex, true);
                drawMipTarget(keys.viewport.image.depth_pyramid_max, RenderTargetNames::DepthPyramid, RenderTargetViewNames::DepthOpaqueMax,      _depthMipMax, maxMipIndex, false);
                drawMipTarget(keys.viewport.image.depth_pyramid_min, RenderTargetNames::DepthPyramid, RenderTargetViewNames::DepthTransparentMin, _depthMipMin, maxMipIndex, false);

                UI::SectionHeader(keys.viewport.image.shadows_section);
                drawTarget(keys.viewport.image.dir_depth_atlas, RenderTargetGroupNames::Main, RenderTargetNames::DirectionLightShadowAtlas,      Vk::ImageViewNames::Default);
                drawTarget(keys.viewport.image.dir_trans_color, RenderTargetGroupNames::Main, RenderTargetNames::DirectionLightShadowColorAtlas, RenderTargetViewNames::DirectionLightShadowTransparentColor);
                drawTarget(keys.viewport.image.dir_trans_depth, RenderTargetGroupNames::Main, RenderTargetNames::DirectionLightShadowColorAtlas, RenderTargetViewNames::DirectionLightShadowTransparentDepth);
                drawMipTarget(keys.viewport.image.dir_hzb_max,  RenderTargetNames::DirectionLightShadowDepthPyramid, RenderTargetViewNames::DirectionLightShadowDepthPyramidMax, _shadowHzbMaxMip, static_cast<int>(SHADOW_HIZ_MIP_LEVELS - 1), false);
                drawMipTarget(keys.viewport.image.dir_hzb_min,  RenderTargetNames::DirectionLightShadowDepthPyramid, RenderTargetViewNames::DirectionLightShadowDepthPyramidMin, _shadowHzbMinMip, static_cast<int>(SHADOW_HIZ_MIP_LEVELS - 1), false);

                drawTarget(keys.viewport.image.dir_static_depth_atlas, RenderTargetGroupNames::Main, RenderTargetNames::DirectionLightStaticShadowAtlas,      Vk::ImageViewNames::Default);
                drawTarget(keys.viewport.image.dir_static_trans_color, RenderTargetGroupNames::Main, RenderTargetNames::DirectionLightStaticShadowColorAtlas, RenderTargetViewNames::DirectionLightShadowTransparentColor);
                drawTarget(keys.viewport.image.dir_static_trans_depth, RenderTargetGroupNames::Main, RenderTargetNames::DirectionLightStaticShadowColorAtlas, RenderTargetViewNames::DirectionLightShadowTransparentDepth);

                drawMipTarget(keys.viewport.image.spot_hzb_max, RenderTargetNames::SpotLightShadowDepthPyramid, RenderTargetViewNames::SpotLightShadowDepthPyramidMax, _spotShadowHzbMaxMip, static_cast<int>(SPOT_SHADOW_HIZ_MIP_LEVELS - 1), false);
                drawMipTarget(keys.viewport.image.spot_hzb_min, RenderTargetNames::SpotLightShadowDepthPyramid, RenderTargetViewNames::SpotLightShadowDepthPyramidMin, _spotShadowHzbMinMip, static_cast<int>(SPOT_SHADOW_HIZ_MIP_LEVELS - 1), false);
                drawTarget(keys.viewport.image.spot_trans_color, RenderTargetGroupNames::Main, RenderTargetNames::SpotLightShadowColorAtlas, RenderTargetViewNames::SpotLightShadowTransparentColor);
                drawTarget(keys.viewport.image.spot_trans_depth, RenderTargetGroupNames::Main, RenderTargetNames::SpotLightShadowColorAtlas, RenderTargetViewNames::SpotLightShadowTransparentDepth);

                drawMipTarget(keys.viewport.image.point_hzb_max, RenderTargetNames::PointLightShadowDepthPyramid, RenderTargetViewNames::PointLightShadowDepthPyramidMax, _pointShadowHzbMaxMip, static_cast<int>(POINT_SHADOW_HIZ_MIP_LEVELS - 1), false);
                drawMipTarget(keys.viewport.image.point_hzb_min, RenderTargetNames::PointLightShadowDepthPyramid, RenderTargetViewNames::PointLightShadowDepthPyramidMin, _pointShadowHzbMinMip, static_cast<int>(POINT_SHADOW_HIZ_MIP_LEVELS - 1), false);
                drawTarget(keys.viewport.image.point_trans_color, RenderTargetGroupNames::Main, RenderTargetNames::PointLightShadowColorAtlas, RenderTargetViewNames::PointLightShadowTransparentColor);
                drawTarget(keys.viewport.image.point_trans_depth, RenderTargetGroupNames::Main, RenderTargetNames::PointLightShadowColorAtlas, RenderTargetViewNames::PointLightShadowTransparentDepth);

                drawTarget(keys.viewport.image.preview_atlas, RenderTargetGroupNames::Main, RenderTargetNames::PreviewAtlas, Vk::ImageViewNames::Default);
            });
        });
    }

    void ViewportView::DrawDebugPopup(ViewportViewModel& vm, const ViewportState& state) {
        static constexpr std::array<std::pair<TextKey, uint32_t>, 10> debugModes{{
            { keys.viewport.debug.entity_id,        0u },
            { keys.viewport.debug.pipeline_type,    1u },
            { keys.viewport.debug.lod_level,        2u },
            { keys.viewport.debug.mesh_index,       3u },
            { keys.viewport.debug.meshlet_index,    4u },
            { keys.viewport.debug.triangle_index,   5u },
            { keys.viewport.debug.all_combined,     6u },
            { keys.viewport.debug.material_type,    7u },
            { keys.viewport.debug.tile_slice_count, 8u },
            { keys.viewport.debug.tile_light_count, 9u },
        }};

        UI::Popup({
            .id = keys.viewport.debug_tip.id,
        }, [&] {
            UI::ScrollChild(keys.viewport.debug_tip.id, ImVec2(250.0f, 320.0f), [&] {
                UI::SectionHeader(keys.viewport.debug.section);

                UI::Checkbox({
                    .label    = keys.viewport.debug.enable,
                    .value    = state.enableDebugVisibility,
                    .onChange = [&](bool v) { vm.Dispatch(ToggleDebugVisibilityIntent{ v }); },
                });

                UI::Disabled(!state.enableDebugVisibility, [&] {
                    UI::SectionHeader(keys.viewport.debug.mode_section);

                    for (const auto& [labelKey, modeVal] : debugModes) {
                        UI::RadioButton({
                            .label   = labelKey,
                            .active  = (state.debugVisibilityMode == modeVal),
                            .onClick = [&] { vm.Dispatch(ChangeDebugVisibilityModeIntent{ modeVal }); },
                        });
                    }
                });
            });
        });
    }
}
