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
#include "Editor/Widgets/New/UiWidgets.h"
#include "Engine/Render/ComputeGroupSize.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <span>

namespace Syn
{
    void SettingsView::Draw(SettingsViewModel& vm) {
        SettingsState state = vm.GetState();
        SceneSettings settings = state.sceneSettings;
        bool changed = false;

        UI::InspectorWindow({
            .title = keys.settings.window,
            .icon  = UI::Icon::Sliders,
        }, [&] {
            DrawGlobalPipelineCard(settings, changed);
            DrawCullingCard(settings, changed);
            DrawPostProcessingCard(settings, changed);
            DrawDebugCard(settings, changed);
        });

        if (changed) vm.Dispatch(UpdateSceneSettingsIntent{ settings });
    }

    void SettingsView::DrawGlobalPipelineCard(SceneSettings& settings, bool& changed) {
        const auto& pipe = keys.settings.pipeline;
        const auto& fw = pipe.fwplus;

        static const std::array<UI::SelectOption<RenderResolutionPreset>, 5> resolutionOptions{{
            { RenderResolutionPreset::Viewport, pipe.resolution.viewport },
            { RenderResolutionPreset::FullHD,   pipe.resolution.full_hd  },
            { RenderResolutionPreset::QHD_2K,   pipe.resolution.qhd_2k   },
            { RenderResolutionPreset::UHD_4K,   pipe.resolution.uhd_4k   },
            { RenderResolutionPreset::UHD_8K,   pipe.resolution.uhd_8k   },
        }};

        static const std::array<UI::SelectOption<ViewportDisplayMode>, 2> displayModeOptions{{
            { ViewportDisplayMode::AspectFit,    pipe.scaling.aspect_fit },
            { ViewportDisplayMode::FillViewport, pipe.scaling.fill       },
        }};

        static const std::array<UI::SelectOption<PipelineType>, 2> pipelineOptions{{
            { PipelineType::Deferred,    pipe.deferred     },
            { PipelineType::ForwardPlus, pipe.forward_plus },
        }};

        static const std::array<UI::SelectOption<uint32_t>, 4> msaaOptions{{
            { 1u, pipe.msaa_1x },
            { 2u, UI::Raw("2x") },
            { 4u, UI::Raw("4x") },
            { 8u, UI::Raw("8x") },
        }};

        static const std::array<UI::SelectOption<ForwardPlusTechnique>, 6> techniqueOptions{{
            { ForwardPlusTechnique::DHBAC, fw.tech.dhbac },
            { ForwardPlusTechnique::DHAC,  fw.tech.dhac  },
            { ForwardPlusTechnique::DBAC,  fw.tech.dbac  },
            { ForwardPlusTechnique::DBBC,  fw.tech.dbbc  },
            { ForwardPlusTechnique::DBC,   fw.tech.dbc   },
            { ForwardPlusTechnique::VFC,   fw.tech.vfc   },
        }};

        static const std::array<UI::SelectOption<ClusterLightCullingAlgorithm>, 4> cullingAlgoOptions{{
            { ClusterLightCullingAlgorithm::DoubleCulling, fw.algo.double_culling },
            { ClusterLightCullingAlgorithm::RadixSort,     fw.algo.radix_sort     },
            { ClusterLightCullingAlgorithm::Bitmatrix,     fw.algo.bitmatrix      },
            { ClusterLightCullingAlgorithm::LinkedList,    fw.algo.linked_list    },
        }};

        static const std::array<UI::SelectOption<ClusterLightCullingShape>, 2> cullingShapeOptions{{
            { ClusterLightCullingShape::Volume,  fw.shape.volume  },
            { ClusterLightCullingShape::Frustum, fw.shape.frustum },
        }};

        static const std::array<UI::SelectOption<ClusterLightDispatchMode>, 2> dispatchModeOptions{{
            { ClusterLightDispatchMode::Collaborative, fw.dispatch.collaborative },
            { ClusterLightDispatchMode::Native,        fw.dispatch.native        },
        }};

        static const std::array<UI::SelectOption<ClusterCollaborativeThreadCount>, 2> collabThreadOptions{{
            { ClusterCollaborativeThreadCount::Threads32, fw.threads.threads_32 },
            { ClusterCollaborativeThreadCount::Threads64, fw.threads.threads_64 },
        }};

        static const std::array<UI::SelectOption<ClusterSlicingMode>, 2> slicingModeOptions{{
            { ClusterSlicingMode::Logarithmic, fw.slicing.logarithmic },
            { ClusterSlicingMode::Linear,      fw.slicing.linear      },
        }};

        static const std::array<UI::SelectOption<uint32_t>, 7> tileSizeOptions{{
            { ComputeGroupSize::Image8D,   UI::Raw("8")   },
            { ComputeGroupSize::Image16D,  UI::Raw("16")  },
            { ComputeGroupSize::Image32D,  UI::Raw("32")  },
            { ComputeGroupSize::Image64D,  UI::Raw("64")  },
            { ComputeGroupSize::Image128D, UI::Raw("128") },
            { ComputeGroupSize::Image256D, UI::Raw("256") },
            { ComputeGroupSize::Image512D, UI::Raw("512") },
        }};

        static const std::array<UI::SelectOption<uint32_t>, 9> maxSliceOptions{{
            { 1u,  UI::Raw("1")  },
            { 2u,  UI::Raw("2")  },
            { 4u,  UI::Raw("4")  },
            { 8u,  UI::Raw("8")  },
            { 16u, UI::Raw("16") },
            { 24u, UI::Raw("24") },
            { 32u, UI::Raw("32") },
            { 48u, UI::Raw("48") },
            { 64u, UI::Raw("64") },
        }};

        static const std::array<UI::SelectOption<uint32_t>, 10> hizSampleMipOptions{{
            { 0u, UI::Raw("Mip 0 (1x1)")     },
            { 1u, UI::Raw("Mip 1 (2x2)")     },
            { 2u, UI::Raw("Mip 2 (4x4)")     },
            { 3u, UI::Raw("Mip 3 (8x8)")     },
            { 4u, UI::Raw("Mip 4 (16x16)")   },
            { 5u, UI::Raw("Mip 5 (32x32)")   },
            { 6u, UI::Raw("Mip 6 (64x64)")   },
            { 7u, UI::Raw("Mip 7 (128x128)") },
            { 8u, UI::Raw("Mip 8 (256x256)") },
            { 9u, UI::Raw("Mip 9 (512x512)") },
        }};

        auto& lighting = settings.lighting;

        UI::PropertyCard({
            .title   = pipe.card,
            .icon    = UI::Icon::Globe,
            .changed = &changed,
        }, [&](UI::PropertyScope& g) {
            g.Section(pipe.output_section, [&] {
                g.Select<RenderResolutionPreset>({
                    .label   = pipe.render_resolution,
                    .bind    = &lighting.renderResolution,
                    .options = resolutionOptions,
                });

                g.Select<ViewportDisplayMode>({
                    .label   = pipe.viewport_scaling,
                    .bind    = &lighting.viewportDisplayMode,
                    .options = displayModeOptions,
                });

                g.Select<PipelineType>({
                    .label   = pipe.architecture,
                    .bind    = &lighting.pipelineType,
                    .options = pipelineOptions,
                });

                if (lighting.pipelineType == PipelineType::ForwardPlus) {
                    g.Select<uint32_t>({
                        .label   = pipe.msaa,
                        .bind    = &lighting.msaaSamples,
                        .options = msaaOptions,
                    });
                }
            });

            g.Separator();

            if (lighting.pipelineType == PipelineType::ForwardPlus) {
                g.Section(fw.section, [&] {
                    g.Indent([&] {
                        g.Custom(fw.technique, [&] {
                            UI::IconButton({
                                .icon      = "?",
                                .iconColor = UI::ResolveToneColor(UI::TextTone::Error),
                                .onClick   = [&] { UI::OpenPopup(fw.help.title.id); },
                            });

                            UI::OnHover([&] {
                                UI::Tooltip([&] { DrawForwardPlusHelpContent(); });
                            });

                            UI::SameLine(4.0f);
                            UI::FillWidth();

                            g.Mark(UI::Select<ForwardPlusTechnique>({
                                .bind    = &lighting.forwardPlusTechnique,
                                .options = techniqueOptions,
                            }));

                            UI::Popup({
                                .id = fw.help.title.id,
                            }, [&] {
                                DrawForwardPlusHelpContent();
                            });
                        });

                        g.Select<ClusterLightCullingAlgorithm>({
                            .label   = fw.culling_path,
                            .bind    = &lighting.clusterLightCullingAlgorithm,
                            .options = cullingAlgoOptions,
                        });

                        g.Select<ClusterLightCullingShape>({
                            .label   = fw.culling_shape,
                            .bind    = &lighting.clusterLightCullingShape,
                            .options = cullingShapeOptions,
                        });

                        g.Select<ClusterLightDispatchMode>({
                            .label   = fw.dispatch_mode,
                            .bind    = &lighting.clusterLightDispatchMode,
                            .options = dispatchModeOptions,
                        });

                        g.Select<ClusterCollaborativeThreadCount>({
                            .label   = fw.collab_threads,
                            .bind    = &lighting.clusterCollaborativeThreadCount,
                            .options = collabThreadOptions,
                        });

                        g.Select<ClusterSlicingMode>({
                            .label   = fw.slicing_mode,
                            .bind    = &lighting.clusterSlicingMode,
                            .options = slicingModeOptions,
                        });

                        g.Select<uint32_t>({
                            .label   = fw.tile_size,
                            .bind    = &lighting.tileSize,
                            .options = tileSizeOptions,
                        });

                        g.Select<uint32_t>({
                            .label   = fw.max_slices,
                            .bind    = &lighting.maxSlicesPerTile,
                            .options = maxSliceOptions,
                        });

                        if (lighting.forwardPlusTechnique == ForwardPlusTechnique::DHBAC) {
                            int maxAllowedMip = 0;
                            uint32_t tileSize = lighting.tileSize;
                            while (tileSize > 1u && maxAllowedMip < static_cast<int>(hizSampleMipOptions.size()) - 1) {
                                tileSize >>= 1u;
                                ++maxAllowedMip;
                            }

                            const uint32_t clampedMip = static_cast<uint32_t>(std::clamp(static_cast<int>(lighting.dhbacHizSampleMip), 0, maxAllowedMip));
                            if (clampedMip != lighting.dhbacHizSampleMip) {
                                lighting.dhbacHizSampleMip = clampedMip;
                                changed = true;
                            }

                            const auto availableMips = std::span<const UI::SelectOption<uint32_t>>(hizSampleMipOptions).first(static_cast<size_t>(maxAllowedMip + 1));

                            g.Select<uint32_t>({
                                .label   = fw.dhbac_hiz_mip,
                                .bind    = &lighting.dhbacHizSampleMip,
                                .options = availableMips,
                            });
                        }

                        g.Checkbox({
                            .label = fw.opaque_culling,
                            .bind  = &lighting.enableForwardPlusOpaqueClustering,
                        });

                        g.Checkbox({
                            .label = fw.transparent_culling,
                            .bind  = &lighting.enableForwardPlusTransparentClustering,
                        });
                    });
                });
            } else {
                g.Section(pipe.deferred_info.section, [&] {
                    g.Indent([&] {
                        g.ReadOnly({
                            .label = pipe.deferred_info.mode,
                            .value = pipe.deferred_info.gbuffer_active,
                            .tone  = UI::TextTone::Muted,
                        });
                    });
                });
            }

            g.Separator();

            g.Section(pipe.lighting.section, [&] {
                g.SliderFloat({
                    .label = pipe.lighting.ambient,
                    .bind  = &lighting.ambientStrength,
                    .min   = 0.0f,
                    .max   = 1.0f,
                });

                g.SliderFloat({
                    .label = pipe.lighting.emissive,
                    .bind  = &lighting.emissiveStrength,
                    .min   = 0.0f,
                    .max   = 10.0f,
                });

                g.Checkbox({
                    .label = pipe.lighting.emissive_ao,
                    .bind  = &lighting.enableEmissiveAo,
                });

                g.Checkbox({
                    .label = pipe.lighting.directional,
                    .bind  = &lighting.enableDirectionalLights,
                });

                g.Checkbox({
                    .label = pipe.lighting.point,
                    .bind  = &lighting.enablePointLights,
                });

                g.Checkbox({
                    .label = pipe.lighting.spot,
                    .bind  = &lighting.enableSpotLights,
                });
            });
        });
    }

