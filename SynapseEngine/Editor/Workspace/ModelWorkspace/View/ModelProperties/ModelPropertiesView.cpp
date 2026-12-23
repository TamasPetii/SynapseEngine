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

#include "ModelPropertiesView.h"
#include "Editor/Widgets/New/UiWidgets.h"
#include <algorithm>
#include <array>
#include <format>
#include <string>

namespace Syn
{
    void ModelPropertiesView::Draw(ModelPropertiesViewModel& vm) {
        const ModelPropertiesState& state = vm.GetState();

        UI::InspectorWindow({
            .title                   = keys.model.properties.window,
            .icon                    = UI::Icon::InfoCircle,
            .searchPlaceholder       = keys.model.properties.search_placeholder,
            .disableToolbarWhenEmpty = true,
            .isEmpty                 = !state.hasSelection,
            .emptyState              = {
                .icon  = UI::Icon::Cube,
                .title = keys.model.properties.no_selection,
            },
        }, [&] {
            if (state.isNodeSelected) {
                DrawNodeTransformCard(vm, state);
                DrawSelectedNodeCard(state);
            }
            DrawModelOverviewCard(vm, state);
        });
    }

    void ModelPropertiesView::DrawNodeTransformCard(ModelPropertiesViewModel& vm, const ModelPropertiesState& state) {
        UI::Card({
            .title = keys.model.properties.transform_card,
            .icon  = UI::Icon::ArrowsAlt,
        }, [&] {
            glm::vec3 pos = state.localPosition;
            glm::vec3 rot = state.localRotation;
            glm::vec3 scl = state.localScale;
            bool modified = false;

            UI::PropertyGrid({
                .id      = keys.model.properties.transform_card.id,
                .changed = &modified,
            }, [&](UI::PropertyScope& g) {
                g.Vec3({
                    .label = keys.model.properties.position,
                    .bind  = &pos,
                });

                g.Vec3({
                    .label = keys.model.properties.rotation,
                    .bind  = &rot,
                });

                g.Vec3({
                    .label      = keys.model.properties.scale,
                    .bind       = &scl,
                    .resetValue = 1.0f,
                });
            });

            if (modified) vm.Dispatch(ModelPropertiesSetNodeTransformIntent{ pos, rot, scl });

            if (state.hasModifiedTransforms && !UI::GetContext().Search().IsActive()) {
                UI::Space();
                const float halfW = (UI::RemainingWidth(0.0f, 80.0f) - 8.0f) * 0.5f;

                UI::Button({
                    .label   = keys.model.properties.reset_node,
                    .icon    = UI::Icon::Sync,
                    .width   = halfW,
                    .onClick = [&] { vm.Dispatch(ModelPropertiesResetNodeTransformIntent{}); },
                });

                UI::SameLine(8.0f);

                UI::Button({
                    .label   = keys.model.properties.reset_all,
                    .icon    = UI::Icon::Sync,
                    .width   = halfW,
                    .onClick = [&] { vm.Dispatch(ModelPropertiesResetAllTransformsIntent{}); },
                });
            }
        });
    }

    void ModelPropertiesView::DrawSelectedNodeCard(const ModelPropertiesState& state) {
        const TextKey kindKey = state.isMeshNode
            ? keys.model.hierarchy.tooltip.kind_mesh
            : keys.model.hierarchy.tooltip.kind_group;

        const std::string matStr = state.nodeMaterialName.empty()
            ? (state.nodeMaterialId != 0xFFFFFFFF ? std::format("Material #{}", state.nodeMaterialId) : std::string(LanguageManager::Instance().Get(keys.common.none)))
            : std::format("{} (#{})", state.nodeMaterialName, state.nodeMaterialId);

        UI::PropertyCard({
            .title = keys.model.properties.selected_node_card,
            .icon  = state.isMeshNode ? UI::Icon::DrawPolygon : UI::Icon::ProjectDiagram,
        }, [&](UI::PropertyScope& g) {
            g.ReadOnly({
                .label = keys.model.properties.node_name,
                .value = UI::Raw(state.nodeName),
            });

            g.ReadOnly({
                .label = keys.model.properties.node_type,
                .value = kindKey,
            });

            g.ReadOnly({
                .label = keys.model.properties.node_index,
                .value = UI::Raw(std::format("#{}", state.nodeIndex)),
                .mono  = true,
            });

            g.ReadOnly({
                .label = keys.model.properties.parent_node,
                .value = UI::Raw(state.parentNodeName),
            });

            if (state.isMeshNode) {
                g.ReadOnly({
                    .label = keys.model.properties.mesh_index,
                    .value = UI::Raw(std::format("#{}", state.meshIndex)),
                    .mono  = true,
                });

                g.ReadOnly({
                    .label = keys.model.properties.material,
                    .value = UI::Raw(matStr),
                });

                g.ReadOnly({
                    .label   = keys.model.properties.vertices,
                    .value   = UI::Raw(UI::FormatCompactCount(state.nodeVertexCount)),
                    .mono    = true,
                    .tooltip = UI::Raw(std::format("{} vertices", UI::FormatExactCount(state.nodeVertexCount))),
                });

                g.ReadOnly({
                    .label   = keys.model.properties.triangles_lod0,
                    .value   = UI::Raw(UI::FormatCompactCount(state.nodeIndexCount / 3u)),
                    .mono    = true,
                    .tooltip = UI::Raw(std::format("{} triangles", UI::FormatExactCount(state.nodeIndexCount / 3u))),
                });

                g.ReadOnly({
                    .label = keys.model.properties.meshlets_lod0,
                    .value = UI::Raw(UI::FormatCompactCount(state.nodeMeshletCount)),
                    .mono  = true,
                });

                g.ReadOnly({
                    .label = keys.model.properties.local_bounds,
                    .value = UI::Raw(UI::FormatVec3Extent(state.nodeAabbMin, state.nodeAabbMax)),
                    .mono  = true,
                });

                g.ReadOnly({
                    .label = keys.model.properties.bound_radius,
                    .value = UI::Raw(std::format("{:.2f}", state.nodeRadius)),
                    .mono  = true,
                });

                g.Separator();

                g.Section(keys.model.properties.lod_chain, [&] {
                    std::array<std::string, 4> triTexts{};
                    std::array<std::string, 4> meshletTexts{};
                    size_t maxTriW = 0;
                    size_t maxMeshletW = 0;

                    for (uint32_t lod = 0; lod < 4; ++lod) {
                        triTexts[lod] = UI::FormatCompactCount(state.lodStats[lod].triangleCount);
                        meshletTexts[lod] = UI::FormatCompactCount(state.lodStats[lod].meshletCount);
                        maxTriW = std::max(maxTriW, triTexts[lod].size());
                        maxMeshletW = std::max(maxMeshletW, meshletTexts[lod].size());
                    }

                    g.Indent([&] {
                        for (uint32_t lod = 0; lod < 4; ++lod) {
                            const auto& stat = state.lodStats[lod];
                            g.ReadOnly({
                                .label   = UI::Fmt(keys.model.properties.lod_level_fmt, lod),
                                .value   = UI::Raw(std::format("{:>{}} tris   {:>{}} meshlets",
                                    triTexts[lod], maxTriW, meshletTexts[lod], maxMeshletW)),
                                .mono    = true,
                                .tooltip = UI::Raw(std::format("{} triangles, {} meshlets",
                                    UI::FormatExactCount(stat.triangleCount),
                                    UI::FormatExactCount(stat.meshletCount))),
                            });
                        }
                    });
                });
            }
        });
    }

