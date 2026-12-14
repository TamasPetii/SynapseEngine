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
#include "Engine/Vk/Image/ImageUtils.h"
#include "Editor/Manager/EditorIcons.h"
#include <ImGuizmo.h>
#include <imgui.h>
#include <imgui_internal.h>
#include <glm/gtc/type_ptr.hpp>
#include "Engine/Scene/DrawData/SceneDrawData.h"

namespace Syn {

    void ViewportView::Draw(ViewportViewModel& vm) {
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2{ 0, 0 });

        ImGui::Begin(SYN_ICON_GAMEPAD " Viewport", nullptr);

        ViewportState state = vm.GetState();

        ImVec2 viewportPanelSize = ImGui::GetContentRegionAvail();
        uint32_t currentWidth = static_cast<uint32_t>(std::max(0.0f, viewportPanelSize.x));
        uint32_t currentHeight = static_cast<uint32_t>(std::max(0.0f, viewportPanelSize.y));

        auto [expectedRenderW, expectedRenderH] = ResolveRenderResolution(state.renderResolution, currentWidth, currentHeight);
        bool isResizing = (expectedRenderW > 0 && expectedRenderH > 0 && (expectedRenderW != state.renderWidth || expectedRenderH != state.renderHeight));

        vm.Dispatch(ResizeViewportIntent{ currentWidth, currentHeight });

        ImVec2 panelStartPos = ImGui::GetCursorScreenPos();

        if (viewportPanelSize.x <= 0.0f) viewportPanelSize.x = 1.0f;
        if (viewportPanelSize.y <= 0.0f) viewportPanelSize.y = 1.0f;

        ImVec2 displayStartPos = panelStartPos;
        ImVec2 displaySize = viewportPanelSize;

        if (state.viewportDisplayMode == ViewportDisplayMode::AspectFit && state.renderWidth > 0 && state.renderHeight > 0) {
            float targetAspect = static_cast<float>(state.renderWidth) / static_cast<float>(state.renderHeight);
            float panelAspect = viewportPanelSize.x / viewportPanelSize.y;

            if (panelAspect > targetAspect) {
                displaySize.y = viewportPanelSize.y;
                displaySize.x = viewportPanelSize.y * targetAspect;
                displayStartPos.x += (viewportPanelSize.x - displaySize.x) * 0.5f;
            } else {
                displaySize.x = viewportPanelSize.x;
                displaySize.y = viewportPanelSize.x / targetAspect;
                displayStartPos.y += (viewportPanelSize.y - displaySize.y) * 0.5f;
            }
        }

        // Fill black letterbox/pillarbox backdrop
        ImGui::GetWindowDrawList()->AddRectFilled(
            panelStartPos,
            ImVec2(panelStartPos.x + viewportPanelSize.x, panelStartPos.y + viewportPanelSize.y),
            IM_COL32(0, 0, 0, 255)
        );

        ImGui::SetCursorScreenPos(displayStartPos);

        if (state.textureId && !isResizing) {
            bool isOneToOne = (static_cast<uint32_t>(displaySize.x) == state.renderWidth
                            && static_cast<uint32_t>(displaySize.y) == state.renderHeight);
            if (isOneToOne) {
                ImGui::GetWindowDrawList()->AddCallback(ImGui::GetPlatformIO().DrawCallback_SetSamplerNearest, nullptr);
                ImGui::Image(state.textureId, displaySize);
                ImGui::GetWindowDrawList()->AddCallback(ImGui::GetPlatformIO().DrawCallback_SetSamplerLinear, nullptr);
            } else {
                ImGui::Image(state.textureId, displaySize);
            }
        }
        else {
            ImGui::Dummy(displaySize);
            if (!isResizing && !state.textureId && state.renderWidth > 0 && state.renderHeight > 0) {
                const char* msg = "Render target unavailable in current pipeline";
                ImVec2 textSize = ImGui::CalcTextSize(msg);
                ImGui::GetWindowDrawList()->AddText(
                    ImVec2(panelStartPos.x + (viewportPanelSize.x - textSize.x) * 0.5f,
                           panelStartPos.y + (viewportPanelSize.y - textSize.y) * 0.5f),
                    IM_COL32(180, 180, 180, 255),
                    msg
                );
            }
        }