    void SettingsView::DrawCullingCard(SceneSettings& settings, bool& changed) {
        const auto& cullKeys = keys.settings.culling;

        static const std::array<UI::SelectOption<CullingDeviceType>, 2> deviceOptions{{
            { CullingDeviceType::CPU, cullKeys.devices.cpu, UI::Icon::Microchip },
            { CullingDeviceType::GPU, cullKeys.devices.gpu, UI::Icon::Desktop   },
        }};

        static const std::array<UI::SelectOption<SpatialAccelerationType>, 3> spatialOptions{{
            { SpatialAccelerationType::None,      cullKeys.spatial.none       },
            { SpatialAccelerationType::StaticBvh, cullKeys.spatial.static_bvh },
            { SpatialAccelerationType::MortonBvh, cullKeys.spatial.morton_bvh },
        }};

        auto& culling = settings.culling;

        UI::PropertyCard({
            .title   = cullKeys.card,
            .icon    = UI::Icon::Crop,
            .changed = &changed,
        }, [&](UI::PropertyScope& g) {
            g.Section(cullKeys.devices.section, [&] {
                auto drawDevice = [&](TextKey label, CullingDeviceType& target) {
                    g.Select<CullingDeviceType>({
                        .label   = label,
                        .bind    = &target,
                        .options = deviceOptions,
                    });
                };

                drawDevice(cullKeys.devices.geometry,     culling.geometryCullingDevice);
                drawDevice(cullKeys.devices.dir_shadow,   culling.directionLightShadowCullingDevice);
                drawDevice(cullKeys.devices.point_light,  culling.pointLightCullingDevice);
                drawDevice(cullKeys.devices.point_shadow, culling.pointLightShadowCullingDevice);
                drawDevice(cullKeys.devices.spot_light,   culling.spotLightCullingDevice);
                drawDevice(cullKeys.devices.spot_shadow,  culling.spotLightShadowCullingDevice);
            });

            g.Separator();

            g.Section(cullKeys.spatial.section, [&] {
                auto drawSpatial = [&](TextKey label, SpatialAccelerationType& target) {
                    g.Select<SpatialAccelerationType>({
                        .label   = label,
                        .bind    = &target,
                        .options = spatialOptions,
                    });
                };

                drawSpatial(cullKeys.spatial.geometry,     culling.geometrySpatialAcceleration);
                drawSpatial(cullKeys.spatial.dir_shadow,   culling.directionLightShadowSpatialAcceleration);
                drawSpatial(cullKeys.spatial.spot_shadow,  culling.spotLightShadowSpatialAcceleration);
                drawSpatial(cullKeys.spatial.point_shadow, culling.pointLightShadowSpatialAcceleration);
            });

            g.Separator();

            g.Checkbox({
                .label = cullKeys.frustum.global,
                .bind  = &culling.enableFrustumCulling,
            });

            if (culling.enableFrustumCulling) {
                g.Indent([&] {
                    g.Checkbox({
                        .label = cullKeys.frustum.chunk,
                        .bind  = &culling.enableChunkFrustumCulling,
                    });

                    g.Checkbox({
                        .label = cullKeys.frustum.model,
                        .bind  = &culling.enableModelFrustumCulling,
                    });

                    g.Checkbox({
                        .label = cullKeys.frustum.mesh,
                        .bind  = &culling.enableMeshFrustumCulling,
                    });

                    g.Checkbox({
                        .label = cullKeys.frustum.meshlet,
                        .bind  = &culling.enableMeshletFrustumCulling,
                    });

                    g.Checkbox({
                        .label = cullKeys.frustum.point_lights,
                        .bind  = &culling.enablePointLightFrustumCulling,
                    });

                    g.Checkbox({
                        .label = cullKeys.frustum.spot_lights,
                        .bind  = &culling.enableSpotLightFrustumCulling,
                    });
                });
            }

            g.Separator();

            g.Checkbox({
                .label = cullKeys.occlusion.global,
                .bind  = &culling.enableOcclusionCulling,
            });

            if (culling.enableOcclusionCulling) {
                g.Indent([&] {
                    g.Checkbox({
                        .label = cullKeys.occlusion.build_hiz,
                        .bind  = &culling.enableHiz,
                    });

                    g.Checkbox({
                        .label = cullKeys.occlusion.chunk,
                        .bind  = &culling.enableChunkOcclusionCulling,
                    });

                    g.Checkbox({
                        .label = cullKeys.occlusion.model,
                        .bind  = &culling.enableModelOcclusionCulling,
                    });

                    g.Checkbox({
                        .label = cullKeys.occlusion.mesh,
                        .bind  = &culling.enableMeshOcclusionCulling,
                    });

                    g.Checkbox({
                        .label = cullKeys.occlusion.meshlet,
                        .bind  = &culling.enableMeshletOcclusionCulling,
                    });

                    g.Checkbox({
                        .label = cullKeys.occlusion.point_lights,
                        .bind  = &culling.enablePointLightOcclusionCulling,
                    });

                    g.Checkbox({
                        .label = cullKeys.occlusion.spot_lights,
                        .bind  = &culling.enableSpotLightOcclusionCulling,
                    });
                });
            }

            g.Separator();

            g.Checkbox({
                .label = cullKeys.meshlet_cone,
                .bind  = &culling.enableMeshletConeCulling,
            });

            g.Separator();

            g.Section(cullKeys.lod.section, [&] {
                g.Checkbox({
                    .label = cullKeys.lod.geometry,
                    .bind  = &culling.enableGeometryDynamicLod,
                });

                g.Checkbox({
                    .label = cullKeys.lod.dir_shadow,
                    .bind  = &culling.enableDirectionLightShadowDynamicLod,
                });

                g.Checkbox({
                    .label = cullKeys.lod.point_shadow,
                    .bind  = &culling.enablePointLightShadowDynamicLod,
                });

                g.Checkbox({
                    .label = cullKeys.lod.spot_shadow,
                    .bind  = &culling.enableSpotLightShadowDynamicLod,
                });
            });
        });
    }

