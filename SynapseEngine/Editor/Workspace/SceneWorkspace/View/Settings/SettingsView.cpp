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
#include "Editor/Widgets/UiWidgets.h"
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
            DrawEnvironmentCard(settings, changed);
            DrawCullingCard(settings, changed);
            DrawPostProcessingCard(settings, changed);
            DrawDebugCard(settings, changed);
        });

        if (changed) vm.Dispatch(UpdateSceneSettingsIntent{ settings });
    }

    void SettingsView::DrawGlobalPipelineCard(SceneSettings& settings, bool& changed) {

        static const std::array<UI::SelectOption<RenderResolutionPreset>, 5> resolutionOptions{{
            { RenderResolutionPreset::Viewport, keys.settings.pipeline.resolution.viewport },
            { RenderResolutionPreset::FullHD,   keys.settings.pipeline.resolution.full_hd  },
            { RenderResolutionPreset::QHD_2K,   keys.settings.pipeline.resolution.qhd_2k   },
            { RenderResolutionPreset::UHD_4K,   keys.settings.pipeline.resolution.uhd_4k   },
            { RenderResolutionPreset::UHD_8K,   keys.settings.pipeline.resolution.uhd_8k   },
        }};

        static const std::array<UI::SelectOption<ViewportDisplayMode>, 2> displayModeOptions{{
            { ViewportDisplayMode::AspectFit,    keys.settings.pipeline.scaling.aspect_fit },
            { ViewportDisplayMode::FillViewport, keys.settings.pipeline.scaling.fill       },
        }};

        static const std::array<UI::SelectOption<PipelineType>, 2> pipelineOptions{{
            { PipelineType::Deferred,    keys.settings.pipeline.deferred     },
            { PipelineType::ForwardPlus, keys.settings.pipeline.forward_plus },
        }};

        static const std::array<UI::SelectOption<ForwardPlusOpaqueShadingMode>, 2> opaqueShadingModeOptions{{
            { ForwardPlusOpaqueShadingMode::DepthEquals,      keys.settings.pipeline.fwplus.shading_mode.depth_equals      },
            { ForwardPlusOpaqueShadingMode::VisibilityBuffer, keys.settings.pipeline.fwplus.shading_mode.visibility_buffer },
        }};

        static const std::array<UI::SelectOption<uint32_t>, 4> msaaOptions{{
            { 1u, keys.settings.pipeline.msaa_1x },
            { 2u, UI::Raw("2x") },
            { 4u, UI::Raw("4x") },
            { 8u, UI::Raw("8x") },
        }};

        static const std::array<UI::SelectOption<ForwardPlusTechnique>, 6> techniqueOptions{{
            { ForwardPlusTechnique::DHBAC, keys.settings.pipeline.fwplus.tech.dhbac },
            { ForwardPlusTechnique::DHAC,  keys.settings.pipeline.fwplus.tech.dhac  },
            { ForwardPlusTechnique::DBAC,  keys.settings.pipeline.fwplus.tech.dbac  },
            { ForwardPlusTechnique::DBBC,  keys.settings.pipeline.fwplus.tech.dbbc  },
            { ForwardPlusTechnique::DBC,   keys.settings.pipeline.fwplus.tech.dbc   },
            { ForwardPlusTechnique::VFC,   keys.settings.pipeline.fwplus.tech.vfc   },
        }};

        static const std::array<UI::SelectOption<ClusterLightCullingAlgorithm>, 4> cullingAlgoOptions{{
            { ClusterLightCullingAlgorithm::DoubleCulling, keys.settings.pipeline.fwplus.algo.double_culling },
            { ClusterLightCullingAlgorithm::RadixSort,     keys.settings.pipeline.fwplus.algo.radix_sort     },
            { ClusterLightCullingAlgorithm::Bitmatrix,     keys.settings.pipeline.fwplus.algo.bitmatrix      },
            { ClusterLightCullingAlgorithm::LinkedList,    keys.settings.pipeline.fwplus.algo.linked_list    },
        }};

        static const std::array<UI::SelectOption<ClusterLightCullingShape>, 2> cullingShapeOptions{{
            { ClusterLightCullingShape::Volume,  keys.settings.pipeline.fwplus.shape.volume  },
            { ClusterLightCullingShape::Frustum, keys.settings.pipeline.fwplus.shape.frustum },
        }};

        static const std::array<UI::SelectOption<ClusterLightDispatchMode>, 2> dispatchModeOptions{{
            { ClusterLightDispatchMode::Collaborative, keys.settings.pipeline.fwplus.dispatch.collaborative },
            { ClusterLightDispatchMode::Native,        keys.settings.pipeline.fwplus.dispatch.native        },
        }};

        static const std::array<UI::SelectOption<ClusterCollaborativeThreadCount>, 2> collabThreadOptions{{
            { ClusterCollaborativeThreadCount::Threads32, keys.settings.pipeline.fwplus.threads.threads_32 },
            { ClusterCollaborativeThreadCount::Threads64, keys.settings.pipeline.fwplus.threads.threads_64 },
        }};

        static const std::array<UI::SelectOption<ClusterSlicingMode>, 2> slicingModeOptions{{
            { ClusterSlicingMode::Logarithmic, keys.settings.pipeline.fwplus.slicing.logarithmic },
            { ClusterSlicingMode::Linear,      keys.settings.pipeline.fwplus.slicing.linear      },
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
            .title   = keys.settings.pipeline.card,
            .icon    = UI::Icon::Globe,
            .changed = &changed,
        }, [&](UI::PropertyScope& g) {
            g.Section(keys.settings.pipeline.output_section, [&] {
                g.Select<RenderResolutionPreset>({
                    .label   = keys.settings.pipeline.render_resolution,
                    .bind    = &lighting.renderResolution,
                    .options = resolutionOptions,
                });

                g.Select<ViewportDisplayMode>({
                    .label   = keys.settings.pipeline.viewport_scaling,
                    .bind    = &lighting.viewportDisplayMode,
                    .options = displayModeOptions,
                });

                g.Select<PipelineType>({
                    .label   = keys.settings.pipeline.architecture,
                    .bind    = &lighting.pipelineType,
                    .options = pipelineOptions,
                });

                if (lighting.pipelineType == PipelineType::ForwardPlus) {
                    g.Indent([&] {
                        g.Select<ForwardPlusOpaqueShadingMode>({
                            .label   = keys.settings.pipeline.fwplus.opaque_shading,
                            .bind    = &lighting.forwardPlusOpaqueShadingMode,
                            .options = opaqueShadingModeOptions,
                        });

                        if (lighting.forwardPlusOpaqueShadingMode == ForwardPlusOpaqueShadingMode::DepthEquals) {
                            g.Select<uint32_t>({
                                .label   = keys.settings.pipeline.msaa,
                                .bind    = &lighting.msaaSamples,
                                .options = msaaOptions,
                            });
                        }
                    });
                }

                g.Checkbox({
                    .label = keys.settings.pipeline.reverse_z,
                    .bind  = &lighting.enableReverseZ,
                });
            });

            g.Separator();

            if (lighting.pipelineType == PipelineType::ForwardPlus) {
                g.Section(keys.settings.pipeline.fwplus.section, [&] {
                    g.Indent([&] {
                        g.Custom(keys.settings.pipeline.fwplus.technique, [&] {
                            UI::IconButton({
                                .icon      = "?",
                                .iconColor = UI::ResolveToneColor(UI::TextTone::Error),
                                .onClick   = [&] { UI::OpenPopup(keys.settings.pipeline.fwplus.help.title.id); },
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
                                .id = keys.settings.pipeline.fwplus.help.title.id,
                            }, [&] {
                                DrawForwardPlusHelpContent();
                            });
                        });

                        g.Select<ClusterLightCullingAlgorithm>({
                            .label   = keys.settings.pipeline.fwplus.culling_path,
                            .bind    = &lighting.clusterLightCullingAlgorithm,
                            .options = cullingAlgoOptions,
                        });

                        g.Select<ClusterLightCullingShape>({
                            .label   = keys.settings.pipeline.fwplus.culling_shape,
                            .bind    = &lighting.clusterLightCullingShape,
                            .options = cullingShapeOptions,
                        });

                        g.Select<ClusterLightDispatchMode>({
                            .label   = keys.settings.pipeline.fwplus.dispatch_mode,
                            .bind    = &lighting.clusterLightDispatchMode,
                            .options = dispatchModeOptions,
                        });

                        g.Select<ClusterCollaborativeThreadCount>({
                            .label   = keys.settings.pipeline.fwplus.collab_threads,
                            .bind    = &lighting.clusterCollaborativeThreadCount,
                            .options = collabThreadOptions,
                        });

                        g.Select<ClusterSlicingMode>({
                            .label   = keys.settings.pipeline.fwplus.slicing_mode,
                            .bind    = &lighting.clusterSlicingMode,
                            .options = slicingModeOptions,
                        });

                        g.Select<uint32_t>({
                            .label   = keys.settings.pipeline.fwplus.tile_size,
                            .bind    = &lighting.tileSize,
                            .options = tileSizeOptions,
                        });

                        g.Select<uint32_t>({
                            .label   = keys.settings.pipeline.fwplus.max_slices,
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
                                .label   = keys.settings.pipeline.fwplus.dhbac_hiz_mip,
                                .bind    = &lighting.dhbacHizSampleMip,
                                .options = availableMips,
                            });
                        }

                        g.Checkbox({
                            .label = keys.settings.pipeline.fwplus.opaque_culling,
                            .bind  = &lighting.enableForwardPlusOpaqueClustering,
                        });

                        g.Checkbox({
                            .label = keys.settings.pipeline.fwplus.transparent_culling,
                            .bind  = &lighting.enableForwardPlusTransparentClustering,
                        });
                    });
                });
            } else {
                g.Section(keys.settings.pipeline.deferred_info.section, [&] {
                    g.Indent([&] {
                        g.ReadOnly({
                            .label = keys.settings.pipeline.deferred_info.mode,
                            .value = keys.settings.pipeline.deferred_info.gbuffer_active,
                            .tone  = UI::TextTone::Muted,
                        });
                    });
                });
            }

            g.Separator();

            g.Section(keys.settings.pipeline.lighting.section, [&] {
                g.SliderFloat({
                    .label = keys.settings.pipeline.lighting.ambient,
                    .bind  = &lighting.ambientStrength,
                    .min   = 0.0f,
                    .max   = 1.0f,
                });

                g.SliderFloat({
                    .label = keys.settings.pipeline.lighting.emissive,
                    .bind  = &lighting.emissiveStrength,
                    .min   = 0.0f,
                    .max   = 10.0f,
                });

                g.Checkbox({
                    .label = keys.settings.pipeline.lighting.emissive_ao,
                    .bind  = &lighting.enableEmissiveAo,
                });

                g.Checkbox({
                    .label = keys.settings.pipeline.lighting.directional,
                    .bind  = &lighting.enableDirectionalLights,
                });

                g.Checkbox({
                    .label = keys.settings.pipeline.lighting.point,
                    .bind  = &lighting.enablePointLights,
                });

                g.Checkbox({
                    .label = keys.settings.pipeline.lighting.spot,
                    .bind  = &lighting.enableSpotLights,
                });
            });
        });
    }

    void SettingsView::DrawEnvironmentCard(SceneSettings& settings, bool& changed) {
        static const std::array<UI::SelectOption<SkyMode>, 3> skyModeOptions{{
            { SkyMode::Cubemap,                keys.settings.environment.mode.cubemap         },
            { SkyMode::EquirectangularTexture, keys.settings.environment.mode.equirectangular },
            { SkyMode::OctahedralTexture,      keys.settings.environment.mode.octahedral      },
        }};

        auto& env = settings.environment;

        UI::PropertyCard({
            .title   = keys.settings.environment.card,
            .icon    = UI::Icon::Sun,
            .changed = &changed,
        }, [&](UI::PropertyScope& g) {
            g.Checkbox({
                .label = keys.settings.environment.enable,
                .bind  = &env.enableEnvironment,
            });

            if (env.enableEnvironment) {
                g.Indent([&] {
                    g.Checkbox({
                        .label = keys.settings.environment.enable_sky,
                        .bind  = &env.enableSky,
                    });

                    if (env.enableSky) {
                        g.Indent([&] {
                            g.Select<SkyMode>({
                                .label   = keys.settings.environment.sky_mode,
                                .bind    = &env.skyMode,
                                .options = skyModeOptions,
                            });

                            g.DragFloat({
                                .label  = keys.settings.environment.sky_intensity,
                                .bind   = &env.skyIntensity,
                                .speed  = 0.02f,
                                .min    = 0.0f,
                                .max    = 10.0f,
                                .format = "%.2f",
                            });

                            g.DragFloat({
                                .label  = keys.settings.environment.sky_exposure_ev,
                                .bind   = &env.skyExposureEV,
                                .speed  = 0.05f,
                                .min    = -10.0f,
                                .max    = 10.0f,
                                .format = "%.2f EV",
                            });
                        });
                    }

                    g.DragFloat({
                        .label  = keys.settings.environment.ambient_intensity,
                        .bind   = &env.ambientIntensity,
                        .speed  = 0.02f,
                        .min    = 0.0f,
                        .max    = 10.0f,
                        .format = "%.2f",
                    });

                    g.Color3({
                        .label = keys.settings.environment.sky_tint,
                        .bind  = &env.skyTint,
                    });

                    g.Vec3({
                        .label      = keys.settings.environment.sky_rotation,
                        .bind       = &env.skyRotation,
                        .resetValue = 0.0f,
                        .speed      = 0.5f,
                        .format     = "%.1f",
                    });
                });
            }
        });
    }

    void SettingsView::DrawCullingCard(SceneSettings& settings, bool& changed) {

        static const std::array<UI::SelectOption<CullingDeviceType>, 2> deviceOptions{{
            { CullingDeviceType::CPU, keys.settings.culling.devices.cpu, UI::Icon::Microchip },
            { CullingDeviceType::GPU, keys.settings.culling.devices.gpu, UI::Icon::Desktop   },
        }};

        static const std::array<UI::SelectOption<SpatialAccelerationType>, 3> spatialOptions{{
            { SpatialAccelerationType::None,      keys.settings.culling.spatial.none       },
            { SpatialAccelerationType::StaticBvh, keys.settings.culling.spatial.static_bvh },
            { SpatialAccelerationType::MortonBvh, keys.settings.culling.spatial.morton_bvh },
        }};

        auto& culling = settings.culling;

        UI::PropertyCard({
            .title   = keys.settings.culling.card,
            .icon    = UI::Icon::Crop,
            .changed = &changed,
        }, [&](UI::PropertyScope& g) {
            g.Section(keys.settings.culling.devices.section, [&] {
                auto drawDevice = [&](TextKey label, CullingDeviceType& target) {
                    g.Select<CullingDeviceType>({
                        .label   = label,
                        .bind    = &target,
                        .options = deviceOptions,
                    });
                };

                drawDevice(keys.settings.culling.devices.geometry,     culling.geometryCullingDevice);
                drawDevice(keys.settings.culling.devices.dir_shadow,   culling.directionLightShadowCullingDevice);
                drawDevice(keys.settings.culling.devices.point_light,  culling.pointLightCullingDevice);
                drawDevice(keys.settings.culling.devices.point_shadow, culling.pointLightShadowCullingDevice);
                drawDevice(keys.settings.culling.devices.spot_light,   culling.spotLightCullingDevice);
                drawDevice(keys.settings.culling.devices.spot_shadow,  culling.spotLightShadowCullingDevice);
            });

            g.Separator();

            g.Section(keys.settings.culling.spatial.section, [&] {
                auto drawSpatial = [&](TextKey label, SpatialAccelerationType& target) {
                    g.Select<SpatialAccelerationType>({
                        .label   = label,
                        .bind    = &target,
                        .options = spatialOptions,
                    });
                };

                drawSpatial(keys.settings.culling.spatial.geometry,     culling.geometrySpatialAcceleration);
                drawSpatial(keys.settings.culling.spatial.dir_shadow,   culling.directionLightShadowSpatialAcceleration);
                drawSpatial(keys.settings.culling.spatial.spot_shadow,  culling.spotLightShadowSpatialAcceleration);
                drawSpatial(keys.settings.culling.spatial.point_shadow, culling.pointLightShadowSpatialAcceleration);
            });

            g.Separator();

            g.Checkbox({
                .label = keys.settings.culling.frustum.global,
                .bind  = &culling.enableFrustumCulling,
            });

            if (culling.enableFrustumCulling) {
                g.Indent([&] {
                    g.Checkbox({
                        .label = keys.settings.culling.frustum.chunk,
                        .bind  = &culling.enableChunkFrustumCulling,
                    });

                    g.Checkbox({
                        .label = keys.settings.culling.frustum.model,
                        .bind  = &culling.enableModelFrustumCulling,
                    });

                    g.Checkbox({
                        .label = keys.settings.culling.frustum.mesh,
                        .bind  = &culling.enableMeshFrustumCulling,
                    });

                    g.Checkbox({
                        .label = keys.settings.culling.frustum.meshlet,
                        .bind  = &culling.enableMeshletFrustumCulling,
                    });

                    g.Checkbox({
                        .label = keys.settings.culling.frustum.point_lights,
                        .bind  = &culling.enablePointLightFrustumCulling,
                    });

                    g.Checkbox({
                        .label = keys.settings.culling.frustum.spot_lights,
                        .bind  = &culling.enableSpotLightFrustumCulling,
                    });
                });
            }

            g.Separator();

            g.Checkbox({
                .label = keys.settings.culling.occlusion.global,
                .bind  = &culling.enableOcclusionCulling,
            });

            if (culling.enableOcclusionCulling) {
                g.Indent([&] {
                    g.Checkbox({
                        .label = keys.settings.culling.occlusion.build_hiz,
                        .bind  = &culling.enableHiz,
                    });

                    g.Checkbox({
                        .label = keys.settings.culling.occlusion.chunk,
                        .bind  = &culling.enableChunkOcclusionCulling,
                    });

                    g.Checkbox({
                        .label = keys.settings.culling.occlusion.model,
                        .bind  = &culling.enableModelOcclusionCulling,
                    });

                    g.Checkbox({
                        .label = keys.settings.culling.occlusion.mesh,
                        .bind  = &culling.enableMeshOcclusionCulling,
                    });

                    g.Checkbox({
                        .label = keys.settings.culling.occlusion.meshlet,
                        .bind  = &culling.enableMeshletOcclusionCulling,
                    });

                    g.Checkbox({
                        .label = keys.settings.culling.occlusion.point_lights,
                        .bind  = &culling.enablePointLightOcclusionCulling,
                    });

                    g.Checkbox({
                        .label = keys.settings.culling.occlusion.spot_lights,
                        .bind  = &culling.enableSpotLightOcclusionCulling,
                    });
                });
            }

            g.Separator();

            g.Checkbox({
                .label = keys.settings.culling.meshlet_cone,
                .bind  = &culling.enableMeshletConeCulling,
            });

            g.Separator();

            g.Section(keys.settings.culling.lod.section, [&] {
                g.Checkbox({
                    .label = keys.settings.culling.lod.geometry,
                    .bind  = &culling.enableGeometryDynamicLod,
                });

                g.Checkbox({
                    .label = keys.settings.culling.lod.dir_shadow,
                    .bind  = &culling.enableDirectionLightShadowDynamicLod,
                });

                g.Checkbox({
                    .label = keys.settings.culling.lod.point_shadow,
                    .bind  = &culling.enablePointLightShadowDynamicLod,
                });

                g.Checkbox({
                    .label = keys.settings.culling.lod.spot_shadow,
                    .bind  = &culling.enableSpotLightShadowDynamicLod,
                });
            });
        });
    }

    void SettingsView::DrawPostProcessingCard(SceneSettings& settings, bool& changed) {
        auto& post = settings.postProcess;

        static const std::array<UI::SelectOption<ToneMappingAlgorithm>, 5> toneMapOptions{{
            { ToneMappingAlgorithm::ACES,        keys.settings.postprocess.tonemapping.algo.aces        },
            { ToneMappingAlgorithm::AgX,         keys.settings.postprocess.tonemapping.algo.agx         },
            { ToneMappingAlgorithm::PbrNeutral,  keys.settings.postprocess.tonemapping.algo.pbr_neutral },
            { ToneMappingAlgorithm::Reinhard,    keys.settings.postprocess.tonemapping.algo.reinhard    },
            { ToneMappingAlgorithm::Exponential, keys.settings.postprocess.tonemapping.algo.exponential },
        }};

        UI::PropertyCard({
            .title   = keys.settings.postprocess.card,
            .icon    = UI::Icon::Magic,
            .changed = &changed,
        }, [&](UI::PropertyScope& g) {
            g.Checkbox({
                .label = keys.settings.postprocess.tonemapping.enable,
                .bind  = &post.enableToneMapping,
            });

            if (post.enableToneMapping) {
                g.Indent([&] {
                    g.Select<ToneMappingAlgorithm>({
                        .label   = keys.settings.postprocess.tonemapping.algorithm,
                        .bind    = &post.toneMappingAlgorithm,
                        .options = toneMapOptions,
                    });

                    g.DragFloat({
                        .label  = keys.settings.postprocess.tonemapping.exposure,
                        .bind   = &post.exposure,
                        .speed  = 0.01f,
                        .min    = 0.05f,
                        .max    = 10.0f,
                        .format = "%.3f",
                    });

                    g.DragFloat({
                        .label  = keys.settings.postprocess.tonemapping.gamma,
                        .bind   = &post.gamma,
                        .speed  = 0.01f,
                        .min    = 1.0f,
                        .max    = 3.0f,
                        .format = "%.2f",
                    });
                });
            }

            g.Separator();

            g.Checkbox({
                .label = keys.settings.postprocess.bloom.enable,
                .bind  = &post.enableBloom,
            });

            if (post.enableBloom) {
                g.Indent([&] {
                    g.DragFloat({
                        .label  = keys.settings.postprocess.bloom.threshold,
                        .bind   = &post.bloomThreshold,
                        .speed  = 0.01f,
                        .min    = 0.0f,
                        .max    = 10.0f,
                        .format = "%.3f",
                    });

                    g.DragFloat({
                        .label  = keys.settings.postprocess.bloom.knee,
                        .bind   = &post.bloomKnee,
                        .speed  = 0.01f,
                        .min    = 0.0f,
                        .max    = 1.0f,
                        .format = "%.3f",
                    });

                    g.DragInt({
                        .label = keys.settings.postprocess.bloom.max_mips,
                        .bind  = &post.bloomMaxMipLevels,
                        .speed = 1.0f,
                        .min   = 1,
                        .max   = 10,
                    });

                    g.DragFloat({
                        .label  = keys.settings.postprocess.bloom.scatter,
                        .bind   = &post.bloomScatter,
                        .speed  = 0.01f,
                        .min    = 0.0f,
                        .max    = 1.0f,
                        .format = "%.3f",
                    });

                    g.DragFloat({
                        .label  = keys.settings.postprocess.bloom.filter_radius,
                        .bind   = &post.bloomFilterRadius,
                        .speed  = 0.02f,
                        .min    = 0.25f,
                        .max    = 3.0f,
                        .format = "%.2f",
                    });

                    g.DragFloat({
                        .label  = keys.settings.postprocess.bloom.strength,
                        .bind   = &post.bloomStrength,
                        .speed  = 0.01f,
                        .min    = 0.0f,
                        .max    = 2.0f,
                        .format = "%.3f",
                    });
                });
            }

            g.Separator();

            g.Checkbox({
                .label = keys.settings.postprocess.ssao.enable,
                .bind  = &post.enableSsao,
            });

            if (post.enableSsao) {
                static const std::array<UI::SelectOption<AmbientOcclusionAlgorithm>, 2> aoAlgoOptions{{
                    { AmbientOcclusionAlgorithm::SSAO, keys.settings.postprocess.ssao.algo.ssao },
                    { AmbientOcclusionAlgorithm::HBAO, keys.settings.postprocess.ssao.algo.hbao },
                }};

                g.Indent([&] {
                    g.Select<AmbientOcclusionAlgorithm>({
                        .label   = keys.settings.postprocess.ssao.algorithm,
                        .bind    = &post.aoAlgorithm,
                        .options = aoAlgoOptions,
                    });

                    g.Checkbox({
                        .label = keys.settings.postprocess.ssao.apply_lights,
                        .bind  = &post.enableSsaoLight,
                    });

                    g.DragFloat({
                        .label  = keys.settings.postprocess.ssao.radius,
                        .bind   = &post.aoRadius,
                        .speed  = 0.01f,
                        .min    = 0.05f,
                        .max    = 10.0f,
                        .format = "%.3f",
                    });

                    g.DragFloat({
                        .label  = keys.settings.postprocess.ssao.intensity,
                        .bind   = &post.aoIntensity,
                        .speed  = 0.05f,
                        .min    = 0.0f,
                        .max    = 10.0f,
                        .format = "%.3f",
                    });

                    g.DragFloat({
                        .label  = keys.settings.postprocess.ssao.depth_sharpness,
                        .bind   = &post.depthSharpness,
                        .speed  = 0.05f,
                        .min    = 0.0f,
                        .max    = 20.0f,
                        .format = "%.3f",
                    });

                    if (post.aoAlgorithm == AmbientOcclusionAlgorithm::SSAO) {
                        g.DragFloat({
                            .label  = keys.settings.postprocess.ssao.max_distance,
                            .bind   = &post.maxOcclusionDistance,
                            .speed  = 0.1f,
                            .min    = 0.1f,
                            .max    = 100.0f,
                            .format = "%.3f",
                        });

                        g.DragFloat({
                            .label  = keys.settings.postprocess.ssao.bias,
                            .bind   = &post.bias,
                            .speed  = 0.001f,
                            .min    = 0.0f,
                            .max    = 1.0f,
                            .format = "%.4f",
                        });

                        g.DragInt({
                            .label = keys.settings.postprocess.ssao.sample_count,
                            .bind  = &post.sampleCount,
                            .speed = 1.0f,
                            .min   = 1,
                            .max   = 64,
                        });
                    } else if (post.aoAlgorithm == AmbientOcclusionAlgorithm::HBAO) {
                        g.DragInt({
                            .label = keys.settings.postprocess.ssao.hbao_directions,
                            .bind  = &post.hbaoDirections,
                            .speed = 1.0f,
                            .min   = 2,
                            .max   = 16,
                        });

                        g.DragInt({
                            .label = keys.settings.postprocess.ssao.hbao_steps,
                            .bind  = &post.hbaoSteps,
                            .speed = 1.0f,
                            .min   = 1,
                            .max   = 16,
                        });

                        g.DragFloat({
                            .label  = keys.settings.postprocess.ssao.hbao_bias,
                            .bind   = &post.hbaoBias,
                            .speed  = 0.005f,
                            .min    = 0.0f,
                            .max    = 0.5f,
                            .format = "%.3f",
                        });

                        g.DragFloat({
                            .label  = keys.settings.postprocess.ssao.hbao_max_radius_px,
                            .bind   = &post.hbaoMaxRadiusPixels,
                            .speed  = 1.0f,
                            .min    = 8.0f,
                            .max    = 256.0f,
                            .format = "%.0f",
                        });
                    }
                });
            }
        });
    }

    void SettingsView::DrawDebugCard(SceneSettings& settings, bool& changed) {
        auto& debug = settings.debug;
        constexpr ImGuiColorEditFlags alphaSwatchFlags = ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaPreview;

        UI::PropertyCard({
            .title   = keys.settings.debug.card,
            .icon    = UI::Icon::Bug,
            .changed = &changed,
        }, [&](UI::PropertyScope& g) {
            g.Checkbox({
                .label = keys.settings.debug.camera,
                .bind  = &debug.useDebugCamera,
            });

            g.Checkbox({
                .label = keys.settings.debug.transparent_picking,
                .bind  = &debug.enableTransparentPicking,
            });

            g.Separator();

            g.Section(keys.settings.debug.billboards.section, [&] {
                g.Checkbox({
                    .label = keys.settings.debug.billboards.cameras,
                    .bind  = &debug.enableBillboardCameras,
                });

                g.Checkbox({
                    .label = keys.settings.debug.billboards.directional,
                    .bind  = &debug.enableBillboardDirectionalLights,
                });

                g.Checkbox({
                    .label = keys.settings.debug.billboards.point,
                    .bind  = &debug.enableBillboardPointLights,
                });

                g.Checkbox({
                    .label = keys.settings.debug.billboards.spot,
                    .bind  = &debug.enableBillboardSpotLights,
                });
            });

            g.Separator();

            g.Section(keys.settings.debug.light_wireframes.section, [&] {
                g.Checkbox({
                    .label = keys.settings.debug.light_wireframes.point_sphere,
                    .bind  = &debug.enablePointLightSphereWireframe,
                });

                g.Checkbox({
                    .label = keys.settings.debug.light_wireframes.point_aabb,
                    .bind  = &debug.enablePointLightAabbWireframe,
                });

                g.Checkbox({
                    .label = keys.settings.debug.light_wireframes.spot_sphere,
                    .bind  = &debug.enableSpotLightSphereWireframe,
                });

                g.Checkbox({
                    .label = keys.settings.debug.light_wireframes.spot_aabb,
                    .bind  = &debug.enableSpotLightAabbWireframe,
                });

                g.Checkbox({
                    .label = keys.settings.debug.light_wireframes.spot_cone,
                    .bind  = &debug.enableSpotLightConeWireframe,
                });

                g.Checkbox({
                    .label = keys.settings.debug.light_wireframes.spot_pyramid,
                    .bind  = &debug.enableSpotLightPyramidWireframe,
                });
            });

            g.Separator();

            g.Section(keys.settings.debug.geom_wireframes.section, [&] {
                g.Checkbox({
                    .label = keys.settings.debug.geom_wireframes.mesh_aabb,
                    .bind  = &debug.enableWireframeMeshAabb,
                });

                g.Checkbox({
                    .label = keys.settings.debug.geom_wireframes.mesh_sphere,
                    .bind  = &debug.enableWireframeMeshSphere,
                });

                g.Checkbox({
                    .label = keys.settings.debug.geom_wireframes.meshlet_aabb,
                    .bind  = &debug.enableWireframeMeshletAabb,
                });

                g.Checkbox({
                    .label = keys.settings.debug.geom_wireframes.meshlet_sphere,
                    .bind  = &debug.enableWireframeMeshletSphere,
                });

                g.Checkbox({
                    .label = keys.settings.debug.geom_wireframes.static_chunk,
                    .bind  = &debug.enableStaticChunkAabbWireframe,
                });

                g.Checkbox({
                    .label = keys.settings.debug.geom_wireframes.morton_chunk,
                    .bind  = &debug.enableMortonChunkAabbWireframe,
                });

                g.Checkbox({
                    .label = keys.settings.debug.geom_wireframes.meshlet_cone,
                    .bind  = &debug.enableWireframeMeshletCone,
                });
            });

            g.Separator();

            g.Section(keys.settings.debug.clusters.section, [&] {
                g.Checkbox({
                    .label = keys.settings.debug.clusters.opaque,
                    .bind  = &debug.enableForwardPlusOpaqueClusterWireframe,
                });

                g.Checkbox({
                    .label = keys.settings.debug.clusters.transparent,
                    .bind  = &debug.enableForwardPlusTransparentClusterWireframe,
                });
            });

            g.Separator();

            g.Section(keys.settings.debug.physics.section, [&] {
                g.Checkbox({
                    .label = keys.settings.debug.physics.wireframe,
                    .bind  = &debug.enablePhysicsWireframe,
                });
            });

            g.Separator();

            g.Section(keys.settings.debug.outline.section, [&] {
                g.Checkbox({
                    .label = keys.settings.debug.outline.selected,
                    .bind  = &debug.enableSelectedOutline,
                });

                if (debug.enableSelectedOutline) {
                    g.Indent([&] {
                        g.Color4({
                            .label = keys.settings.debug.outline.primary_color,
                            .bind  = &debug.outlinePrimaryColor,
                            .flags = ImGuiColorEditFlags_AlphaPreview,
                        });
                    });
                }

                g.Checkbox({
                    .label = keys.settings.debug.outline.hierarchy,
                    .bind  = &debug.enableSelectedHierarchyOutline,
                });

                if (debug.enableSelectedHierarchyOutline) {
                    g.Indent([&] {
                        g.Color4({
                            .label = keys.settings.debug.outline.secondary_color,
                            .bind  = &debug.outlineSecondaryColor,
                            .flags = ImGuiColorEditFlags_AlphaPreview,
                        });
                    });
                }

                if (debug.enableSelectedOutline || debug.enableSelectedHierarchyOutline) {
                    g.DragFloat({
                        .label  = keys.settings.debug.outline.thickness,
                        .bind   = &debug.outlineThickness,
                        .speed  = 0.1f,
                        .min    = 1.0f,
                        .max    = 10.0f,
                        .format = "%.1f",
                    });
                }
            });

            g.Separator();

            g.Section(keys.settings.debug.grid.section, [&] {
                g.Checkbox({
                    .label = keys.settings.debug.grid.enable,
                    .bind  = &debug.enableInfiniteGrid,
                });

                if (debug.enableInfiniteGrid) {
                    g.Indent([&] {
                        g.DragFloat({
                            .label  = keys.settings.debug.grid.scale,
                            .bind   = &debug.gridScale,
                            .speed  = 0.1f,
                            .min    = 0.1f,
                            .max    = 100.0f,
                            .format = "%.1f",
                        });

                        g.DragFloat({
                            .label  = keys.settings.debug.grid.fade_distance,
                            .bind   = &debug.fadeDistance,
                            .speed  = 1.0f,
                            .min    = 10.0f,
                            .max    = 1000.0f,
                            .format = "%.1f",
                        });

                        g.DragFloat({
                            .label  = keys.settings.debug.grid.line_thickness,
                            .bind   = &debug.gridThickness,
                            .speed  = 0.05f,
                            .min    = 0.1f,
                            .max    = 10.0f,
                            .format = "%.2f",
                        });

                        g.DragFloat({
                            .label  = keys.settings.debug.grid.axis_thickness,
                            .bind   = &debug.axisThickness,
                            .speed  = 0.05f,
                            .min    = 0.1f,
                            .max    = 10.0f,
                            .format = "%.2f",
                        });

                        g.Color4({
                            .label = keys.settings.debug.grid.color,
                            .bind  = &debug.gridColor,
                            .flags = alphaSwatchFlags,
                        });

                        g.Checkbox({
                            .label = keys.settings.debug.grid.plane_xz,
                            .bind  = &debug.gridShowXZ,
                        });

                        g.Checkbox({
                            .label = keys.settings.debug.grid.plane_xy,
                            .bind  = &debug.gridShowXY,
                        });

                        g.Checkbox({
                            .label = keys.settings.debug.grid.plane_yz,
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

                        drawAxisRow(keys.settings.debug.grid.axis_x, debug.gridShowAxisX, debug.axisXColor);
                        drawAxisRow(keys.settings.debug.grid.axis_y, debug.gridShowAxisY, debug.axisYColor);
                        drawAxisRow(keys.settings.debug.grid.axis_z, debug.gridShowAxisZ, debug.axisZColor);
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
