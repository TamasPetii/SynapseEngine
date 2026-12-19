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

#include "SettingsView.h"
#include "Editor/Manager/EditorIcons.h"
#include "Engine/Render/ComputeGroupSize.h"
#include "Editor/Widgets/CardWidget.h"
#include "Editor/Widgets/Controls.h"
#include "Editor/Widgets/PropertyGrid.h"
#include "Editor/Widgets/Vector3Widget.h"
#include "Editor/Style/EditorTheme.h"
#include <algorithm>
#include <imgui.h>
#include <string>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

namespace Syn {

    void SettingsView::Draw(SettingsViewModel& vm) {
        SettingsState state = vm.GetState();
        SceneSettings settings = state.sceneSettings;
        bool changed = false;

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8, 8));
        const ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;

        if (ImGui::Begin(SYN_ICON_SLIDERS_H " Graphics & Environment", nullptr, windowFlags)) {

            Syn::UI::CardExpandCommand expandCmd = Syn::UI::CardExpandCommand::None;
            RenderTopBar(expandCmd);

            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(4.0f, 4.0f));
            if (ImGui::BeginChild("##SettingsCardsScroll", ImVec2(0.0f, 0.0f), ImGuiChildFlags_AlwaysUseWindowPadding)) {
                Syn::UI::ScopedCardExpandCommand expandScope(expandCmd);

            auto getCardState = [this](const std::string& name) -> bool& {
                if (_cardStates.find(name) == _cardStates.end()) _cardStates[name] = true;
                return _cardStates[name];
                };

            constexpr const char* CardGlobalPipelineTitle = "Global Pipeline";
            if (Syn::UI::BeginCard(CardGlobalPipelineTitle, SYN_ICON_GLOBE, getCardState(CardGlobalPipelineTitle))) {

                if (Syn::UI::BeginPropertyGrid("GlobalPipelineGrid")) {
                    Syn::UI::PropertySectionHeader("Output & Pipeline");

                    const char* resolutionNames[] = {
                        "Viewport",
                        "FullHD (1920x1080)",
                        "2K (2560x1440)",
                        "4K (3840x2160)",
                        "8K (7680x4320)"
                    };
                    int currentResolution = (int)settings.lighting.renderResolution;

                    Syn::UI::BeginProperty("Render Resolution");
                    if (ImGui::Combo("##RenderResolution", &currentResolution, resolutionNames, IM_ARRAYSIZE(resolutionNames))) {
                        settings.lighting.renderResolution = (RenderResolutionPreset)currentResolution;
                        changed = true;
                    }

                    const char* displayModeNames[] = {
                        "Aspect Fit",
                        "Fill Viewport"
                    };
                    int currentDisplayMode = (int)settings.lighting.viewportDisplayMode;

                    Syn::UI::BeginProperty("Viewport Scaling");
                    if (ImGui::Combo("##ViewportScaling", &currentDisplayMode, displayModeNames, IM_ARRAYSIZE(displayModeNames))) {
                        settings.lighting.viewportDisplayMode = (ViewportDisplayMode)currentDisplayMode;
                        changed = true;
                    }

                    const char* pipelineNames[] = { "Deferred", "Forward+" };
                    int currentPipeline = (int)settings.lighting.pipelineType;

                    Syn::UI::BeginProperty("Pipeline Architecture");
                    if (ImGui::Combo("##Pipeline", &currentPipeline, pipelineNames, IM_ARRAYSIZE(pipelineNames))) {
                        settings.lighting.pipelineType = (PipelineType)currentPipeline;
                        changed = true;
                    }

                    if (settings.lighting.pipelineType == PipelineType::ForwardPlus)
                    {
                        const char* msaaNames[] = { "1x (Off)", "2x", "4x", "8x" };
                        const uint32_t msaaValues[] = { 1, 2, 4, 8 };
                        int currentMsaaIndex = 0;
                        for (int i = 0; i < IM_ARRAYSIZE(msaaValues); ++i) {
                            if (settings.lighting.msaaSamples == msaaValues[i]) {
                                currentMsaaIndex = i;
                                break;
                            }
                        }

                        Syn::UI::BeginProperty("MSAA Samples");
                        if (ImGui::Combo("##FwPlusMsaa", &currentMsaaIndex, msaaNames, IM_ARRAYSIZE(msaaNames))) {
                            settings.lighting.msaaSamples = msaaValues[currentMsaaIndex];
                            changed = true;
                        }

                        Syn::UI::PropertySeparator();
                        Syn::UI::PropertySectionHeader("Forward+ Clustering");

                        const char* techniqueNames[] = {
                            "DHBAC (Synapse)",
                            "DHAC (Synapse)",
                            "DBAC (Synapse)",
                            "DBBC (Wicked)",
                            "DBC (Harada)",
                            "VFC (DOOM)"
                        };

                        int currentTechnique = (int)settings.lighting.forwardPlusTechnique;

                        Syn::UI::BeginProperty("Technique", 1);

                        const float buttonSize = ImGui::GetFrameHeight();
                        const float spacing = ImGui::GetStyle().ItemInnerSpacing.x;

                        ImGui::PushStyleColor(ImGuiCol_Text, Syn::UI::GetTheme().palette.error);
                        if (ImGui::Button("?##TechHelp", ImVec2(buttonSize, buttonSize))) {
                            ImGui::OpenPopup("ForwardPlusHelpPopup");
                        }
                        ImGui::PopStyleColor();
                        const bool isHelpHovered = ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort);

                        ImGui::SameLine(0.0f, spacing);
                        ImGui::SetNextItemWidth(-FLT_MIN);
                        if (ImGui::Combo("##FwPlusTechnique", &currentTechnique, techniqueNames, IM_ARRAYSIZE(techniqueNames))) {
                            settings.lighting.forwardPlusTechnique = (ForwardPlusTechnique)currentTechnique;
                            changed = true;
                        }

                        auto drawHelpContent = []() {
                            const auto& p = Syn::UI::GetTheme().palette;
                            const ImVec4 synBlue = p.accentText;
                            const ImVec4 synRed = p.error;

                            ImGui::PushTextWrapPos(ImGui::GetFontSize() * 42.0f);
                            ImGui::TextColored(synRed, "Forward+ Light Culling Techniques:");
                            ImGui::Separator();

                            auto drawTechItem = [&](const char* title, const char* desc) {
                                ImGui::PushStyleColor(ImGuiCol_Text, synBlue);
                                ImGui::Bullet();
                                ImGui::PopStyleColor();

                                ImGui::BeginGroup();
                                ImGui::TextColored(synBlue, "%s", title);
                                ImGui::TextUnformatted(desc);
                                ImGui::EndGroup();
                                };

                            drawTechItem(
                                "DHBAC [Dual-HiZ Bitmask Adaptive Clustered - Synapse Engine]:",
                                "Opaque Dual-HiZ O(1) tile min/max + configurable-mip Hi-Z occupancy bitmask emitting compact clusters only for occupied slices."
                            );
                            ImGui::Spacing();

                            drawTechItem(
                                "DHAC [Dual-HiZ Adaptive Clustered - Synapse Engine]:",
                                "Adaptive Z-sliced clustering using O(1) Min/Max Dual-HiZ pyramid lookups."
                            );
                            ImGui::Spacing();

                            drawTechItem(
                                "DBAC [Depth-Bounded Adaptive Clustered - Synapse Engine]:",
                                "Adaptive Z-sliced clustering using per-tile raw depth-buffer min/max reduction."
                            );
                            ImGui::Spacing();

                            drawTechItem(
                                "DBBC [Depth-Bounded Bitmask Clustered - Wicked Engine]:",
                                "Single depth-bounded tile frustum combined with 2.5D depth-slice bitmask culling."
                            );
                            ImGui::Spacing();

                            drawTechItem(
                                "DBC [Depth-Bounded Clustered - Harada 2012]:",
                                "Classic depth-bounded Forward+ building a single min/max frustum per tile."
                            );
                            ImGui::Spacing();

                            drawTechItem(
                                "VFC [View-Frustum Clustered - DOOM 2016]:",
                                "Full camera view-frustum 3D grid partitioning in X/Y/Z without depth bounds."
                            );

                            ImGui::PopTextWrapPos();
                            };

                        if (isHelpHovered) {
                            ImGui::BeginTooltip();
                            drawHelpContent();
                            ImGui::EndTooltip();
                        }

                        if (ImGui::BeginPopup("ForwardPlusHelpPopup")) {
                            drawHelpContent();
                            ImGui::EndPopup();
                        }

                        const char* cullingAlgoNames[] = {
                            "Double Culling",
                            "Radix Sort",
                            "Bitmatrix",
                            "Linked List"
                        };
                        int currentAlgo = (int)settings.lighting.clusterLightCullingAlgorithm;

                        Syn::UI::BeginProperty("Light Culling Path", 1);
                        if (ImGui::Combo("##FwPlusLightCullingAlgo", &currentAlgo, cullingAlgoNames, IM_ARRAYSIZE(cullingAlgoNames))) {
                            settings.lighting.clusterLightCullingAlgorithm = (ClusterLightCullingAlgorithm)currentAlgo;
                            changed = true;
                        }

                        const char* cullingShapeNames[] = {
                            "Volume (AABB / Cone)",
                            "Frustum (6 Planes)"
                        };
                        int currentCullingShape = (int)settings.lighting.clusterLightCullingShape;

                        Syn::UI::BeginProperty("Cluster Culling Shape", 1);
                        if (ImGui::Combo("##FwPlusCullingShape", &currentCullingShape, cullingShapeNames, IM_ARRAYSIZE(cullingShapeNames))) {
                            settings.lighting.clusterLightCullingShape = (ClusterLightCullingShape)currentCullingShape;
                            changed = true;
                        }

                        const char* dispatchModeNames[] = {
                            "Collaborative",
                            "Native 1 Thread"
                        };
                        int currentDispatchMode = (int)settings.lighting.clusterLightDispatchMode;

                        Syn::UI::BeginProperty("Light Dispatch Mode", 1);
                        if (ImGui::Combo("##FwPlusLightDispatchMode", &currentDispatchMode, dispatchModeNames, IM_ARRAYSIZE(dispatchModeNames))) {
                            settings.lighting.clusterLightDispatchMode = (ClusterLightDispatchMode)currentDispatchMode;
                            changed = true;
                        }

                        const char* collabThreadNames[] = {
                            "32 Threads",
                            "64 Threads"
                        };
                        int currentCollabThreads = (int)settings.lighting.clusterCollaborativeThreadCount;

                        Syn::UI::BeginProperty("Collab Thread Count", 1);
                        if (ImGui::Combo("##FwPlusCollabThreads", &currentCollabThreads, collabThreadNames, IM_ARRAYSIZE(collabThreadNames))) {
                            settings.lighting.clusterCollaborativeThreadCount = (ClusterCollaborativeThreadCount)currentCollabThreads;
                            changed = true;
                        }

                        const char* slicingModeNames[] = {
                            "Logarithmic",
                            "Linear"
                        };
                        int currentSlicingMode = (int)settings.lighting.clusterSlicingMode;

                        Syn::UI::BeginProperty("Cluster Slicing Mode", 1);
                        if (ImGui::Combo("##FwPlusSlicingMode", &currentSlicingMode, slicingModeNames, IM_ARRAYSIZE(slicingModeNames))) {
                            settings.lighting.clusterSlicingMode = (ClusterSlicingMode)currentSlicingMode;
                            changed = true;
                        }

                        const char* sliderNames[] = { "8", "16", "32", "64", "128", "256", "512" };

                        const uint32_t sizes[] = {
                            ComputeGroupSize::Image8D,
                            ComputeGroupSize::Image16D,
                            ComputeGroupSize::Image32D,
                            ComputeGroupSize::Image64D,
                            ComputeGroupSize::Image128D,
                            ComputeGroupSize::Image256D,
                            ComputeGroupSize::Image512D
                        };

                        int currentTileSizeIndex = 2; // default 32
                        for (int i = 0; i < IM_ARRAYSIZE(sizes); ++i) {
                            if (settings.lighting.tileSize == sizes[i]) {
                                currentTileSizeIndex = i; break;
                            }
                        }

                        Syn::UI::BeginProperty("Compute Tile Size", 1);
                        if (ImGui::Combo("##TileSize", &currentTileSizeIndex, sliderNames, IM_ARRAYSIZE(sliderNames))) {
                            settings.lighting.tileSize = sizes[currentTileSizeIndex];
                            changed = true;
                        }

                        const char* maxSliceNames[] = { "1", "2", "4", "8", "16", "24", "32", "48", "64" };
                        const uint32_t maxSliceValues[] = { 1, 2, 4, 8, 16, 24, 32, 48, 64 };
                        int currentMaxSlicesIndex = 6; // default 32
                        for (int i = 0; i < IM_ARRAYSIZE(maxSliceValues); ++i) {
                            if (settings.lighting.maxSlicesPerTile == maxSliceValues[i]) {
                                currentMaxSlicesIndex = i;
                                break;
                            }
                        }

                        Syn::UI::BeginProperty("Max Slices / Tile", 1);
                        if (ImGui::Combo("##FwPlusMaxSlices", &currentMaxSlicesIndex, maxSliceNames, IM_ARRAYSIZE(maxSliceNames))) {
                            settings.lighting.maxSlicesPerTile = maxSliceValues[currentMaxSlicesIndex];
                            changed = true;
                        }

                        if (settings.lighting.forwardPlusTechnique == ForwardPlusTechnique::DHBAC) {
                            const char* hizSampleMipNames[] = {
                                "Mip 0 (1x1)",
                                "Mip 1 (2x2)",
                                "Mip 2 (4x4)",
                                "Mip 3 (8x8)",
                                "Mip 4 (16x16)",
                                "Mip 5 (32x32)",
                                "Mip 6 (64x64)",
                                "Mip 7 (128x128)",
                                "Mip 8 (256x256)",
                                "Mip 9 (512x512)"
                            };

                            int maxAllowedMip = 0;
                            uint32_t ts = settings.lighting.tileSize;
                            while (ts > 1u && maxAllowedMip < IM_ARRAYSIZE(hizSampleMipNames) - 1) {
                                ts >>= 1u;
                                ++maxAllowedMip;
                            }

                            int currentSampleMip = std::clamp(static_cast<int>(settings.lighting.dhbacHizSampleMip), 0, maxAllowedMip);
                            if (currentSampleMip != static_cast<int>(settings.lighting.dhbacHizSampleMip)) {
                                settings.lighting.dhbacHizSampleMip = static_cast<uint32_t>(currentSampleMip);
                                changed = true;
                            }

                            Syn::UI::BeginProperty("DHBAC Hi-Z Sample Mip", 1);
                            if (ImGui::Combo("##FwPlusDhbacHizSampleMip", &currentSampleMip, hizSampleMipNames, maxAllowedMip + 1)) {
                                settings.lighting.dhbacHizSampleMip = static_cast<uint32_t>(currentSampleMip);
                                changed = true;
                            }
                        }

                        changed |= Syn::UI::PropertyCheckbox("Opaque Light Culling", settings.lighting.enableForwardPlusOpaqueClustering, 1);
                        changed |= Syn::UI::PropertyCheckbox("Transparent Light Culling", settings.lighting.enableForwardPlusTransparentClustering, 1);
                    }
                    else
                    {
                        Syn::UI::PropertySeparator();
                        Syn::UI::PropertySectionHeader("Deferred Shading");
                        Syn::UI::BeginProperty("Mode", 1);
                        ImGui::TextColored(Syn::UI::GetTheme().palette.textMuted, "G-Buffer Pass Active");
                    }

                    Syn::UI::PropertySeparator();
                    Syn::UI::PropertySectionHeader("Lighting & Shading");

                    changed |= Syn::UI::PropertySliderFloat("Ambient Strength", settings.lighting.ambientStrength, 0.0f, 1.0f);
                    changed |= Syn::UI::PropertySliderFloat("Emissive Strength", settings.lighting.emissiveStrength, 0.0f, 10.0f);
                    changed |= Syn::UI::PropertyCheckbox("Emissive AO", settings.lighting.enableEmissiveAo);
                    changed |= Syn::UI::PropertyCheckbox("Directional Lights", settings.lighting.enableDirectionalLights);
                    changed |= Syn::UI::PropertyCheckbox("Point Lights", settings.lighting.enablePointLights);
                    changed |= Syn::UI::PropertyCheckbox("Spot Lights", settings.lighting.enableSpotLights);

                    Syn::UI::EndPropertyGrid();
                }
            }

            Syn::UI::EndCard();

            constexpr const char* CardCullingTitle = "Culling & Optimization";
            if (Syn::UI::BeginCard(CardCullingTitle, SYN_ICON_CROP, getCardState(CardCullingTitle))) {

                if (Syn::UI::BeginPropertyGrid("CullingGrid")) {

                    Syn::UI::PropertySectionHeader("Hardware Culling Devices");

                    const char* deviceNames[] = { SYN_ICON_MICROCHIP " CPU", SYN_ICON_DESKTOP " GPU" };

                    auto DrawDeviceProperty = [&](const char* label, CullingDeviceType& device) {
                        int currentDevice = (int)device;
                        Syn::UI::BeginProperty(label);
                        if (ImGui::Combo(std::string("##" + std::string(label)).c_str(), &currentDevice, deviceNames, IM_ARRAYSIZE(deviceNames))) {
                            device = (CullingDeviceType)currentDevice;
                            return true;
                        }
                        return false;
                        };

                    changed |= DrawDeviceProperty("Main Geometry Culling", settings.culling.geometryCullingDevice);
                    changed |= DrawDeviceProperty("DirLight Shadow Culling", settings.culling.directionLightShadowCullingDevice);
                    changed |= DrawDeviceProperty("Point Light Culling", settings.culling.pointLightCullingDevice);
                    changed |= DrawDeviceProperty("PointLight Shadow Culling", settings.culling.pointLightShadowCullingDevice);
                    changed |= DrawDeviceProperty("Spot Light Culling", settings.culling.spotLightCullingDevice);
                    changed |= DrawDeviceProperty("SpotLight Shadow Culling", settings.culling.spotLightShadowCullingDevice);

                    Syn::UI::PropertySeparator();

                    Syn::UI::PropertySectionHeader("Spatial Acceleration Structures");

                    const char* spatialAccNames[] = { "None", "Static BVH", "Morton BVH" };
                    auto DrawSpatialAccProperty = [&](const char* label, SpatialAccelerationType& type) {
                        int currentType = (int)type;
                        Syn::UI::BeginProperty(label);
                        if (ImGui::Combo(std::string("##" + std::string(label)).c_str(), &currentType, spatialAccNames, IM_ARRAYSIZE(spatialAccNames))) {
                            type = (SpatialAccelerationType)currentType;
                            return true;
                        }
                        return false;
                        };

                    changed |= DrawSpatialAccProperty("Main Geometry", settings.culling.geometrySpatialAcceleration);
                    changed |= DrawSpatialAccProperty("DirLight Shadow", settings.culling.directionLightShadowSpatialAcceleration);
                    changed |= DrawSpatialAccProperty("SpotLight Shadow", settings.culling.spotLightShadowSpatialAcceleration);
                    changed |= DrawSpatialAccProperty("PointLight Shadow", settings.culling.pointLightShadowSpatialAcceleration);

                    Syn::UI::PropertySeparator();

                    changed |= Syn::UI::PropertyCheckbox("Global Frustum Culling", settings.culling.enableFrustumCulling);
                    if (settings.culling.enableFrustumCulling) {
                        changed |= Syn::UI::PropertyCheckbox("Chunk Level##Frustum", settings.culling.enableChunkFrustumCulling, 1);
                        changed |= Syn::UI::PropertyCheckbox("Model Level##Frustum", settings.culling.enableModelFrustumCulling, 1);
                        changed |= Syn::UI::PropertyCheckbox("Mesh Level##Frustum", settings.culling.enableMeshFrustumCulling, 1);
                        changed |= Syn::UI::PropertyCheckbox("Meshlet Level##Frustum", settings.culling.enableMeshletFrustumCulling, 1);
                        changed |= Syn::UI::PropertyCheckbox("Point Lights##Frustum", settings.culling.enablePointLightFrustumCulling, 1);
                        changed |= Syn::UI::PropertyCheckbox("Spot Lights##Frustum", settings.culling.enableSpotLightFrustumCulling, 1);
                    }

                    Syn::UI::PropertySeparator();

                    changed |= Syn::UI::PropertyCheckbox("Global Occlusion Culling (Hi-Z)", settings.culling.enableOcclusionCulling);
                    if (settings.culling.enableOcclusionCulling) {
                        changed |= Syn::UI::PropertyCheckbox("Build Hi-Z Depth Pyramid", settings.culling.enableHiz, 1);
                        changed |= Syn::UI::PropertyCheckbox("Chunk Level##Occlusion", settings.culling.enableChunkOcclusionCulling, 1);
                        changed |= Syn::UI::PropertyCheckbox("Model Level##Occlusion", settings.culling.enableModelOcclusionCulling, 1);
                        changed |= Syn::UI::PropertyCheckbox("Mesh Level##Occlusion", settings.culling.enableMeshOcclusionCulling, 1);
                        changed |= Syn::UI::PropertyCheckbox("Meshlet Level##Occlusion", settings.culling.enableMeshletOcclusionCulling, 1);
                        changed |= Syn::UI::PropertyCheckbox("Point Lights##Occlusion", settings.culling.enablePointLightOcclusionCulling, 1);
                        changed |= Syn::UI::PropertyCheckbox("Spot Lights##Occlusion", settings.culling.enableSpotLightOcclusionCulling, 1);
                    }

                    Syn::UI::PropertySeparator();

                    changed |= Syn::UI::PropertyCheckbox("Meshlet Cone Culling", settings.culling.enableMeshletConeCulling);

                    Syn::UI::PropertySeparator();

                    Syn::UI::PropertySectionHeader("Dynamic LOD");
                    changed |= Syn::UI::PropertyCheckbox("Main Geometry##DynamicLod", settings.culling.enableGeometryDynamicLod);
                    changed |= Syn::UI::PropertyCheckbox("DirLight Shadow##DynamicLod", settings.culling.enableDirectionLightShadowDynamicLod);
                    changed |= Syn::UI::PropertyCheckbox("PointLight Shadow##DynamicLod", settings.culling.enablePointLightShadowDynamicLod);
                    changed |= Syn::UI::PropertyCheckbox("SpotLight Shadow##DynamicLod", settings.culling.enableSpotLightShadowDynamicLod);

                    Syn::UI::EndPropertyGrid();
                }
            }
            Syn::UI::EndCard();

            constexpr const char* CardPostProcessingTitle = "Post-Processing & Effects";
            if (Syn::UI::BeginCard(CardPostProcessingTitle, SYN_ICON_MAGIC, getCardState(CardPostProcessingTitle))) {

                if (Syn::UI::BeginPropertyGrid("PostProcessGrid")) {
                    changed |= Syn::UI::PropertyCheckbox("Enable Bloom", settings.postProcess.enableBloom);
                    if (settings.postProcess.enableBloom) {
                        changed |= Syn::UI::PropertyDragFloat("Threshold", settings.postProcess.bloomThreshold, 0.01f, 0.0f, 10.0f, "%.3f", 1);
                        changed |= Syn::UI::PropertyDragFloat("Knee", settings.postProcess.bloomKnee, 0.01f, 0.0f, 1.0f, "%.3f", 1);
                        changed |= Syn::UI::PropertyDragFloat("Filter Radius", settings.postProcess.bloomFilterRadius, 0.001f, 0.0f, 0.1f, "%.4f", 1);
                        changed |= Syn::UI::PropertyDragFloat("Exposure", settings.postProcess.bloomExposure, 0.01f, 0.1f, 10.0f, "%.3f", 1);
                        changed |= Syn::UI::PropertyDragFloat("Strength", settings.postProcess.bloomStrength, 0.01f, 0.0f, 5.0f, "%.3f", 1);
                    }

                    Syn::UI::PropertySeparator();

                    changed |= Syn::UI::PropertyCheckbox("Enable DP-HVO (SSAO)", settings.postProcess.enableSsao);
                    if (settings.postProcess.enableSsao) {
                        changed |= Syn::UI::PropertyCheckbox("Apply to Lights", settings.postProcess.enableSsaoLight, 1);
                        changed |= Syn::UI::PropertyDragFloat("Radius", settings.postProcess.aoRadius, 0.01f, 0.0f, 100.f, "%.3f", 1);
                        changed |= Syn::UI::PropertyDragFloat("Intensity", settings.postProcess.aoIntensity, 0.1f, 0.0f, 100.f, "%.3f", 1);
                        changed |= Syn::UI::PropertyDragFloat("Max Distance", settings.postProcess.maxOcclusionDistance, 0.1f, 0.0f, 100.f, "%.3f", 1);
                        changed |= Syn::UI::PropertyDragFloat("Depth Sharpness", settings.postProcess.depthSharpness, 0.05f, 0.0f, 100.f, "%.3f", 1);
                        changed |= Syn::UI::PropertyDragFloat("Bias", settings.postProcess.bias, 0.001f, 0.0f, 100.f, "%.4f", 1);

                        Syn::UI::BeginProperty("Sample Count", 1);
                        changed |= ImGui::DragInt("##SampleCount", &settings.postProcess.sampleCount, 1.0f, 1, 100);
                    }

                    Syn::UI::EndPropertyGrid();
                }
            }
            Syn::UI::EndCard();

            /*
            constexpr const char* CardEnvironmentTitle = "Environment Settings";
            if (Syn::UI::BeginCard(CardEnvironmentTitle, SYN_ICON_SUN, getCardState(CardEnvironmentTitle))) {
                if (Syn::UI::BeginPropertyGrid("EnvironmentGrid")) {
                    drawSectionHeader("Skybox Render");

                    changed |= Syn::UI::PropertyCheckbox("Enable Sky", settings.environment.enableSky);

                    if (settings.environment.enableSky) {
                        const char* skyModes[] = { "None", "Equirectangular", "Octahedral", "Procedural" };
                        int currentMode = (int)settings.environment.skyMode;
                        Syn::UI::BeginProperty("Sky Mode");
                        if (ImGui::Combo("##SkyMode", &currentMode, skyModes, IM_ARRAYSIZE(skyModes))) {
                            settings.environment.skyMode = (SkyMode)currentMode;
                            changed = true;
                        }

                        if (settings.environment.skyMode == SkyMode::EquirectangularTexture || settings.environment.skyMode == SkyMode::OctahedralTexture) {

                            const auto& textures = state.availableSkyTextures;
                            std::vector<const char*> textureNames;
                            int currentTextureIdx = -1;

                            textureNames.push_back("None");
                            if (settings.environment.skyTextureId == UINT32_MAX) currentTextureIdx = 0;

                            for (int i = 0; i < textures.size(); ++i) {
                                textureNames.push_back(textures[i].second.c_str());
                                if (textures[i].first == settings.environment.skyTextureId) {
                                    currentTextureIdx = i + 1;
                                }
                            }

                            Syn::UI::BeginProperty("Sky Texture");
                            if (ImGui::Combo("##SkyTexture", &currentTextureIdx, textureNames.data(), textureNames.size())) {
                                if (currentTextureIdx == 0) {
                                    settings.environment.skyTextureId = UINT32_MAX;
                                }
                                else {
                                    settings.environment.skyTextureId = textures[currentTextureIdx - 1].first;
                                }
                                changed = true;
                            }
                        }

                        changed |= Syn::UI::PropertyDragFloat("Intensity", settings.environment.skyIntensity, 0.05f, 0.0f, 100.0f, "%.2f", 1);
                        changed |= Syn::UI::PropertyDragFloat("Exposure", settings.environment.skyExposureEV, 0.05f, -100.0f, 100.0f, "%.2f", 1);

                        Syn::UI::BeginProperty("Tint");
                        if (ImGui::ColorEdit3("##SkyTint", glm::value_ptr(settings.environment.skyTint), ImGuiColorEditFlags_NoInputs)) {
                            changed = true;
                        }

                        Syn::UI::BeginProperty("Rotation");
                        bool rotDeactivated = false;
                        if (Syn::UI::DrawVec3Control("SkyRot", settings.environment.skyRotation, 0.0f, rotDeactivated)) {
                            changed = true;
                        }
                    }

                    Syn::UI::PropertySeparator();
                    drawSectionHeader("Fog & Atmospherics");
                    changed |= Syn::UI::PropertyCheckbox("Enable Fog", settings.environment.enableFog);
                    if (settings.environment.enableFog) {
                        Syn::UI::BeginProperty("Fog Color");
                        if (ImGui::ColorEdit3("##FogColor", glm::value_ptr(settings.environment.fogColor), ImGuiColorEditFlags_NoInputs)) {
                            changed = true;
                        }
                        changed |= Syn::UI::PropertyDragFloat("Fog Density", settings.environment.fogDensity, 0.001f, 0.0f, 1.0f, "%.4f", 1);
                    }

                    Syn::UI::EndPropertyGrid();
                }
            }
            Syn::UI::EndCard();
            */

            constexpr const char* CardDebugTitle = "Debug & Visualization";
            if (Syn::UI::BeginCard(CardDebugTitle, SYN_ICON_BUG, getCardState(CardDebugTitle))) {

                if (Syn::UI::BeginPropertyGrid("DebugGrid")) {
                    changed |= Syn::UI::PropertyCheckbox("Enable Debug Camera", settings.debug.useDebugCamera);

                    Syn::UI::PropertySeparator();

                    Syn::UI::PropertySectionHeader("Billboards");
                    changed |= Syn::UI::PropertyCheckbox("Cameras", settings.debug.enableBillboardCameras);
                    changed |= Syn::UI::PropertyCheckbox("Directional Lights", settings.debug.enableBillboardDirectionalLights);
                    changed |= Syn::UI::PropertyCheckbox("Point Lights", settings.debug.enableBillboardPointLights);
                    changed |= Syn::UI::PropertyCheckbox("Spot Lights", settings.debug.enableBillboardSpotLights);

                    Syn::UI::PropertySeparator();

                    Syn::UI::PropertySectionHeader("Light Wireframes");
                    changed |= Syn::UI::PropertyCheckbox("Point Light Sphere", settings.debug.enablePointLightSphereWireframe);
                    changed |= Syn::UI::PropertyCheckbox("Point Light AABB", settings.debug.enablePointLightAabbWireframe);
                    changed |= Syn::UI::PropertyCheckbox("Spot Light Sphere", settings.debug.enableSpotLightSphereWireframe);
                    changed |= Syn::UI::PropertyCheckbox("Spot Light AABB", settings.debug.enableSpotLightAabbWireframe);
                    changed |= Syn::UI::PropertyCheckbox("Spot Light Cone", settings.debug.enableSpotLightConeWireframe);
                    changed |= Syn::UI::PropertyCheckbox("Spot Light Pyramid", settings.debug.enableSpotLightPyramidWireframe);

                    Syn::UI::PropertySeparator();

                    Syn::UI::PropertySectionHeader("Geometry Wireframes");
                    changed |= Syn::UI::PropertyCheckbox("Mesh AABB", settings.debug.enableWireframeMeshAabb);
                    changed |= Syn::UI::PropertyCheckbox("Mesh Sphere", settings.debug.enableWireframeMeshSphere);
                    changed |= Syn::UI::PropertyCheckbox("Meshlet AABB", settings.debug.enableWireframeMeshletAabb);
                    changed |= Syn::UI::PropertyCheckbox("Meshlet Sphere", settings.debug.enableWireframeMeshletSphere);
                    changed |= Syn::UI::PropertyCheckbox("Static Chunk AABB", settings.debug.enableStaticChunkAabbWireframe);
                    changed |= Syn::UI::PropertyCheckbox("Morton Chunk AABB", settings.debug.enableMortonChunkAabbWireframe);
                    changed |= Syn::UI::PropertyCheckbox("Meshlet Cone", settings.debug.enableWireframeMeshletCone);

                    Syn::UI::PropertySeparator();

                    Syn::UI::PropertySectionHeader("Forward+ Clusters");
                    changed |= Syn::UI::PropertyCheckbox("Opaque Clusters", settings.debug.enableForwardPlusOpaqueClusterWireframe);
                    changed |= Syn::UI::PropertyCheckbox("Transparent Clusters", settings.debug.enableForwardPlusTransparentClusterWireframe);

                    Syn::UI::PropertySeparator();

                    Syn::UI::PropertySectionHeader("Physics Colliders");
                    changed |= Syn::UI::PropertyCheckbox("Physics Debug", settings.debug.enablePhysicsWireframe);

                    Syn::UI::PropertySeparator();

                    Syn::UI::PropertySectionHeader("Editor Selection Outlines");
                    changed |= Syn::UI::PropertyCheckbox("Selected Entity Outline", settings.debug.enableSelectedOutline);
                    changed |= Syn::UI::PropertyCheckbox("Hierarchy Outline", settings.debug.enableSelectedHierarchyOutline);

                    Syn::UI::BeginProperty("Primary Color");
                    if (ImGui::ColorEdit4("##OutlinePrimary", glm::value_ptr(settings.debug.outlinePrimaryColor), ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaPreview)) {
                        changed = true;
                    }

                    Syn::UI::BeginProperty("Secondary Color");
                    if (ImGui::ColorEdit4("##OutlineSecondary", glm::value_ptr(settings.debug.outlineSecondaryColor), ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaPreview)) {
                        changed = true;
                    }

                    changed |= Syn::UI::PropertyDragFloat("Thickness", settings.debug.outlineThickness, 0.1f, 1.0f, 10.0f, "%.1f", 1);

                    Syn::UI::PropertySeparator();

                    Syn::UI::PropertySectionHeader("Infinite Grid & Axes");
                    changed |= Syn::UI::PropertyCheckbox("Enable Infinite Grid", settings.debug.enableInfiniteGrid);

                    if (settings.debug.enableInfiniteGrid) {
                        changed |= Syn::UI::PropertyDragFloat("Grid Scale", settings.debug.gridScale, 0.1f, 0.1f, 100.0f, "%.1f", 1);
                        changed |= Syn::UI::PropertyDragFloat("Fade Distance", settings.debug.fadeDistance, 1.0f, 10.0f, 1000.0f, "%.1f", 1);
                        changed |= Syn::UI::PropertyDragFloat("Grid Line Thickness", settings.debug.gridThickness, 0.05f, 0.1f, 10.0f, "%.2f", 1);
                        changed |= Syn::UI::PropertyDragFloat("Axis Line Thickness", settings.debug.axisThickness, 0.05f, 0.1f, 10.0f, "%.2f", 1);

                        Syn::UI::BeginProperty("Grid Color", 1);
                        if (ImGui::ColorEdit4("##GridColorPicker", glm::value_ptr(settings.debug.gridColor), ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaPreview)) {
                            changed = true;
                        }

                        changed |= Syn::UI::PropertyCheckbox("Show XZ Plane (Floor)", settings.debug.gridShowXZ, 1);
                        changed |= Syn::UI::PropertyCheckbox("Show XY Plane (Wall)", settings.debug.gridShowXY, 1);
                        changed |= Syn::UI::PropertyCheckbox("Show YZ Plane (Wall)", settings.debug.gridShowYZ, 1);

                        changed |= Syn::UI::PropertyCheckbox("Show X Axis", settings.debug.gridShowAxisX, 1);
                        ImGui::SameLine();
                        if (ImGui::ColorEdit4("##AxisXColorPicker", glm::value_ptr(settings.debug.axisXColor), ImGuiColorEditFlags_NoInputs)) {
                            changed = true;
                        }

                        changed |= Syn::UI::PropertyCheckbox("Show Y Axis", settings.debug.gridShowAxisY, 1);
                        ImGui::SameLine();
                        if (ImGui::ColorEdit4("##AxisYColorPicker", glm::value_ptr(settings.debug.axisYColor), ImGuiColorEditFlags_NoInputs)) {
                            changed = true;
                        }

                        changed |= Syn::UI::PropertyCheckbox("Show Z Axis", settings.debug.gridShowAxisZ, 1);
                        ImGui::SameLine();
                        if (ImGui::ColorEdit4("##AxisZColorPicker", glm::value_ptr(settings.debug.axisZColor), ImGuiColorEditFlags_NoInputs)) {
                            changed = true;
                        }
                    }

                    Syn::UI::EndPropertyGrid();
                }
            }
            Syn::UI::EndCard();

            }
            ImGui::EndChild();
            ImGui::PopStyleVar();

            if (changed) {
                vm.Dispatch(UpdateSceneSettingsIntent{ settings });
            }
        }
        ImGui::End();
        ImGui::PopStyleVar();
    }

    void SettingsView::RenderTopBar(UI::CardExpandCommand& outExpandCmd) {
        const float barHeight = ImGui::GetFrameHeight();
        ImGui::BeginChild("SettingsTopBar", ImVec2(0.0f, barHeight), false, ImGuiWindowFlags_NoScrollbar);

        if (Syn::UI::IconButton("##ExpandAllSettings", SYN_ICON_EXPAND_ALL, "Expand All")) {
            outExpandCmd = Syn::UI::CardExpandCommand::ExpandAll;
        }

        ImGui::SameLine(0.0f, 3.0f);
        if (Syn::UI::IconButton("##CollapseAllSettings", SYN_ICON_COLLAPSE_ALL, "Collapse All")) {
            outExpandCmd = Syn::UI::CardExpandCommand::CollapseAll;
        }

        ImGui::SameLine();
        Syn::UI::SearchInput("##SearchSettings", "Search...", _searchBuffer, IM_ARRAYSIZE(_searchBuffer));

        ImGui::EndChild();
        ImGui::Spacing();
    }
}