    void SettingsView::DrawPostProcessingCard(SceneSettings& settings, bool& changed) {
        const auto& postKeys = keys.settings.postprocess;
        auto& post = settings.postProcess;

        UI::PropertyCard({
            .title   = postKeys.card,
            .icon    = UI::Icon::Magic,
            .changed = &changed,
        }, [&](UI::PropertyScope& g) {
            g.Checkbox({
                .label = postKeys.bloom.enable,
                .bind  = &post.enableBloom,
            });

            if (post.enableBloom) {
                g.Indent([&] {
                    g.DragFloat({
                        .label  = postKeys.bloom.threshold,
                        .bind   = &post.bloomThreshold,
                        .speed  = 0.01f,
                        .min    = 0.0f,
                        .max    = 10.0f,
                        .format = "%.3f",
                    });

                    g.DragFloat({
                        .label  = postKeys.bloom.knee,
                        .bind   = &post.bloomKnee,
                        .speed  = 0.01f,
                        .min    = 0.0f,
                        .max    = 1.0f,
                        .format = "%.3f",
                    });

                    g.DragFloat({
                        .label  = postKeys.bloom.filter_radius,
                        .bind   = &post.bloomFilterRadius,
                        .speed  = 0.001f,
                        .min    = 0.0f,
                        .max    = 0.1f,
                        .format = "%.4f",
                    });

                    g.DragFloat({
                        .label  = postKeys.bloom.exposure,
                        .bind   = &post.bloomExposure,
                        .speed  = 0.01f,
                        .min    = 0.1f,
                        .max    = 10.0f,
                        .format = "%.3f",
                    });

                    g.DragFloat({
                        .label  = postKeys.bloom.strength,
                        .bind   = &post.bloomStrength,
                        .speed  = 0.01f,
                        .min    = 0.0f,
                        .max    = 5.0f,
                        .format = "%.3f",
                    });
                });
            }

            g.Separator();

            g.Checkbox({
                .label = postKeys.ssao.enable,
                .bind  = &post.enableSsao,
            });

            if (post.enableSsao) {
                g.Indent([&] {
                    g.Checkbox({
                        .label = postKeys.ssao.apply_lights,
                        .bind  = &post.enableSsaoLight,
                    });

                    g.DragFloat({
                        .label  = postKeys.ssao.radius,
                        .bind   = &post.aoRadius,
                        .speed  = 0.01f,
                        .min    = 0.0f,
                        .max    = 100.0f,
                        .format = "%.3f",
                    });

                    g.DragFloat({
                        .label  = postKeys.ssao.intensity,
                        .bind   = &post.aoIntensity,
                        .speed  = 0.1f,
                        .min    = 0.0f,
                        .max    = 100.0f,
                        .format = "%.3f",
                    });

                    g.DragFloat({
                        .label  = postKeys.ssao.max_distance,
                        .bind   = &post.maxOcclusionDistance,
                        .speed  = 0.1f,
                        .min    = 0.0f,
                        .max    = 100.0f,
                        .format = "%.3f",
                    });

                    g.DragFloat({
                        .label  = postKeys.ssao.depth_sharpness,
                        .bind   = &post.depthSharpness,
                        .speed  = 0.05f,
                        .min    = 0.0f,
                        .max    = 100.0f,
                        .format = "%.3f",
                    });

                    g.DragFloat({
                        .label  = postKeys.ssao.bias,
                        .bind   = &post.bias,
                        .speed  = 0.001f,
                        .min    = 0.0f,
                        .max    = 100.0f,
                        .format = "%.4f",
                    });

                    g.DragInt({
                        .label = postKeys.ssao.sample_count,
                        .bind  = &post.sampleCount,
                        .speed = 1.0f,
                        .min   = 1,
                        .max   = 100,
                    });
                });
            }
        });
    }

