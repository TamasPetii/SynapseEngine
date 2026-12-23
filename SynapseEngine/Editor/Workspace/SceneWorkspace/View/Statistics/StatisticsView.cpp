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

#include "StatisticsView.h"
#include "Editor/Widgets/New/UiWidgets.h"
#include <array>
#include <format>

namespace Syn
{
    namespace
    {
        const char* SpatialAccelLabel(SpatialAccelerationType mode, bool mixed) {
            if (mixed) return "Mixed";
            switch (mode) {
                case SpatialAccelerationType::StaticBvh: return "Static";
                case SpatialAccelerationType::MortonBvh: return "Morton";
                case SpatialAccelerationType::None:      return "Off";
                default:                                 return "Off";
            }
        }

        const char* CullingDeviceLabel(CullingDeviceType device) {
            return (device == CullingDeviceType::GPU) ? "GPU" : "CPU";
        }
    }

    void StatisticsView::Draw(StatisticsViewModel& vm) {
        const StatisticsState& state = vm.GetState();

        UI::Window({
            .title   = keys.statistics.window,
            .icon    = UI::Icon::Tachometer,
            .padding = ImVec2(8.0f, 8.0f),
        }, [&] {
            UI::Card({
                .title = keys.statistics.overview_card,
                .icon  = UI::Icon::ChartBar,
            }, [&] {
                DrawOverviewCard(vm, state);
            });

            UI::Card({
                .title = keys.statistics.passes_card,
                .icon  = UI::Icon::Microchip,
            }, [&] {
                DrawPassStatsCard(vm, state);
            });
        });
    }

    void StatisticsView::DrawOverviewCard(StatisticsViewModel& vm, const StatisticsState& state) {

        static const std::array<UI::SelectOption<StatCategory>, 5> categoryOptions{{
            { StatCategory::All,               keys.statistics.cat_all,          UI::Icon::List      },
            { StatCategory::Scene,             keys.statistics.cat_scene,        UI::Icon::Globe     },
            { StatCategory::DirectionalShadow, keys.statistics.cat_dir_shadow,   UI::Icon::Sun       },
            { StatCategory::PointShadow,       keys.statistics.cat_point_shadow, UI::Icon::Lightbulb },
            { StatCategory::SpotShadow,        keys.statistics.cat_spot_shadow,  UI::Icon::Spotlight },
        }};

        UI::Toolbar({
            .id          = keys.statistics.overview_card.id,
            .itemSpacing = 4.0f,
        }, [&](UI::ToolbarScope& t) {
            const float rowH = UI::FrameHeight();

            t.Left([&] {
                UI::IconButton({
                    .id      = keys.statistics.pause_tip.id,
                    .icon    = state.isPaused ? UI::Icon::Play : UI::Icon::Pause,
                    .tooltip = state.isPaused ? keys.statistics.resume_tip : keys.statistics.pause_tip,
                    .active  = state.isPaused,
                    .width   = rowH + 2.0f,
                    .height  = rowH,
                    .onClick = [&] { vm.Dispatch(StatisticsTogglePauseIntent{ !state.isPaused }); },
                });

                t.NextItem();

                UI::Select<StatCategory>({
                    .id       = keys.statistics.cat_all.id,
                    .value    = state.activeCategory,
                    .options  = categoryOptions,
                    .width    = t.AvailableLeftWidth(110.0f, 110.0f),
                    .onChange = [&](StatCategory cat) { vm.Dispatch(StatisticsSetCategoryIntent{ cat }); },
                });
            });

            t.Right([&] {
                UI::TimedCopyButton({
                    .id      = keys.statistics.copy_csv_tip.id,
                    .tooltip = keys.statistics.copy_csv_tip,
                    .height  = rowH,
                    .onCopy  = [&] { return vm.GenerateCsvExport(); },
                });

                t.NextItem();

                UI::IconButton({
                    .id      = keys.statistics.settings_tip.id,
                    .icon    = UI::Icon::Cog,
                    .tooltip = keys.statistics.settings_tip,
                    .width   = rowH + 2.0f,
                    .height  = rowH,
                    .onClick = [&] { UI::OpenPopup(keys.statistics.settings_tip.id); },
                });
            });
        });

        DrawSettingsPopup(vm, state);

        UI::Space();

        DrawCullingFunnelTable(state);

        UI::Space();

        DrawResourceSummary(state);
    }

    void StatisticsView::DrawSettingsPopup(StatisticsViewModel& vm, const StatisticsState& state) {

        static const std::array<UI::SelectOption<float>, 6> refreshOptions{{
            { 0.0f,  keys.statistics.every_frame },
            { 0.10f, UI::Raw("0.10 s") },
            { 0.25f, UI::Raw("0.25 s") },
            { 0.50f, UI::Raw("0.50 s") },
            { 1.00f, UI::Raw("1.00 s") },
            { 2.00f, UI::Raw("2.00 s") },
        }};

        UI::Popup({
            .id    = keys.statistics.settings_tip.id,
            .width = 220.0f,
        }, [&] {
            UI::SectionHeader(keys.statistics.refresh_rate);
            UI::Select<float>({
                .id       = keys.statistics.refresh_rate.id,
                .value    = state.refreshIntervalSec,
                .options  = refreshOptions,
                .width    = 220.0f,
                .onChange = [&](float v) { vm.Dispatch(StatisticsSetRefreshIntervalIntent{ v }); },
            });
        });
    }