        bool isImageHovered = ImGui::IsItemHovered();

        RenderFloatingToolbar(vm, state, panelStartPos, viewportPanelSize);
        RenderSimulationToolbar(vm, state, panelStartPos, viewportPanelSize);

        DrawGizmo(vm, state, displayStartPos, displaySize);

        if (!ImGuizmo::IsUsing()) {

            if (isImageHovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !ImGuizmo::IsOver() && !ImGui::IsAnyItemHovered()) {
                ImVec2 mousePos = ImGui::GetMousePos();
                if (displaySize.x > 0.0f && displaySize.y > 0.0f && state.renderWidth > 0 && state.renderHeight > 0) {
                    float relX = (mousePos.x - displayStartPos.x) / displaySize.x;
                    float relY = (mousePos.y - displayStartPos.y) / displaySize.y;
                    if (relX >= 0.0f && relX < 1.0f && relY >= 0.0f && relY < 1.0f) {
                        uint32_t x = static_cast<uint32_t>(relX * static_cast<float>(state.renderWidth));
                        uint32_t y = static_cast<uint32_t>(relY * static_cast<float>(state.renderHeight));
                        vm.Dispatch(PickEntityIntent{ x, y });
                    }
                }
            }

            if (isImageHovered && ImGui::IsMouseDown(ImGuiMouseButton_Right)) {
                
            }
        }

        HandleShortcuts(vm);