    void SettingsView::DrawDebugCard(SceneSettings& settings, bool& changed) {
        const auto& dbgKeys = keys.settings.debug;
        auto& debug = settings.debug;
        constexpr ImGuiColorEditFlags alphaSwatchFlags = ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaPreview;

        UI::PropertyCard({
            .title   = dbgKeys.card,
            .icon    = UI::Icon::Bug,
            .changed = &changed,
        }, [&](UI::PropertyScope& g) {
            g.Checkbox({
                .label = dbgKeys.camera,
                .bind  = &debug.useDebugCamera,
            });

            g.Separator();

            g.Section(dbgKeys.billboards.section, [&] {
                g.Checkbox({
                    .label = dbgKeys.billboards.cameras,
                    .bind  = &debug.enableBillboardCameras,
                });

                g.Checkbox({
                    .label = dbgKeys.billboards.directional,
                    .bind  = &debug.enableBillboardDirectionalLights,
                });

                g.Checkbox({
                    .label = dbgKeys.billboards.point,
                    .bind  = &debug.enableBillboardPointLights,
                });

                g.Checkbox({
                    .label = dbgKeys.billboards.spot,
                    .bind  = &debug.enableBillboardSpotLights,
                });
            });

            g.Separator();

            g.Section(dbgKeys.light_wireframes.section, [&] {
                g.Checkbox({
                    .label = dbgKeys.light_wireframes.point_sphere,
                    .bind  = &debug.enablePointLightSphereWireframe,
                });

                g.Checkbox({
                    .label = dbgKeys.light_wireframes.point_aabb,
                    .bind  = &debug.enablePointLightAabbWireframe,
                });

                g.Checkbox({
                    .label = dbgKeys.light_wireframes.spot_sphere,
                    .bind  = &debug.enableSpotLightSphereWireframe,
                });

                g.Checkbox({
                    .label = dbgKeys.light_wireframes.spot_aabb,
                    .bind  = &debug.enableSpotLightAabbWireframe,
                });

                g.Checkbox({
                    .label = dbgKeys.light_wireframes.spot_cone,
                    .bind  = &debug.enableSpotLightConeWireframe,
                });

                g.Checkbox({
                    .label = dbgKeys.light_wireframes.spot_pyramid,
                    .bind  = &debug.enableSpotLightPyramidWireframe,
                });
            });

            g.Separator();

            g.Section(dbgKeys.geom_wireframes.section, [&] {
                g.Checkbox({
                    .label = dbgKeys.geom_wireframes.mesh_aabb,
                    .bind  = &debug.enableWireframeMeshAabb,
                });

                g.Checkbox({
                    .label = dbgKeys.geom_wireframes.mesh_sphere,
                    .bind  = &debug.enableWireframeMeshSphere,
                });

                g.Checkbox({
                    .label = dbgKeys.geom_wireframes.meshlet_aabb,
                    .bind  = &debug.enableWireframeMeshletAabb,
                });

                g.Checkbox({
                    .label = dbgKeys.geom_wireframes.meshlet_sphere,
                    .bind  = &debug.enableWireframeMeshletSphere,
                });

                g.Checkbox({
                    .label = dbgKeys.geom_wireframes.static_chunk,
                    .bind  = &debug.enableStaticChunkAabbWireframe,
                });

                g.Checkbox({
                    .label = dbgKeys.geom_wireframes.morton_chunk,
                    .bind  = &debug.enableMortonChunkAabbWireframe,
                });

                g.Checkbox({
                    .label = dbgKeys.geom_wireframes.meshlet_cone,
                    .bind  = &debug.enableWireframeMeshletCone,
                });
            });

            g.Separator();

            g.Section(dbgKeys.clusters.section, [&] {
                g.Checkbox({
                    .label = dbgKeys.clusters.opaque,
                    .bind  = &debug.enableForwardPlusOpaqueClusterWireframe,
                });

                g.Checkbox({
                    .label = dbgKeys.clusters.transparent,
                    .bind  = &debug.enableForwardPlusTransparentClusterWireframe,
                });
            });

            g.Separator();

            g.Section(dbgKeys.physics.section, [&] {
                g.Checkbox({
                    .label = dbgKeys.physics.wireframe,
                    .bind  = &debug.enablePhysicsWireframe,
                });
            });

            g.Separator();

            g.Section(dbgKeys.outline.section, [&] {
                g.Checkbox({
                    .label = dbgKeys.outline.selected,
                    .bind  = &debug.enableSelectedOutline,
                });

                g.Checkbox({
                    .label = dbgKeys.outline.hierarchy,
                    .bind  = &debug.enableSelectedHierarchyOutline,
                });

                g.Color4({
                    .label = dbgKeys.outline.primary_color,
                    .bind  = &debug.outlinePrimaryColor,
                    .flags = alphaSwatchFlags,
                });

                g.Color4({
                    .label = dbgKeys.outline.secondary_color,
                    .bind  = &debug.outlineSecondaryColor,
                    .flags = alphaSwatchFlags,
                });

                g.Indent([&] {
                    g.DragFloat({
                        .label  = dbgKeys.outline.thickness,
                        .bind   = &debug.outlineThickness,
                        .speed  = 0.1f,
                        .min    = 1.0f,
                        .max    = 10.0f,
                        .format = "%.1f",
                    });
                });
            });

            g.Separator();

            g.Section(dbgKeys.grid.section, [&] {
                g.Checkbox({
                    .label = dbgKeys.grid.enable,
                    .bind  = &debug.enableInfiniteGrid,
                });

                if (debug.enableInfiniteGrid) {
                    g.Indent([&] {
                        g.DragFloat({
                            .label  = dbgKeys.grid.scale,
                            .bind   = &debug.gridScale,
                            .speed  = 0.1f,
                            .min    = 0.1f,
                            .max    = 100.0f,
                            .format = "%.1f",
                        });

                        g.DragFloat({
                            .label  = dbgKeys.grid.fade_distance,
                            .bind   = &debug.fadeDistance,
                            .speed  = 1.0f,
                            .min    = 10.0f,
                            .max    = 1000.0f,
                            .format = "%.1f",
                        });

                        g.DragFloat({
                            .label  = dbgKeys.grid.line_thickness,
                            .bind   = &debug.gridThickness,
                            .speed  = 0.05f,
                            .min    = 0.1f,
                            .max    = 10.0f,
                            .format = "%.2f",
                        });

                        g.DragFloat({
                            .label  = dbgKeys.grid.axis_thickness,
                            .bind   = &debug.axisThickness,
                            .speed  = 0.05f,
                            .min    = 0.1f,
                            .max    = 10.0f,
                            .format = "%.2f",
                        });

                        g.Color4({
                            .label = dbgKeys.grid.color,
                            .bind  = &debug.gridColor,
                            .flags = alphaSwatchFlags,
                        });

                        g.Checkbox({
                            .label = dbgKeys.grid.plane_xz,
                            .bind  = &debug.gridShowXZ,
                        });

                        g.Checkbox({
                            .label = dbgKeys.grid.plane_xy,
                            .bind  = &debug.gridShowXY,
                        });

                        g.Checkbox({
                            .label = dbgKeys.grid.plane_yz,
                            .bind  = &debug.gridShowYZ,
                        });

                        auto drawAxisRow = [&](TextKey label, bool& enabled, glm::vec4& color) {
                            g.Custom(label, [&] {
                                g.Mark(UI::Checkbox({
                                    .bind = &enabled,
                                }));

                                UI::SameLine();

                                g.Mark(UI::ColorEdit4({
                                    .bind  = &color,
                                    .flags = ImGuiColorEditFlags_NoInputs,
                                }));
                            });
                        };

                        drawAxisRow(dbgKeys.grid.axis_x, debug.gridShowAxisX, debug.axisXColor);
                        drawAxisRow(dbgKeys.grid.axis_y, debug.gridShowAxisY, debug.axisYColor);
                        drawAxisRow(dbgKeys.grid.axis_z, debug.gridShowAxisZ, debug.axisZColor);
                    });
                }
            });
        });
    }