    void StatisticsView::DrawCullingFunnelTable(const StatisticsState& state) {
        const auto& cull = state.culling;

        const std::array<UI::TableColumnDef, 3> columns{{
            {
                .id       = 0,
                .label    = keys.statistics.col_stage,
                .width    = 1.0f,
                .stretch  = true,
                .sortable = false,
            },
            {
                .id       = 1,
                .label    = keys.statistics.col_visible_total,
                .width    = 134.0f,
                .sortable = false,
            },
            {
                .id       = 2,
                .label    = keys.statistics.col_culled,
                .width    = 68.0f,
                .sortable = false,
            },
        }};

        UI::TreeTable({
            .id          = "statistics.funnel",
            .columns     = columns,
            .sortable    = false,
            .resizable   = false,
            .autoResizeY = true,
        }, [&](UI::TreeTableScope& t) {
            // 1. Chunks
            {
                const std::string chunkLabel = std::format("Chunks ({})", SpatialAccelLabel(cull.spatialAcceleration, cull.mixedSpatialModes));
                const std::string ratio = cull.activeChunks.active
                    ? std::format("{} / {}", UI::FormatCompactCount(cull.activeChunks.visible), UI::FormatCompactCount(cull.activeChunks.total))
                    : std::string(LanguageManager::Instance().Get(keys.statistics.disabled));
                const std::string pct = cull.activeChunks.active ? UI::FormatPercent(cull.activeChunks.culled, cull.activeChunks.total) : "-";

                const std::array<UI::TableCell, 2> cells{{
                    {
                        .text = ratio,
                        .mono = true,
                        .tone = cull.activeChunks.active ? UI::TextTone::Primary : UI::TextTone::Muted,
                    },
                    {
                        .text = pct,
                        .mono = true,
                        .tone = UI::TextTone::Muted,
                    },
                }};

                t.Leaf({
                    .id      = "chunks",
                    .label   = UI::Raw(chunkLabel),
                    .cells   = cells,
                    .onHover = [&] {
                        UI::InfoTooltip({
                            .title    = keys.statistics.tooltip.chunk_title,
                            .subtitle = UI::Raw(std::format("Mode: {}  |  Device: {}",
                                SpatialAccelLabel(cull.spatialAcceleration, cull.mixedSpatialModes),
                                CullingDeviceLabel(cull.cullingDevice))),
                        }, [&](UI::TooltipScope& tt) {
                            tt.Section([&](UI::TooltipTable& tbl) {
                                tbl.Row({
                                    .label     = keys.statistics.tooltip.static_bvh_chunks,
                                    .value     = UI::Raw(cull.staticChunks.active
                                        ? std::format("{} / {} ({} culled)", UI::FormatExactCount(cull.staticChunks.visible), UI::FormatExactCount(cull.staticChunks.total), UI::FormatPercent(cull.staticChunks.culled, cull.staticChunks.total))
                                        : std::format("Inactive ({} in scene)", UI::FormatExactCount(state.resources.staticChunkCount))),
                                    .highlight = true,
                                });

                                tbl.Row({
                                    .label     = keys.statistics.tooltip.morton_bvh_chunks,
                                    .value     = UI::Raw(cull.mortonChunks.active
                                        ? std::format("{} / {} ({} culled)", UI::FormatExactCount(cull.mortonChunks.visible), UI::FormatExactCount(cull.mortonChunks.total), UI::FormatPercent(cull.mortonChunks.culled, cull.mortonChunks.total))
                                        : std::format("Inactive ({} in scene)", UI::FormatExactCount(state.resources.mortonChunkCount))),
                                    .highlight = true,
                                });

                                if (cull.activeChunks.active) {
                                    tbl.Row({
                                        .label     = keys.statistics.tooltip.visible_surviving,
                                        .value     = UI::Raw(std::format("{} ({})", UI::FormatExactCount(cull.activeChunks.visible), UI::FormatPercent(cull.activeChunks.visible, cull.activeChunks.total))),
                                        .highlight = true,
                                    });

                                    tbl.Row({
                                        .label     = keys.statistics.tooltip.culled_total,
                                        .value     = UI::Raw(std::format("{} ({})", UI::FormatExactCount(cull.activeChunks.culled), UI::FormatPercent(cull.activeChunks.culled, cull.activeChunks.total))),
                                        .highlight = true,
                                    });

                                    if (cull.shaderCountersEnabled) {
                                        tbl.Row({
                                            .label     = keys.statistics.tooltip.culled_frustum,
                                            .value     = UI::Raw(std::format("{} ({})", UI::FormatExactCount(cull.activeChunks.culledFrustum), UI::FormatPercent(cull.activeChunks.culledFrustum, cull.activeChunks.total))),
                                            .highlight = true,
                                        });

                                        tbl.Row({
                                            .label     = keys.statistics.tooltip.culled_hiz,
                                            .value     = (cull.cullingDevice == CullingDeviceType::GPU)
                                                ? UI::Raw(std::format("{} ({})", UI::FormatExactCount(cull.activeChunks.culledHiz), UI::FormatPercent(cull.activeChunks.culledHiz, cull.activeChunks.total)))
                                                : UI::UiText(keys.statistics.tooltip.na_cpu),
                                            .highlight = true,
                                        });
                                    }
                                }
                            });
                        });
                    },
                });
            }

            // 2. Models
            {
                const std::string ratio = cull.models.active
                    ? std::format("{} / {}", UI::FormatCompactCount(cull.models.visible), UI::FormatCompactCount(cull.models.total))
                    : "0 / 0";
                const std::string pct = cull.models.active ? UI::FormatPercent(cull.models.culled, cull.models.total) : "-";

                const std::array<UI::TableCell, 2> cells{{
                    {
                        .text = ratio,
                        .mono = true,
                        .tone = cull.models.active ? UI::TextTone::Primary : UI::TextTone::Muted,
                    },
                    {
                        .text = pct,
                        .mono = true,
                        .tone = UI::TextTone::Muted,
                    },
                }};

                t.Leaf({
                    .id      = "models",
                    .label   = keys.statistics.stage_models,
                    .cells   = cells,
                    .onHover = [&] {
                        UI::InfoTooltip({
                            .title    = keys.statistics.tooltip.model_title,
                            .subtitle = UI::Raw(std::format("Device: {}  |  {}",
                                CullingDeviceLabel(cull.cullingDevice),
                                (cull.cullingDevice == CullingDeviceType::GPU) ? "Fast-Path + Deferred" : "CPU Frustum + Skinned Bounds")),
                        }, [&](UI::TooltipScope& tt) {
                            tt.Section([&](UI::TooltipTable& tbl) {
                                tbl.Row({
                                    .label     = keys.statistics.tooltip.visible_models,
                                    .value     = UI::Raw(std::format("{} ({})", UI::FormatExactCount(cull.models.visible), UI::FormatPercent(cull.models.visible, cull.models.total))),
                                    .highlight = true,
                                });

                                tbl.Row({
                                    .label     = keys.statistics.tooltip.total_in_domain,
                                    .value     = UI::Raw(UI::FormatExactCount(cull.models.total)),
                                    .highlight = true,
                                });

                                tbl.Row({
                                    .label     = keys.statistics.tooltip.culled_total,
                                    .value     = UI::Raw(std::format("{} ({})", UI::FormatExactCount(cull.models.culled), UI::FormatPercent(cull.models.culled, cull.models.total))),
                                    .highlight = true,
                                });

                                if (cull.shaderCountersEnabled) {
                                    tbl.Row({
                                        .label     = keys.statistics.tooltip.culled_frustum,
                                        .value     = UI::Raw(std::format("{} ({})", UI::FormatExactCount(cull.models.culledFrustum), UI::FormatPercent(cull.models.culledFrustum, cull.models.total))),
                                        .highlight = true,
                                    });

                                    tbl.Row({
                                        .label     = keys.statistics.tooltip.culled_hiz,
                                        .value     = (cull.cullingDevice == CullingDeviceType::GPU)
                                            ? UI::Raw(std::format("{} ({})", UI::FormatExactCount(cull.models.culledHiz), UI::FormatPercent(cull.models.culledHiz, cull.models.total)))
                                            : UI::UiText(keys.statistics.tooltip.na_cpu),
                                        .highlight = true,
                                    });

                                    if (cull.models.culledSmall > 0) {
                                        tbl.Row({
                                            .label     = keys.statistics.tooltip.culled_subpixel,
                                            .value     = UI::Raw(std::format("{} ({})", UI::FormatExactCount(cull.models.culledSmall), UI::FormatPercent(cull.models.culledSmall, cull.models.total))),
                                            .highlight = true,
                                        });
                                    }

                                    const uint64_t directCulled = cull.models.culledFrustum + cull.models.culledHiz + cull.models.culledSmall;
                                    if (cull.models.culled > directCulled) {
                                        const uint64_t parentCulled = cull.models.culled - directCulled;
                                        tbl.Row({
                                            .label     = keys.statistics.tooltip.culled_parent,
                                            .value     = UI::Raw(std::format("{} ({})", UI::FormatExactCount(parentCulled), UI::FormatPercent(parentCulled, cull.models.total))),
                                            .highlight = true,
                                        });
                                    }
                                }

                                tbl.Row({
                                    .label     = keys.statistics.tooltip.unique_assets,
                                    .value     = UI::Raw(UI::FormatExactCount(state.resources.uniqueModels)),
                                    .highlight = true,
                                });
                            });
                        });
                    },
                });
            }

            // 3. Meshes
            {
                const std::string ratio = cull.meshes.active
                    ? std::format("{} / {}", UI::FormatCompactCount(cull.meshes.visible), UI::FormatCompactCount(cull.meshes.total))
                    : "0 / 0";
                const std::string pct = cull.meshes.active ? UI::FormatPercent(cull.meshes.culled, cull.meshes.total) : "-";

                const std::array<UI::TableCell, 2> cells{{
                    {
                        .text = ratio,
                        .mono = true,
                        .tone = cull.meshes.active ? UI::TextTone::Primary : UI::TextTone::Muted,
                    },
                    {
                        .text = pct,
                        .mono = true,
                        .tone = UI::TextTone::Muted,
                    },
                }};

                t.Leaf({
                    .id      = "meshes",
                    .label   = keys.statistics.stage_meshes,
                    .cells   = cells,
                    .onHover = [&] {
                        UI::InfoTooltip({
                            .title    = keys.statistics.tooltip.mesh_title,
                            .subtitle = keys.statistics.tooltip.mesh_subtitle,
                        }, [&](UI::TooltipScope& tt) {
                            tt.Section([&](UI::TooltipTable& tbl) {
                                tbl.Row({
                                    .label     = keys.statistics.tooltip.visible_meshes,
                                    .value     = UI::Raw(std::format("{} ({})", UI::FormatExactCount(cull.meshes.visible), UI::FormatPercent(cull.meshes.visible, cull.meshes.total))),
                                    .highlight = true,
                                });

                                tbl.Row({
                                    .label     = keys.statistics.tooltip.total_instances,
                                    .value     = UI::Raw(UI::FormatExactCount(cull.meshes.total)),
                                    .highlight = true,
                                });

                                tbl.Row({
                                    .label     = keys.statistics.tooltip.culled_total,
                                    .value     = UI::Raw(std::format("{} ({})", UI::FormatExactCount(cull.meshes.culled), UI::FormatPercent(cull.meshes.culled, cull.meshes.total))),
                                    .highlight = true,
                                });

                                if (cull.shaderCountersEnabled) {
                                    tbl.Row({
                                        .label     = keys.statistics.tooltip.culled_frustum,
                                        .value     = UI::Raw(std::format("{} ({})", UI::FormatExactCount(cull.meshes.culledFrustum), UI::FormatPercent(cull.meshes.culledFrustum, cull.meshes.total))),
                                        .highlight = true,
                                    });

                                    tbl.Row({
                                        .label     = keys.statistics.tooltip.culled_hiz,
                                        .value     = (cull.cullingDevice == CullingDeviceType::GPU)
                                            ? UI::Raw(std::format("{} ({})", UI::FormatExactCount(cull.meshes.culledHiz), UI::FormatPercent(cull.meshes.culledHiz, cull.meshes.total)))
                                            : UI::UiText(keys.statistics.tooltip.na_cpu),
                                        .highlight = true,
                                    });

                                    if (cull.meshes.culledSmall > 0) {
                                        tbl.Row({
                                            .label     = keys.statistics.tooltip.culled_subpixel,
                                            .value     = UI::Raw(std::format("{} ({})", UI::FormatExactCount(cull.meshes.culledSmall), UI::FormatPercent(cull.meshes.culledSmall, cull.meshes.total))),
                                            .highlight = true,
                                        });
                                    }

                                    const uint64_t directCulled = cull.meshes.culledFrustum + cull.meshes.culledHiz + cull.meshes.culledSmall;
                                    if (cull.meshes.culled > directCulled) {
                                        const uint64_t parentCulled = cull.meshes.culled - directCulled;
                                        tbl.Row({
                                            .label     = keys.statistics.tooltip.culled_parent,
                                            .value     = UI::Raw(std::format("{} ({})", UI::FormatExactCount(parentCulled), UI::FormatPercent(parentCulled, cull.meshes.total))),
                                            .highlight = true,
                                        });
                                    }
                                }

                                tbl.Row({
                                    .label     = keys.statistics.tooltip.unique_submeshes,
                                    .value     = UI::Raw(UI::FormatExactCount(state.resources.uniqueMeshes)),
                                    .highlight = true,
                                });

                                tbl.Row({
                                    .label     = keys.statistics.tooltip.draw_commands,
                                    .value     = UI::Raw(std::format("{} ({} Trad / {} Meshlet)",
                                        UI::FormatExactCount(state.resources.totalDrawCommands),
                                        UI::FormatExactCount(state.resources.traditionalDrawCommands),
                                        UI::FormatExactCount(state.resources.meshletDrawCommands))),
                                    .highlight = true,
                                });
                            });
                        });
                    },
                });
            }

            // 4. Meshlets
            {
                const auto& ml = cull.meshlets;
                const bool active = cull.shaderCountersEnabled && ml.active;
                const std::string ratio = !cull.shaderCountersEnabled
                    ? std::string(LanguageManager::Instance().Get(keys.statistics.dist_off))
                    : (ml.active ? std::format("{} / {}", UI::FormatCompactCount(ml.visible), UI::FormatCompactCount(ml.total)) : "0 / 0");
                const std::string pct = active ? UI::FormatPercent(ml.culled, ml.total) : "-";

                const std::array<UI::TableCell, 2> cells{{
                    {
                        .text = ratio,
                        .mono = true,
                        .tone = active ? UI::TextTone::Primary : UI::TextTone::Muted,
                    },
                    {
                        .text = pct,
                        .mono = true,
                        .tone = UI::TextTone::Muted,
                    },
                }};

                t.Leaf({
                    .id      = "meshlets",
                    .label   = keys.statistics.stage_meshlets,
                    .cells   = cells,
                    .onHover = [&] {
                        UI::InfoTooltip({
                            .title    = keys.statistics.tooltip.meshlet_title,
                            .subtitle = cull.shaderCountersEnabled ? keys.statistics.tooltip.meshlet_sub_on : keys.statistics.tooltip.meshlet_sub_off,
                        }, [&](UI::TooltipScope& tt) {
                            tt.Section([&](UI::TooltipTable& tbl) {
                                tbl.Row({
                                    .label     = keys.statistics.tooltip.scene_lod0_meshlets,
                                    .value     = UI::Raw(UI::FormatExactCount(state.resources.totalMeshletInstances)),
                                    .highlight = true,
                                });

                                tbl.Row({
                                    .label     = keys.statistics.tooltip.task_tested,
                                    .value     = UI::Raw(UI::FormatExactCount(ml.total)),
                                    .highlight = true,
                                });

                                tbl.Row({
                                    .label     = keys.statistics.tooltip.emitted_surviving,
                                    .value     = UI::Raw(std::format("{} ({})", UI::FormatExactCount(ml.visible), UI::FormatPercent(ml.visible, ml.total))),
                                    .highlight = true,
                                });

                                tbl.Row({
                                    .label     = keys.statistics.tooltip.culled_backface,
                                    .value     = UI::Raw(std::format("{} ({})", UI::FormatExactCount(ml.culledCone), UI::FormatPercent(ml.culledCone, ml.total))),
                                    .highlight = true,
                                });

                                tbl.Row({
                                    .label     = keys.statistics.tooltip.culled_frustum,
                                    .value     = UI::Raw(std::format("{} ({})", UI::FormatExactCount(ml.culledFrustum), UI::FormatPercent(ml.culledFrustum, ml.total))),
                                    .highlight = true,
                                });

                                tbl.Row({
                                    .label     = keys.statistics.tooltip.culled_hiz,
                                    .value     = UI::Raw(std::format("{} ({})", UI::FormatExactCount(ml.culledHiz), UI::FormatPercent(ml.culledHiz, ml.total))),
                                    .highlight = true,
                                });
                            });
                        });
                    },
                });
            }

            // 5. Triangles
            {
                const uint64_t clipIn = state.totalClippingInvocations;
                const uint64_t clipOut = state.totalClippingPrimitives;
                const bool active = (clipIn > 0 || clipOut > 0);
                const std::string ratio = std::format("{} / {}", UI::FormatCompactCount(clipOut), UI::FormatCompactCount(clipIn));

                std::string pct = "-";
                if (clipIn > 0) {
                    const int64_t diff = static_cast<int64_t>(clipIn) - static_cast<int64_t>(clipOut);
                    if (diff >= 0) {
                        pct = UI::FormatPercent(static_cast<uint64_t>(diff), clipIn);
                    } else {
                        const double addPct = (static_cast<double>(-diff) / static_cast<double>(clipIn)) * 100.0;
                        pct = (addPct < 0.05) ? "+<0.1%" : std::format("+{:.1f}%", addPct);
                    }
                }

                const std::array<UI::TableCell, 2> cells{{
                    {
                        .text = ratio,
                        .mono = true,
                        .tone = active ? UI::TextTone::Primary : UI::TextTone::Muted,
                    },
                    {
                        .text = pct,
                        .mono = true,
                        .tone = UI::TextTone::Muted,
                    },
                }};

                t.Leaf({
                    .id      = "triangles",
                    .label   = keys.statistics.stage_triangles,
                    .cells   = cells,
                    .onHover = [&] {
                        DrawPassStatsTooltip(
                            keys.statistics.tooltip.hw_title,
                            keys.statistics.tooltip.hw_subtitle,
                            state.totalInputVertices,
                            state.totalInputPrimitives,
                            state.totalVSInvocations,
                            state.totalFSInvocations,
                            clipIn,
                            clipOut,
                            clipOut
                        );
                    },
                });
            }
        });
    }