        ImGui::End();
        ImGui::PopStyleVar();
    }

    void ViewportView::RenderSimulationToolbar(ViewportViewModel& vm, const ViewportState& state, ImVec2 startPos, ImVec2 size) {
        float toolbarWidth = 110.0f;
        float toolbarHeight = 40.0f;

        ImGui::SetCursorScreenPos(ImVec2(startPos.x + (size.x - toolbarWidth) * 0.5f, startPos.y + 8.0f));

        ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.1f, 0.1f, 0.1f, 0.85f));
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 6.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 6.0f));

        if (ImGui::BeginChild("##SimulationToolbar", ImVec2(toolbarWidth, toolbarHeight), ImGuiChildFlags_AlwaysUseWindowPadding, ImGuiWindowFlags_NoScrollbar)) {

            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(4.0f, 6.0f));

            if (state.simState == SimulationState::Playing)
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.3f, 0.9f, 0.3f, 1.0f));

            if (ImGui::Button(SYN_ICON_PLAY, ImVec2(26, 28))) 
                vm.Dispatch(PlaySimulationIntent{});

            if (state.simState == SimulationState::Playing) 
                ImGui::PopStyleColor();

            if (ImGui::IsItemHovered()) ImGui::SetTooltip("Play");

            ImGui::SameLine();

            if (state.simState == SimulationState::Paused)
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.9f, 0.8f, 0.2f, 1.0f));

            if (ImGui::Button(SYN_ICON_PAUSE, ImVec2(26, 28))) 
                vm.Dispatch(PauseSimulationIntent{});

            if (state.simState == SimulationState::Paused) 
                ImGui::PopStyleColor();

            if (ImGui::IsItemHovered()) ImGui::SetTooltip("Pause");

            ImGui::SameLine();

            if (ImGui::Button(SYN_ICON_STOP, ImVec2(26, 28))) 
                vm.Dispatch(StopSimulationIntent{});
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("Stop");

            ImGui::PopStyleVar();
            ImGui::PopStyleColor();
        }
        ImGui::EndChild();

        ImGui::PopStyleVar(2);
        ImGui::PopStyleColor();
    }

    void ViewportView::RenderFloatingToolbar(ViewportViewModel& vm, const ViewportState& state, ImVec2 startPos, ImVec2 size) {
        float toolbarWidth = 40.0f;
        float toolbarHeight = 110.0f;

        ImGui::SetCursorScreenPos(ImVec2(startPos.x + size.x - toolbarWidth - 8.0f, startPos.y + 8.0f));

        ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.1f, 0.1f, 0.1f, 0.85f));
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 6.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(4.0f, 6.0f));

        if (ImGui::BeginChild("##FloatingToolbar", ImVec2(toolbarWidth, toolbarHeight), ImGuiChildFlags_AlwaysUseWindowPadding, ImGuiWindowFlags_NoScrollbar)) {

            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(4.0f, 6.0f));

            if (ImGui::Button(SYN_ICON_ARROWS_ALT, ImVec2(32, 28))) ImGui::OpenPopup("GizmoPopup");
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("Gizmo Settings");

            if (ImGui::Button(SYN_ICON_LAYER_GROUP, ImVec2(32, 28))) ImGui::OpenPopup("ImagePopup");
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("Render Targets & View Modes");

            if (ImGui::Button(SYN_ICON_BUG, ImVec2(32, 28))) ImGui::OpenPopup("DebugPopup");
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("Debug Visibility");

            ImGui::PopStyleVar();
            ImGui::PopStyleColor();

            DrawGizmoPopup(vm, state);
            DrawImagePopup(vm, state);
            DrawDebugPopup(vm, state);
        }
        ImGui::EndChild();

        ImGui::PopStyleVar(2);
        ImGui::PopStyleColor();
    }

    void ViewportView::DrawGizmoPopup(ViewportViewModel& vm, const ViewportState& state) {
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));
        if (ImGui::BeginPopup("GizmoPopup")) {
            if (ImGui::BeginChild("##GizmoWindow", ImVec2(240, 210), false)) {

                ImGui::SeparatorText("Operation");

                int mode = static_cast<int>(state.gizmoMode);
                if (ImGui::RadioButton("Local##Gizmo", &mode, ImGuizmo::LOCAL))
                    vm.Dispatch(ChangeGizmoModeIntent{ ImGuizmo::LOCAL });

                ImGui::SameLine();
                if (ImGui::RadioButton("World##Gizmo", &mode, ImGuizmo::WORLD))
                    vm.Dispatch(ChangeGizmoModeIntent{ ImGuizmo::WORLD });

                int op = static_cast<int>(state.gizmoOperation);
                if (ImGui::RadioButton("Translate##Gizmo", &op, ImGuizmo::TRANSLATE))
                    vm.Dispatch(ChangeGizmoOperationIntent{ ImGuizmo::TRANSLATE });
                ImGui::SameLine();
                if (ImGui::RadioButton("Rotate##Gizmo", &op, ImGuizmo::ROTATE))
                    vm.Dispatch(ChangeGizmoOperationIntent{ ImGuizmo::ROTATE });
                ImGui::SameLine();
                if (ImGui::RadioButton("Scale##Gizmo", &op, ImGuizmo::SCALE))
                    vm.Dispatch(ChangeGizmoOperationIntent{ ImGuizmo::SCALE });

                ImGui::SeparatorText("Snapping");

                bool snap = state.useSnap;
                if (ImGui::Checkbox("Enable##Snap", &snap))
                    vm.Dispatch(ToggleSnapIntent{ snap });

                glm::vec3 snapTrans = state.snapTranslate;
                if (ImGui::DragFloat3("Translate##Snap", glm::value_ptr(snapTrans), 0.1f))
                    vm.Dispatch(ChangeSnapTranslateIntent{ snapTrans });

                float snapRot = state.snapAngle;
                if (ImGui::DragFloat("Rotate##Snap", &snapRot, 1.0f))
                    vm.Dispatch(ChangeSnapRotateIntent{ snapRot });

                float snapScl = state.snapScale;
                if (ImGui::DragFloat("Scale##Snap", &snapScl, 0.1f))
                    vm.Dispatch(ChangeSnapScaleIntent{ snapScl });

            }
            ImGui::EndChild();
            ImGui::EndPopup();
        }
        ImGui::PopStyleVar();
    }

    void ViewportView::DrawImagePopup(ViewportViewModel& vm, const ViewportState& state) {
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));
        if (ImGui::BeginPopup("ImagePopup")) {
            if (ImGui::BeginChild("##ViewportImage", ImVec2(280, 380), false)) {

                auto RadioButton = [&](const char* label, const std::string& group, const std::string& target, const std::string& view) {
                    bool isActive = (state.currentTarget == target && state.currentView == view);
                    if (ImGui::RadioButton(label, isActive)) {
                        vm.Dispatch(ChangeTargetIntent{ group, target, view });
                    }
                    return isActive;
                    };

                ImGui::SeparatorText("Viewport Scaling");
                int displayMode = static_cast<int>(state.viewportDisplayMode);
                if (ImGui::RadioButton("Aspect Fit##ViewportScale", &displayMode, static_cast<int>(ViewportDisplayMode::AspectFit))) {
                    vm.Dispatch(ChangeViewportDisplayModeIntent{ ViewportDisplayMode::AspectFit });
                }
                ImGui::SameLine();
                if (ImGui::RadioButton("Fill Viewport##ViewportScale", &displayMode, static_cast<int>(ViewportDisplayMode::FillViewport))) {
                    vm.Dispatch(ChangeViewportDisplayModeIntent{ ViewportDisplayMode::FillViewport });
                }

                ImGui::SeparatorText("Render Target");
                RadioButton("Main", RenderTargetGroupNames::Main, RenderTargetNames::Main, Vk::ImageViewNames::Default);

                ImGui::SeparatorText("GBuffer Textures");

                const bool hasGBuffer = (state.pipelineType == PipelineType::Deferred);
                ImGui::BeginDisabled(!hasGBuffer);
                RadioButton("Color", RenderTargetGroupNames::Main, RenderTargetNames::ColorMetallic, RenderTargetViewNames::Color);
                RadioButton("Metallic", RenderTargetGroupNames::Main, RenderTargetNames::ColorMetallic, RenderTargetViewNames::Metallic);
                RadioButton("Normal", RenderTargetGroupNames::Main, RenderTargetNames::NormalRoughness, RenderTargetViewNames::Normal);
                RadioButton("Roughness", RenderTargetGroupNames::Main, RenderTargetNames::NormalRoughness, RenderTargetViewNames::Roughness);
                RadioButton("Emissive", RenderTargetGroupNames::Main, RenderTargetNames::EmissiveAo, RenderTargetViewNames::Emissive);
                RadioButton("Ambient Occlusion", RenderTargetGroupNames::Main, RenderTargetNames::EmissiveAo, RenderTargetViewNames::AmbientOcclusion);
                ImGui::EndDisabled();
                RadioButton("Ssao", RenderTargetGroupNames::Main, RenderTargetNames::SsaoAo, Vk::ImageViewNames::Default);

                ImGui::SeparatorText("Wboit Textures");

                RadioButton("Transparent Accum", RenderTargetGroupNames::Main, RenderTargetNames::TransparentAccum, Vk::ImageViewNames::Default);
                RadioButton("Transparent Reveal", RenderTargetGroupNames::Main, RenderTargetNames::TransparentReveal, Vk::ImageViewNames::Default);

                ImGui::SeparatorText("Mipchain Textures");

                int maxMipIndex = 0;
                uint32_t mipW = state.renderWidth > 0 ? state.renderWidth : state.width;
                uint32_t mipH = state.renderHeight > 0 ? state.renderHeight : state.height;
                if (mipW > 0 && mipH > 0) {
                    maxMipIndex = static_cast<int>(Vk::ImageUtils::CalculateMipLevels(mipW, mipH)) - 1;
                    maxMipIndex = std::max(0, maxMipIndex);
                }

                static int bloomMip = 0;
                bloomMip = std::min(bloomMip, maxMipIndex);
                std::string bloomView = std::string(Vk::ImageViewNames::Default) + Vk::ImageViewNames::Mip + std::to_string(bloomMip);
                RadioButton("Bloom", RenderTargetGroupNames::Main, RenderTargetNames::Bloom, bloomView);

                if (state.currentTarget == RenderTargetNames::Bloom) {
                    ImGui::Indent();
                    if (ImGui::SliderInt("Mip##Bloom", &bloomMip, 0, maxMipIndex)) {
                        bloomView = std::string(Vk::ImageViewNames::Default) + Vk::ImageViewNames::Mip + std::to_string(bloomMip);
                        vm.Dispatch(ChangeTargetIntent{ RenderTargetGroupNames::Main, RenderTargetNames::Bloom, bloomView });
                    }
                    ImGui::Unindent();
                }

                static int depthMipMax = 0;
                depthMipMax = std::min(depthMipMax, maxMipIndex);
                std::string depthMaxView = std::string(RenderTargetViewNames::DepthOpaqueMax) + Vk::ImageViewNames::Mip + std::to_string(depthMipMax);
                RadioButton("Depth Pyramid Max", RenderTargetGroupNames::Main, RenderTargetNames::DepthPyramid, depthMaxView);

                if (state.currentView.contains(RenderTargetViewNames::DepthOpaqueMax)) {
                    ImGui::Indent();
                    if (ImGui::SliderInt("Mip##DepthMax", &depthMipMax, 0, maxMipIndex)) {
                        depthMaxView = std::string(RenderTargetViewNames::DepthOpaqueMax) + Vk::ImageViewNames::Mip + std::to_string(depthMipMax);
                        vm.Dispatch(ChangeTargetIntent{ RenderTargetGroupNames::Main, RenderTargetNames::DepthPyramid, depthMaxView });
                    }
                    ImGui::Unindent();
                }

                static int depthMipMin = 0;
                depthMipMin = std::min(depthMipMin, maxMipIndex);
                std::string depthMinView = std::string(RenderTargetViewNames::DepthTransparentMin) + Vk::ImageViewNames::Mip + std::to_string(depthMipMin);
                RadioButton("Depth Pyramid Min", RenderTargetGroupNames::Main, RenderTargetNames::DepthPyramid, depthMinView);

                if (state.currentView.contains(RenderTargetViewNames::DepthTransparentMin)) {
                    ImGui::Indent();
                    if (ImGui::SliderInt("Mip##DepthMin", &depthMipMin, 0, maxMipIndex)) {
                        depthMinView = std::string(RenderTargetViewNames::DepthTransparentMin) + Vk::ImageViewNames::Mip + std::to_string(depthMipMin);
                        vm.Dispatch(ChangeTargetIntent{ RenderTargetGroupNames::Main, RenderTargetNames::DepthPyramid, depthMinView });
                    }
                    ImGui::Unindent();
                }

                ImGui::SeparatorText("Shadow Passes");

                static int shadowHzbMaxMip = 0;
                shadowHzbMaxMip = std::clamp(shadowHzbMaxMip, 0, int(SHADOW_HIZ_MIP_LEVELS - 1));
                std::string shadowMaxBaseView = RenderTargetViewNames::DirectionLightShadowDepthPyramidMax;
                std::string shadowMaxView = shadowMaxBaseView + Vk::ImageViewNames::Mip + std::to_string(shadowHzbMaxMip);

                RadioButton("DirLight Depth Atlas", RenderTargetGroupNames::Main, RenderTargetNames::DirectionLightShadowAtlas, Vk::ImageViewNames::Default);
                RadioButton("DirLight Trans Color", RenderTargetGroupNames::Main, RenderTargetNames::DirectionLightShadowColorAtlas, RenderTargetViewNames::DirectionLightShadowTransparentColor);
                RadioButton("DirLight Trans Depth", RenderTargetGroupNames::Main, RenderTargetNames::DirectionLightShadowColorAtlas, RenderTargetViewNames::DirectionLightShadowTransparentDepth);

                RadioButton("DirLight HZB Max (R)", RenderTargetGroupNames::Main, RenderTargetNames::DirectionLightShadowDepthPyramid, shadowMaxView);

                if (state.currentView.contains(shadowMaxBaseView)) {
                    ImGui::Indent();
                    if (ImGui::SliderInt("Mip##ShadowHzbMax", &shadowHzbMaxMip, 0, SHADOW_HIZ_MIP_LEVELS - 1)) {
                        shadowMaxView = shadowMaxBaseView + Vk::ImageViewNames::Mip + std::to_string(shadowHzbMaxMip);
                        vm.Dispatch(ChangeTargetIntent{ RenderTargetGroupNames::Main, RenderTargetNames::DirectionLightShadowDepthPyramid, shadowMaxView });
                    }
                    ImGui::Unindent();
                }

                static int shadowHzbMinMip = 0;
                shadowHzbMinMip = std::clamp(shadowHzbMinMip, 0, int(SHADOW_HIZ_MIP_LEVELS - 1));
                std::string shadowMinBaseView = RenderTargetViewNames::DirectionLightShadowDepthPyramidMin;
                std::string shadowMinView = shadowMinBaseView + Vk::ImageViewNames::Mip + std::to_string(shadowHzbMinMip);

                RadioButton("DirLight HZB Min (G)", RenderTargetGroupNames::Main, RenderTargetNames::DirectionLightShadowDepthPyramid, shadowMinView);

                if (state.currentView.contains(shadowMinBaseView)) {
                    ImGui::Indent();
                    if (ImGui::SliderInt("Mip##ShadowHzbMin", &shadowHzbMinMip, 0, SHADOW_HIZ_MIP_LEVELS - 1)) {
                        shadowMinView = shadowMinBaseView + Vk::ImageViewNames::Mip + std::to_string(shadowHzbMinMip);
                        vm.Dispatch(ChangeTargetIntent{ RenderTargetGroupNames::Main, RenderTargetNames::DirectionLightShadowDepthPyramid, shadowMinView });
                    }
                    ImGui::Unindent();
                }

                RadioButton("DirLight Static Depth Atlas", RenderTargetGroupNames::Main, RenderTargetNames::DirectionLightStaticShadowAtlas, Vk::ImageViewNames::Default);
                RadioButton("DirLight Static Trans Color", RenderTargetGroupNames::Main, RenderTargetNames::DirectionLightStaticShadowColorAtlas, RenderTargetViewNames::DirectionLightShadowTransparentColor);
                RadioButton("DirLight Static Trans Depth", RenderTargetGroupNames::Main, RenderTargetNames::DirectionLightStaticShadowColorAtlas, RenderTargetViewNames::DirectionLightShadowTransparentDepth);
                
                static int spotShadowHzbMaxMip = 0;
                spotShadowHzbMaxMip = std::clamp(spotShadowHzbMaxMip, 0, int(SPOT_SHADOW_HIZ_MIP_LEVELS - 1));
                std::string spotShadowMaxBaseView = RenderTargetViewNames::SpotLightShadowDepthPyramidMax;
                std::string spotShadowMaxView = spotShadowMaxBaseView + Vk::ImageViewNames::Mip + std::to_string(spotShadowHzbMaxMip);

                RadioButton("SpotLight HZB Max (R)", RenderTargetGroupNames::Main, RenderTargetNames::SpotLightShadowDepthPyramid, spotShadowMaxView);

                if (state.currentView.contains(spotShadowMaxBaseView)) {
                    ImGui::Indent();
                    if (ImGui::SliderInt("Mip##SpotShadowHzbMax", &spotShadowHzbMaxMip, 0, SPOT_SHADOW_HIZ_MIP_LEVELS - 1)) {
                        spotShadowMaxView = spotShadowMaxBaseView + Vk::ImageViewNames::Mip + std::to_string(spotShadowHzbMaxMip);
                        vm.Dispatch(ChangeTargetIntent{ RenderTargetGroupNames::Main, RenderTargetNames::SpotLightShadowDepthPyramid, spotShadowMaxView });
                    }
                    ImGui::Unindent();
                }

                static int spotShadowHzbMinMip = 0;
                spotShadowHzbMinMip = std::clamp(spotShadowHzbMinMip, 0, int(SPOT_SHADOW_HIZ_MIP_LEVELS - 1));
                std::string spotShadowMinBaseView = RenderTargetViewNames::SpotLightShadowDepthPyramidMin;
                std::string spotShadowMinView = spotShadowMinBaseView + Vk::ImageViewNames::Mip + std::to_string(spotShadowHzbMinMip);

                RadioButton("SpotLight HZB Min (G)", RenderTargetGroupNames::Main, RenderTargetNames::SpotLightShadowDepthPyramid, spotShadowMinView);

                if (state.currentView.contains(spotShadowMinBaseView)) {
                    ImGui::Indent();
                    if (ImGui::SliderInt("Mip##SpotShadowHzbMin", &spotShadowHzbMinMip, 0, SPOT_SHADOW_HIZ_MIP_LEVELS - 1)) {
                        spotShadowMinView = spotShadowMinBaseView + Vk::ImageViewNames::Mip + std::to_string(spotShadowHzbMinMip);
                        vm.Dispatch(ChangeTargetIntent{ RenderTargetGroupNames::Main, RenderTargetNames::SpotLightShadowDepthPyramid, spotShadowMinView });
                    }
                    ImGui::Unindent();
                }

                RadioButton("SpotLight Trans Color", RenderTargetGroupNames::Main, RenderTargetNames::SpotLightShadowColorAtlas, RenderTargetViewNames::SpotLightShadowTransparentColor);
                RadioButton("SpotLight Trans Depth", RenderTargetGroupNames::Main, RenderTargetNames::SpotLightShadowColorAtlas, RenderTargetViewNames::SpotLightShadowTransparentDepth);
                static int pointShadowHzbMaxMip = 0;
                pointShadowHzbMaxMip = std::clamp(pointShadowHzbMaxMip, 0, int(POINT_SHADOW_HIZ_MIP_LEVELS - 1));
                std::string pointShadowMaxBaseView = RenderTargetViewNames::PointLightShadowDepthPyramidMax;
                std::string pointShadowMaxView = pointShadowMaxBaseView + Vk::ImageViewNames::Mip + std::to_string(pointShadowHzbMaxMip);

                RadioButton("PointLight HZB Max (R)", RenderTargetGroupNames::Main, RenderTargetNames::PointLightShadowDepthPyramid, pointShadowMaxView);
                if (state.currentView.contains(pointShadowMaxBaseView)) {
                    ImGui::Indent();
                    if (ImGui::SliderInt("Mip##PointShadowHzbMax", &pointShadowHzbMaxMip, 0, POINT_SHADOW_HIZ_MIP_LEVELS - 1)) {
                        pointShadowMaxView = pointShadowMaxBaseView + Vk::ImageViewNames::Mip + std::to_string(pointShadowHzbMaxMip);
                        vm.Dispatch(ChangeTargetIntent{ RenderTargetGroupNames::Main, RenderTargetNames::PointLightShadowDepthPyramid, pointShadowMaxView });
                    }
                    ImGui::Unindent();
                }

                static int pointShadowHzbMinMip = 0;
                pointShadowHzbMinMip = std::clamp(pointShadowHzbMinMip, 0, int(POINT_SHADOW_HIZ_MIP_LEVELS - 1));
                std::string pointShadowMinBaseView = RenderTargetViewNames::PointLightShadowDepthPyramidMin;
                std::string pointShadowMinView = pointShadowMinBaseView + Vk::ImageViewNames::Mip + std::to_string(pointShadowHzbMinMip);

                RadioButton("PointLight HZB Min (G)", RenderTargetGroupNames::Main, RenderTargetNames::PointLightShadowDepthPyramid, pointShadowMinView);
                if (state.currentView.contains(pointShadowMinBaseView)) {
                    ImGui::Indent();
                    if (ImGui::SliderInt("Mip##PointShadowHzbMin", &pointShadowHzbMinMip, 0, POINT_SHADOW_HIZ_MIP_LEVELS - 1)) {
                        pointShadowMinView = pointShadowMinBaseView + Vk::ImageViewNames::Mip + std::to_string(pointShadowHzbMinMip);
                        vm.Dispatch(ChangeTargetIntent{ RenderTargetGroupNames::Main, RenderTargetNames::PointLightShadowDepthPyramid, pointShadowMinView });
                    }
                    ImGui::Unindent();
                }

                RadioButton("PointLight Trans Color", RenderTargetGroupNames::Main, RenderTargetNames::PointLightShadowColorAtlas, RenderTargetViewNames::PointLightShadowTransparentColor);
                RadioButton("PointLight Trans Depth", RenderTargetGroupNames::Main, RenderTargetNames::PointLightShadowColorAtlas, RenderTargetViewNames::PointLightShadowTransparentDepth);

                RadioButton("PreviewAtlas", RenderTargetGroupNames::Main, RenderTargetNames::PreviewAtlas, Vk::ImageViewNames::Default);
            }
            ImGui::EndChild();
            ImGui::EndPopup();
        }
        ImGui::PopStyleVar();
    }

    void ViewportView::DrawDebugPopup(ViewportViewModel& vm, const ViewportState& state) {
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));
        if (ImGui::BeginPopup("DebugPopup")) {
            if (ImGui::BeginChild("##VisualizationWindow", ImVec2(220, 280), false)) {

                ImGui::SeparatorText("Debug Visibility");

                bool enabled = state.enableDebugVisibility;
                if (ImGui::Checkbox("Enable", &enabled)) {
                    vm.Dispatch(ToggleDebugVisibilityIntent{ enabled });
                }

                ImGui::BeginDisabled(!state.enableDebugVisibility);

                ImGui::SeparatorText("Mode");

                int mode = static_cast<int>(state.debugVisibilityMode);
                auto RadioButton = [&](const char* label, int targetMode) {
                    if (ImGui::RadioButton(label, &mode, targetMode)) {
                        vm.Dispatch(ChangeDebugVisibilityModeIntent{ static_cast<uint32_t>(targetMode) });
                    }
                    };

                RadioButton("Entity ID", 0);
                RadioButton("Pipeline Type", 1);
                RadioButton("LOD Level", 2);
                RadioButton("Mesh Index", 3);
                RadioButton("Meshlet Index", 4);
                RadioButton("Triangle Index", 5);
                RadioButton("All Combined", 6);
                RadioButton("Material Type", 7);
                RadioButton("Tile Slice Count", 8);
                RadioButton("Tile Light Count", 9);

                ImGui::EndDisabled();

            }
            ImGui::EndChild();
            ImGui::EndPopup();
        }
        ImGui::PopStyleVar();
    }

    void ViewportView::DrawGizmo(ViewportViewModel& vm, const ViewportState& state, ImVec2 startPos, ImVec2 size) {
        if (state.activeEntity == NULL_ENTITY)
            return;

        ImGuizmo::SetOrthographic(false);
        ImGuizmo::SetDrawlist();
        ImGuizmo::SetRect(startPos.x, startPos.y, size.x, size.y);

        glm::mat4 cameraView = state.cameraView;
        glm::mat4 cameraProj = state.cameraProj;
        glm::mat4 transform = state.entityWorldTransform;

        float* snapValue = nullptr;
        if (state.useSnap) {
            switch (state.gizmoOperation) {
            case ImGuizmo::TRANSLATE: snapValue = const_cast<float*>(glm::value_ptr(state.snapTranslate)); break;
            case ImGuizmo::ROTATE:    snapValue = const_cast<float*>(&state.snapAngle); break;
            case ImGuizmo::SCALE:     snapValue = const_cast<float*>(&state.snapScale); break;
            }
        }

        ImGuizmo::Manipulate(
            glm::value_ptr(cameraView),
            glm::value_ptr(cameraProj),
            state.gizmoOperation,
            state.gizmoMode,
            glm::value_ptr(transform),
            nullptr, snapValue
        );

        if (ImGuizmo::IsUsing()) {
            vm.Dispatch(ApplyGizmoTransformIntent{ transform });
        }
    }

    void ViewportView::HandleShortcuts(ViewportViewModel& vm) {
        if (ImGui::IsWindowFocused() || ImGui::IsWindowHovered()) {
            if (ImGui::IsKeyPressed(ImGuiKey_1)) vm.Dispatch(ChangeGizmoOperationIntent{ ImGuizmo::TRANSLATE });
            if (ImGui::IsKeyPressed(ImGuiKey_2)) vm.Dispatch(ChangeGizmoOperationIntent{ ImGuizmo::ROTATE });
            if (ImGui::IsKeyPressed(ImGuiKey_3)) vm.Dispatch(ChangeGizmoOperationIntent{ ImGuizmo::SCALE });
        }
    }

}