    void ModelPropertiesView::DrawModelOverviewCard(ModelPropertiesViewModel& vm, const ModelPropertiesState& state) {
        const uint32_t lod0Tris = (state.globalLod0IndexCount > 0 ? state.globalLod0IndexCount : state.globalIndexCount) / 3u;

        UI::Card({
            .title = keys.model.properties.overview_card,
            .icon  = UI::Icon::Cube,
        }, [&] {
            UI::PropertyGrid({
                .id = keys.model.properties.overview_card.id,
            }, [&](UI::PropertyScope& g) {
                g.ReadOnly({
                    .label = keys.model.properties.model_name,
                    .value = UI::Raw(state.modelName),
                });

                g.ReadOnly({
                    .label = keys.model.properties.model_id,
                    .value = UI::Raw(std::format("#{}", state.selectedModelId)),
                    .mono  = true,
                });

                if (!state.modelPath.empty()) {
                    g.ReadOnly({
                        .label    = keys.model.properties.source_path,
                        .value    = UI::Raw(state.modelPath),
                        .tone     = UI::TextTone::Muted,
                        .mono     = true,
                        .copyable = true,
                    });
                }

                g.ReadOnly({
                    .label = keys.model.properties.total_nodes,
                    .value = UI::Raw(std::to_string(state.totalNodeCount)),
                    .mono  = true,
                });

                g.ReadOnly({
                    .label = keys.model.properties.total_meshes,
                    .value = UI::Raw(std::to_string(state.globalMeshCount)),
                    .mono  = true,
                });

                g.ReadOnly({
                    .label   = keys.model.properties.vertices,
                    .value   = UI::Raw(UI::FormatCompactCount(state.globalVertexCount)),
                    .mono    = true,
                    .tooltip = UI::Raw(std::format("{} vertices", UI::FormatExactCount(state.globalVertexCount))),
                });

                g.ReadOnly({
                    .label   = keys.model.properties.triangles_lod0,
                    .value   = UI::Raw(UI::FormatCompactCount(lod0Tris)),
                    .mono    = true,
                    .tooltip = UI::Raw(std::format("{} triangles", UI::FormatExactCount(lod0Tris))),
                });

                g.ReadOnly({
                    .label   = keys.model.properties.allocated_vram,
                    .value   = UI::Raw(UI::FormatBytes(state.gpuMemoryBytes)),
                    .mono    = true,
                    .tooltip = UI::Raw(UI::FormatExactBytes(state.gpuMemoryBytes)),
                });

                g.ReadOnly({
                    .label = keys.model.properties.global_bounds,
                    .value = UI::Raw(UI::FormatVec3Extent(state.globalAabbMin, state.globalAabbMax)),
                    .mono  = true,
                });

                g.ReadOnly({
                    .label = keys.model.properties.bound_radius,
                    .value = UI::Raw(std::format("{:.2f}", state.globalRadius)),
                    .mono  = true,
                });
            });

            if (state.hasModifiedTransforms && !state.isNodeSelected && !UI::GetContext().Search().IsActive()) {
                UI::Space();
                UI::Button({
                    .label     = keys.model.properties.reset_all_node_transforms,
                    .icon      = UI::Icon::Sync,
                    .fullWidth = true,
                    .onClick   = [&] { vm.Dispatch(ModelPropertiesResetAllTransformsIntent{}); },
                });
            }
        });
    }
}