    void StatisticsView::DrawResourceSummary(const StatisticsState& state) {
        const auto& res = state.resources;
        const auto& lights = state.lights;
        const auto& fp = state.forwardPlus;
        const bool countersEnabled = state.culling.shaderCountersEnabled;

        UI::PropertyGrid({
            .id = "statistics.resources",
        }, [&](UI::PropertyScope& g) {
            g.Section(keys.statistics.resources.scene_section, [&] {
                g.ReadOnly({
                    .label   = keys.statistics.resources.unique_models,
                    .value   = UI::Raw(UI::FormatExactCount(res.uniqueModels)),
                    .mono    = true,
                    .tooltip = keys.statistics.resources.unique_models_tip,
                });

                g.ReadOnly({
                    .label   = keys.statistics.resources.unique_meshes,
                    .value   = UI::Raw(UI::FormatExactCount(res.uniqueMeshes)),
                    .mono    = true,
                    .tooltip = keys.statistics.resources.unique_meshes_tip,
                });

                g.ReadOnly({
                    .label   = keys.statistics.resources.max_triangles,
                    .value   = UI::Raw(UI::FormatCompactCount(res.maxPossibleTriangles)),
                    .mono    = true,
                    .tooltip = UI::Raw(std::format("Unpadded LOD0 triangle budget for this domain: {}", UI::FormatExactCount(res.maxPossibleTriangles))),
                });

                g.ReadOnly({
                    .label   = keys.statistics.resources.max_vertices,
                    .value   = UI::Raw(UI::FormatCompactCount(res.maxPossibleVertices)),
                    .mono    = true,
                    .tooltip = UI::Raw(std::format("Unpadded LOD0 vertex budget for this domain: {}", UI::FormatExactCount(res.maxPossibleVertices))),
                });

                g.ReadOnly({
                    .label   = keys.statistics.resources.draw_commands,
                    .value   = UI::Raw(UI::FormatExactCount(res.totalDrawCommands)),
                    .mono    = true,
                    .tooltip = keys.statistics.resources.draw_commands_tip,
                });

                g.Indent([&] {
                    g.ReadOnly({
                        .label   = keys.statistics.resources.traditional,
                        .value   = UI::Raw(UI::FormatExactCount(res.traditionalDrawCommands)),
                        .mono    = true,
                        .tooltip = keys.statistics.resources.traditional_tip,
                    });

                    g.ReadOnly({
                        .label   = keys.statistics.resources.mesh_shader,
                        .value   = UI::Raw(UI::FormatExactCount(res.meshletDrawCommands)),
                        .mono    = true,
                        .tooltip = keys.statistics.resources.mesh_shader_tip,
                    });
                });
            });

            g.Separator();

            g.Section(keys.statistics.resources.lighting_section, [&] {
                g.ReadOnly({
                    .label   = keys.statistics.resources.lights_vis_tot,
                    .value   = UI::Raw(std::format("{} / {}", UI::FormatExactCount(lights.visibleLights), UI::FormatExactCount(lights.totalLights))),
                    .mono    = true,
                    .tooltip = UI::Raw(std::format("Visible lights: {}  |  Total lights in domain: {}", UI::FormatExactCount(lights.visibleLights), UI::FormatExactCount(lights.totalLights))),
                });

                g.Indent([&] {
                    g.ReadOnly({
                        .label   = keys.statistics.resources.shadow_casting,
                        .value   = UI::Raw(UI::FormatExactCount(lights.shadowCastingLights)),
                        .mono    = true,
                        .tooltip = keys.statistics.resources.shadow_casting_tip,
                    });

                    g.ReadOnly({
                        .label   = keys.statistics.resources.shadow_views,
                        .value   = UI::Raw(UI::FormatExactCount(lights.activeShadowViews)),
                        .mono    = true,
                        .tooltip = keys.statistics.resources.shadow_views_tip,
                    });
                });

                if ((state.activeCategory == StatCategory::All || state.activeCategory == StatCategory::Scene) && fp.pipelineActive && fp.opaqueMaxClusters > 0) {
                    const uint64_t totalClusters = static_cast<uint64_t>(fp.opaqueEnabled ? fp.opaqueActiveClusters : 0u)
                        + static_cast<uint64_t>((fp.separatedTransparent && fp.transparentEnabled) ? fp.transparentActiveClusters : 0u);

                    g.ReadOnly({
                        .label   = keys.statistics.resources.fwplus_clusters,
                        .value   = UI::Raw(UI::FormatExactCount(totalClusters)),
                        .mono    = true,
                        .tooltip = keys.statistics.resources.fwplus_clusters_tip,
                    });

                    g.Indent([&] {
                        if (fp.opaqueEnabled) {
                            g.ReadOnly({
                                .label   = keys.statistics.resources.opaque,
                                .value   = UI::Raw(std::format("{} / {} ({})",
                                    UI::FormatCompactCount(fp.opaqueActiveClusters),
                                    UI::FormatCompactCount(fp.opaqueMaxClusters),
                                    UI::FormatPercent(fp.opaqueActiveClusters, fp.opaqueMaxClusters))),
                                .mono    = true,
                                .tooltip = UI::Raw(std::format("Active opaque clusters: {} / {}", UI::FormatExactCount(fp.opaqueActiveClusters), UI::FormatExactCount(fp.opaqueMaxClusters))),
                            });
                        } else {
                            g.ReadOnly({
                                .label   = keys.statistics.resources.opaque,
                                .value   = keys.statistics.off,
                                .tone    = UI::TextTone::Muted,
                                .mono    = true,
                                .tooltip = keys.statistics.resources.opaque_off_tip,
                            });
                        }

                        if (!fp.separatedTransparent) {
                            g.ReadOnly({
                                .label   = keys.statistics.resources.transparent,
                                .value   = keys.statistics.shared,
                                .tone    = UI::TextTone::Muted,
                                .mono    = true,
                                .tooltip = keys.statistics.resources.transparent_shared_tip,
                            });
                        } else if (fp.transparentEnabled) {
                            g.ReadOnly({
                                .label   = keys.statistics.resources.transparent,
                                .value   = UI::Raw(std::format("{} / {} ({})",
                                    UI::FormatCompactCount(fp.transparentActiveClusters),
                                    UI::FormatCompactCount(fp.transparentMaxClusters),
                                    UI::FormatPercent(fp.transparentActiveClusters, fp.transparentMaxClusters))),
                                .mono    = true,
                                .tooltip = UI::Raw(std::format("Active transparent clusters: {} / {}", UI::FormatExactCount(fp.transparentActiveClusters), UI::FormatExactCount(fp.transparentMaxClusters))),
                            });
                        } else {
                            g.ReadOnly({
                                .label   = keys.statistics.resources.transparent,
                                .value   = keys.statistics.off,
                                .tone    = UI::TextTone::Muted,
                                .mono    = true,
                                .tooltip = keys.statistics.resources.transparent_off_tip,
                            });
                        }
                    });
                }
            });

            g.Separator();

            g.Section(keys.statistics.resources.shaders_section, [&] {
                g.Indent([&] {
                    g.ReadOnly({
                        .label   = keys.statistics.resources.vertex_shader,
                        .value   = UI::Raw(UI::FormatCompactCount(state.totalVSInvocations)),
                        .mono    = true,
                        .tooltip = UI::Raw(std::format("Hardware VS invocations: {}", UI::FormatExactCount(state.totalVSInvocations))),
                    });

                    g.ReadOnly({
                        .label   = keys.statistics.resources.fragment_shader,
                        .value   = UI::Raw(UI::FormatCompactCount(state.totalFSInvocations)),
                        .mono    = true,
                        .tooltip = UI::Raw(std::format("Hardware FS invocations: {}", UI::FormatExactCount(state.totalFSInvocations))),
                    });

                    if (countersEnabled) {
                        g.ReadOnly({
                            .label   = keys.statistics.resources.task_shader,
                            .value   = UI::Raw(UI::FormatCompactCount(state.totalTaskInvocations)),
                            .mono    = true,
                            .tooltip = UI::Raw(std::format("{} invocations ({} workgroups x 32 threads)",
                                UI::FormatExactCount(state.totalTaskInvocations),
                                UI::FormatExactCount(state.totalTaskWorkgroups))),
                        });

                        g.ReadOnly({
                            .label   = keys.statistics.resources.mesh_shader_inv,
                            .value   = UI::Raw(UI::FormatCompactCount(state.totalMeshInvocations)),
                            .mono    = true,
                            .tooltip = UI::Raw(std::format("{} invocations ({} surviving meshlets x 32 threads)",
                                UI::FormatExactCount(state.totalMeshInvocations),
                                UI::FormatExactCount(state.totalMeshWorkgroups))),
                        });
                    } else {
                        g.ReadOnly({
                            .label   = keys.statistics.resources.task_shader,
                            .value   = keys.statistics.dist_off,
                            .tone    = UI::TextTone::Muted,
                            .mono    = true,
                            .tooltip = keys.statistics.resources.task_dist_tip,
                        });

                        g.ReadOnly({
                            .label   = keys.statistics.resources.mesh_shader_inv,
                            .value   = keys.statistics.dist_off,
                            .tone    = UI::TextTone::Muted,
                            .mono    = true,
                            .tooltip = keys.statistics.resources.mesh_dist_tip,
                        });
                    }
                });
            });
        });
    }