    void SettingsView::DrawForwardPlusHelpContent() {
        struct HelpEntry {
            TextKey title;
            TextKey desc;
        };

        static constexpr std::array<HelpEntry, 6> entries{{
            { keys.settings.pipeline.fwplus.help.dhbac.title, keys.settings.pipeline.fwplus.help.dhbac.desc },
            { keys.settings.pipeline.fwplus.help.dhac.title,  keys.settings.pipeline.fwplus.help.dhac.desc  },
            { keys.settings.pipeline.fwplus.help.dbac.title,  keys.settings.pipeline.fwplus.help.dbac.desc  },
            { keys.settings.pipeline.fwplus.help.dbbc.title,  keys.settings.pipeline.fwplus.help.dbbc.desc  },
            { keys.settings.pipeline.fwplus.help.dbc.title,   keys.settings.pipeline.fwplus.help.dbc.desc   },
            { keys.settings.pipeline.fwplus.help.vfc.title,   keys.settings.pipeline.fwplus.help.vfc.desc   },
        }};

        UI::TextWrap(42.0f, [&] {
            UI::Text({
                .text     = keys.settings.pipeline.fwplus.help.title,
                .tone     = UI::TextTone::Error,
                .semiBold = true,
            });
            UI::Divider();

            for (size_t i = 0; i < entries.size(); ++i) {
                if (i > 0) UI::Space();

                UI::Bullet(UI::TextTone::Accent);
                UI::Group([&] {
                    UI::Text({
                        .text = entries[i].title,
                        .tone = UI::TextTone::Accent,
                    });
                    UI::Text({
                        .text = entries[i].desc,
                        .tone = UI::TextTone::Primary,
                    });
                });
            }
        });
    }
}
