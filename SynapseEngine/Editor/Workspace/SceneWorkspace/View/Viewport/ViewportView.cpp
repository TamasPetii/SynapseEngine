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
#include "Editor/Style/EditorTheme.h"
#include "Editor/Widgets/SurfaceWidgets.h"
#include "Editor/Widgets/Controls.h"
#include "Editor/Widgets/ToggleWidget.h"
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
        const auto& p = Syn::UI::GetTheme().palette;
        float toolbarWidth = 114.0f;
        float toolbarHeight = 42.0f;
        ImVec2 barPos(startPos.x + (size.x - toolbarWidth) * 0.5f, startPos.y + 10.0f);

        if (Syn::UI::BeginFloatingToolbar("##SimulationToolbar", barPos, ImVec2(toolbarWidth, toolbarHeight), ImVec2(6.0f, 6.0f))) {
            const bool isPlaying = (state.simState == SimulationState::Playing);
            const bool isPaused  = (state.simState == SimulationState::Paused);

            if (Syn::UI::IconButton("##PlayBtn", SYN_ICON_PLAY, "Play", false, ImVec2(30, 30), isPlaying ? &p.success : nullptr))
                vm.Dispatch(PlaySimulationIntent{});

            ImGui::SameLine(0.0f, 6.0f);

            if (Syn::UI::IconButton("##PauseBtn", SYN_ICON_PAUSE, "Pause", false, ImVec2(30, 30), isPaused ? &p.warning : nullptr))
                vm.Dispatch(PauseSimulationIntent{});

            ImGui::SameLine(0.0f, 6.0f);

            if (Syn::UI::IconButton("##StopBtn", SYN_ICON_STOP, "Stop", false, ImVec2(30, 30)))
                vm.Dispatch(StopSimulationIntent{});
        }
        Syn::UI::EndFloatingToolbar();
    }

    void ViewportView::RenderFloatingToolbar(ViewportViewModel& vm, const ViewportState& state, ImVec2 startPos, ImVec2 size) {
        float toolbarWidth = 44.0f;
        float toolbarHeight = 114.0f;
        ImVec2 barPos(startPos.x + size.x - toolbarWidth - 10.0f, startPos.y + 10.0f);

        if (Syn::UI::BeginFloatingToolbar("##FloatingToolbar", barPos, ImVec2(toolbarWidth, toolbarHeight), ImVec2(6.0f, 6.0f))) {
            if (Syn::UI::IconButton("##GizmoBtn", SYN_ICON_ARROWS_ALT, "Gizmo Settings", false, ImVec2(32, 30)))
                ImGui::OpenPopup("GizmoPopup");

            if (Syn::UI::IconButton("##ImageBtn", SYN_ICON_LAYER_GROUP, "Render Targets & View Modes", false, ImVec2(32, 30)))
                ImGui::OpenPopup("ImagePopup");

            if (Syn::UI::IconButton("##DebugBtn", SYN_ICON_BUG, "Debug Visibility", false, ImVec2(32, 30)))
                ImGui::OpenPopup("DebugPopup");

            DrawGizmoPopup(vm, state);
            DrawImagePopup(vm, state);
            DrawDebugPopup(vm, state);
        }
        Syn::UI::EndFloatingToolbar();
    }

    void ViewportView::DrawGizmoPopup(ViewportViewModel& vm, const ViewportState& state) {
        const auto& p = Syn::UI::GetTheme().palette;
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12.0f, 10.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 8.0f);
        ImGui::PushStyleColor(ImGuiCol_PopupBg, p.bgPopup);
        ImGui::PushStyleColor(ImGuiCol_Border, p.borderControl);

        if (ImGui::BeginPopup("GizmoPopup")) {
            constexpr float kPopupW = 280.0f;
            ImGui::BeginGroup();
            ImGui::PushItemWidth(kPopupW);

            Syn::UI::DrawSectionHeader("Transform Space");
            {
                const float halfW = (kPopupW - 6.0f) * 0.5f;
                if (Syn::UI::ToggleButton("Local##Gizmo", state.gizmoMode == ImGuizmo::LOCAL, ImVec2(halfW, 28.0f)))
                    vm.Dispatch(ChangeGizmoModeIntent{ ImGuizmo::LOCAL });
                ImGui::SameLine(0.0f, 6.0f);
                if (Syn::UI::ToggleButton("World##Gizmo", state.gizmoMode == ImGuizmo::WORLD, ImVec2(halfW, 28.0f)))
                    vm.Dispatch(ChangeGizmoModeIntent{ ImGuizmo::WORLD });
            }

            ImGui::Spacing();
            Syn::UI::DrawSectionHeader("Operation");
            {
                const float thirdW = (kPopupW - 12.0f) / 3.0f;
                if (Syn::UI::ToggleButton("Translate##Gizmo", state.gizmoOperation == ImGuizmo::TRANSLATE, ImVec2(thirdW, 28.0f)))
                    vm.Dispatch(ChangeGizmoOperationIntent{ ImGuizmo::TRANSLATE });
                ImGui::SameLine(0.0f, 6.0f);
                if (Syn::UI::ToggleButton("Rotate##Gizmo", state.gizmoOperation == ImGuizmo::ROTATE, ImVec2(thirdW, 28.0f)))
                    vm.Dispatch(ChangeGizmoOperationIntent{ ImGuizmo::ROTATE });
                ImGui::SameLine(0.0f, 6.0f);
                if (Syn::UI::ToggleButton("Scale##Gizmo", state.gizmoOperation == ImGuizmo::SCALE, ImVec2(thirdW, 28.0f)))
                    vm.Dispatch(ChangeGizmoOperationIntent{ ImGuizmo::SCALE });
            }

            ImGui::Spacing();
            Syn::UI::DrawSectionHeader("Snapping");

            bool snap = state.useSnap;
            if (Syn::UI::Checkbox("Enable Snapping##Snap", &snap))
                vm.Dispatch(ToggleSnapIntent{ snap });

            ImGui::BeginDisabled(!state.useSnap);
            ImGui::PushItemWidth(kPopupW - 76.0f);

            glm::vec3 snapTrans = state.snapTranslate;
            if (ImGui::DragFloat3("Translate##Snap", glm::value_ptr(snapTrans), 0.1f))
                vm.Dispatch(ChangeSnapTranslateIntent{ snapTrans });

            float snapRot = state.snapAngle;
            if (ImGui::DragFloat("Rotate##Snap", &snapRot, 1.0f))
                vm.Dispatch(ChangeSnapRotateIntent{ snapRot });

            float snapScl = state.snapScale;
            if (ImGui::DragFloat("Scale##Snap", &snapScl, 0.1f))
                vm.Dispatch(ChangeSnapScaleIntent{ snapScl });

            ImGui::PopItemWidth();
            ImGui::EndDisabled();

            ImGui::PopItemWidth();
            ImGui::EndGroup();
            ImGui::EndPopup();
        }

        ImGui::PopStyleColor(2);
        ImGui::PopStyleVar(2);
    }

    void ViewportView::DrawImagePopup(ViewportViewModel& vm, const ViewportState& state) {
        const auto& p = Syn::UI::GetTheme().palette;
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12.0f, 10.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 8.0f);
        ImGui::PushStyleColor(ImGuiCol_PopupBg, p.bgPopup);
        ImGui::PushStyleColor(ImGuiCol_Border, p.borderControl);

        if (ImGui::BeginPopup("ImagePopup")) {
            if (ImGui::BeginChild("##ViewportImage", ImVec2(310, 420), false)) {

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
        ImGui::PopStyleColor(2);
        ImGui::PopStyleVar(2);
    }

    void ViewportView::DrawDebugPopup(ViewportViewModel& vm, const ViewportState& state) {
        const auto& p = Syn::UI::GetTheme().palette;
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12.0f, 10.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 8.0f);
        ImGui::PushStyleColor(ImGuiCol_PopupBg, p.bgPopup);
        ImGui::PushStyleColor(ImGuiCol_Border, p.borderControl);

        if (ImGui::BeginPopup("DebugPopup")) {
            if (ImGui::BeginChild("##VisualizationWindow", ImVec2(250, 320), false)) {

                Syn::UI::DrawSectionHeader("Debug Visibility");

                bool enabled = state.enableDebugVisibility;
                if (Syn::UI::Checkbox("Enable##DebugVis", &enabled)) {
                    vm.Dispatch(ToggleDebugVisibilityIntent{ enabled });
                }

                ImGui::BeginDisabled(!state.enableDebugVisibility);

                Syn::UI::DrawSectionHeader("Mode");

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
        ImGui::PopStyleColor(2);
        ImGui::PopStyleVar(2);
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