    void StatisticsView::DrawPassStatsCard(StatisticsViewModel& vm, const StatisticsState& state) {

        const UI::ExpandCommand expandCmd = UI::TreeToolbar({
            .id          = keys.statistics.filter_passes.id,
            .searchValue = state.searchQuery,
            .placeholder = keys.statistics.filter_passes,
            .expandTip   = keys.statistics.expand_groups,
            .collapseTip = keys.statistics.collapse_groups,
            .onSearch    = [&](std::string query) { vm.Dispatch(StatisticsSetSearchQueryIntent{ std::move(query) }); },
        });

        const std::array<UI::TableColumnDef, 3> columns{{
            {
                .id      = 0,
                .label   = keys.statistics.col_pass,
                .width   = 1.0f,
                .stretch = true,
            },
            {
                .id         = 1,
                .label      = keys.statistics.col_tris,
                .width      = 86.0f,
                .preferDesc = true,
            },
            {
                .id         = 2,
                .label      = keys.statistics.col_share_pct,
                .width      = 80.0f,
                .preferDesc = true,
            },
        }};

        const uint64_t totalDomainTriangles = state.totalClippingPrimitives;

        UI::TreeTable({
            .id           = "statistics.passes",
            .columns      = columns,
            .emptyText    = keys.statistics.empty_passes,
            .isEmpty      = state.groupedGpuStats.empty(),
            .expandCmd    = expandCmd,
            .sortable     = true,
            .sortTristate = true,
            .resizable    = true,
            .autoResizeY  = true,
            .onSort       = [&](int colId, bool ascending, bool cleared) {
                if (cleared) {
                    vm.Dispatch(StatisticsSetSortModeIntent{ StatSortMode::ExecutionOrder });
                } else if (colId == 0) {
                    vm.Dispatch(StatisticsSetSortModeIntent{ ascending ? StatSortMode::NameAsc : StatSortMode::NameDesc });
                } else {
                    vm.Dispatch(StatisticsSetSortModeIntent{ ascending ? StatSortMode::TrianglesAsc : StatSortMode::TrianglesDesc });
                }
            },
        }, [&](UI::TreeTableScope& t) {
            t.ForEach(state.groupedGpuStats, [&](const UiStatGroup& group) {
                const std::array<UI::TableCell, 2> groupCells{{
                    {
                        .text = UI::FormatCompactCount(group.clippingPrimitives),
                        .mono = true,
                        .tone = UI::TextTone::Primary,
                    },
                    {
                        .text = UI::FormatPercent(group.clippingPrimitives, totalDomainTriangles),
                        .mono = true,
                        .tone = UI::TextTone::Muted,
                    },
                }};

                t.Node({
                    .id          = group.name,
                    .label       = UI::Raw(group.name),
                    .bold        = true,
                    .defaultOpen = true,
                    .hasChildren = !group.passes.empty(),
                    .cells       = groupCells,
                    .onHover     = [&] {
                        DrawPassStatsTooltip(
                            UI::Raw(group.name),
                            keys.statistics.tooltip.pass_group_summary,
                            group.inputAssemblyVertices,
                            group.inputAssemblyPrimitives,
                            group.vertexShaderInvocations,
                            group.fragmentShaderInvocations,
                            group.clippingInvocations,
                            group.clippingPrimitives,
                            totalDomainTriangles,
                            group.passes.size()
                        );
                    },
                }, [&] {
                    size_t passIdx = 0;
                    t.ForEach(group.passes, [&](const RenderPassStats& pass) {
                        const std::string passId = std::format("{}_{}", pass.passName, passIdx++);
                        const std::array<UI::TableCell, 2> passCells{{
                            {
                                .text = UI::FormatCompactCount(pass.clippingPrimitives),
                                .mono = true,
                                .tone = UI::TextTone::Secondary,
                            },
                            {
                                .text = UI::FormatPercent(pass.clippingPrimitives, totalDomainTriangles),
                                .mono = true,
                                .tone = UI::TextTone::Muted,
                            },
                        }};

                        t.Leaf({
                            .id      = passId,
                            .label   = UI::Raw(pass.passName),
                            .cells   = passCells,
                            .onHover = [&] {
                                DrawPassStatsTooltip(
                                    UI::Raw(pass.passName),
                                    UI::Raw(group.name),
                                    pass.inputAssemblyVertices,
                                    pass.inputAssemblyPrimitives,
                                    pass.vertexShaderInvocations,
                                    pass.fragmentShaderInvocations,
                                    pass.clippingInvocations,
                                    pass.clippingPrimitives,
                                    totalDomainTriangles
                                );
                            },
                        });
                    });
                });
            });
        });
    }

    void StatisticsView::DrawPassStatsTooltip(
        const UI::UiText& title,
        const UI::UiText& subtitle,
        uint64_t iaVertices,
        uint64_t iaPrimitives,
        uint64_t vsInvocations,
        uint64_t fsInvocations,
        uint64_t clipIn,
        uint64_t clipOut,
        uint64_t domainTotalTriangles,
        size_t passCount)
    {

        UI::InfoTooltip({
            .title    = title,
            .subtitle = subtitle,
        }, [&](UI::TooltipScope& tt) {
            tt.Section([&](UI::TooltipTable& tbl) {
                tbl.Row({
                    .label     = keys.statistics.tooltip.final_visible_tris,
                    .value     = UI::Raw(UI::FormatExactCount(clipOut)),
                    .highlight = true,
                });

                tbl.Row({
                    .label     = keys.statistics.tooltip.clipper_input,
                    .value     = UI::Raw(UI::FormatExactCount(clipIn)),
                    .highlight = true,
                });

                std::string diffStr = "0";
                if (clipIn > 0) {
                    const int64_t diff = static_cast<int64_t>(clipIn) - static_cast<int64_t>(clipOut);
                    if (diff >= 0) {
                        diffStr = std::format("{} culled ({})", UI::FormatExactCount(static_cast<uint64_t>(diff)), UI::FormatPercent(static_cast<uint64_t>(diff), clipIn));
                    } else {
                        const double addPct = (static_cast<double>(-diff) / static_cast<double>(clipIn)) * 100.0;
                        const std::string addPctStr = (addPct < 0.05) ? "<0.1%" : std::format("{:.1f}%", addPct);
                        diffStr = std::format("+{} added via clip ({})", UI::FormatExactCount(static_cast<uint64_t>(-diff)), addPctStr);
                    }
                }

                tbl.Row({
                    .label     = keys.statistics.tooltip.clipper_delta,
                    .value     = UI::Raw(std::move(diffStr)),
                    .highlight = true,
                });

                tbl.Row({
                    .label     = keys.statistics.tooltip.ia_primitives,
                    .value     = UI::Raw(UI::FormatExactCount(iaPrimitives)),
                    .highlight = true,
                });

                tbl.Row({
                    .label     = keys.statistics.tooltip.ia_vertices,
                    .value     = UI::Raw(UI::FormatExactCount(iaVertices)),
                    .highlight = true,
                });

                tbl.Row({
                    .label     = keys.statistics.tooltip.vs_invocations,
                    .value     = UI::Raw(UI::FormatExactCount(vsInvocations)),
                    .highlight = true,
                });

                tbl.Row({
                    .label     = keys.statistics.tooltip.fs_invocations,
                    .value     = UI::Raw(UI::FormatExactCount(fsInvocations)),
                    .highlight = true,
                });
            });

            const std::string shareStr = UI::FormatPercent(clipOut, domainTotalTriangles);
            if (passCount > 0) tt.Footer(UI::Raw(std::format("Domain Share: {}  |  {} passes", shareStr, passCount)));
            else tt.Footer(UI::Raw(std::format("Domain Share: {}", shareStr)));
        });
    }
}
