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

#include "AnimationPropertiesView.h"
#include "Editor/Widgets/New/UiWidgets.h"
#include <format>
#include <string>

namespace Syn
{
    namespace
    {
        TextKey GetChannelKey(AnimationChannelType channel) {
            switch (channel) {
                case AnimationChannelType::Position: return keys.animation.properties.position;
                case AnimationChannelType::Rotation: return keys.animation.properties.rotation;
                case AnimationChannelType::Scale:    return keys.animation.properties.scale;
                default:                             return keys.common.none;
            }
        }
    }

    void AnimationPropertiesView::Draw(AnimationPropertiesViewModel& vm) {
        const AnimationPropertiesState& state = vm.GetState();

        UI::InspectorWindow({
            .title                   = keys.animation.properties.window,
            .icon                    = UI::Icon::InfoCircle,
            .searchPlaceholder       = keys.animation.properties.search_placeholder,
            .disableToolbarWhenEmpty = true,
            .isEmpty                 = !state.hasSelection,
            .emptyState              = {
                .icon  = UI::Icon::Film,
                .title = keys.animation.properties.no_selection,
            },
        }, [&] {
            if (state.isKeyframeSelected) DrawKeyframeTransformCard(vm, state);

            if (state.isNodeSelected) {
                DrawNodeTransformCard(vm, state);
                DrawSelectedNodeCard(state);
            }

            DrawAnimationOverviewCard(vm, state);
        });
    }

    void AnimationPropertiesView::DrawKeyframeTransformCard(AnimationPropertiesViewModel& vm, const AnimationPropertiesState& state) {
        const TextKey chanKey = GetChannelKey(state.keyframeSelection.channel);

        UI::Card({
            .title = keys.animation.properties.keyframe_card,
            .icon  = UI::Icon::Key,
        }, [&] {
            int32_t frame = state.keyframeFrame;
            glm::vec3 val = state.keyframeValue;
            bool modified = false;
            const int32_t maxFrame = state.frameCount > 0 ? static_cast<int32_t>(state.frameCount - 1) : 0;

            UI::PropertyGrid({
                .id      = keys.animation.properties.keyframe_card.id,
                .changed = &modified,
            }, [&](UI::PropertyScope& g) {
                g.ReadOnly({
                    .label = keys.animation.properties.track,
                    .value = UI::Raw(state.keyframeTrackName),
                });

                g.ReadOnly({
                    .label = keys.animation.properties.channel,
                    .value = chanKey,
                });

                g.ReadOnly({
                    .label = keys.animation.properties.key_index,
                    .value = UI::Raw(std::format("#{} / {}", state.keyframeSelection.keyIndex + 1, state.keyframeChannelCount)),
                    .mono  = true,
                });

                g.SliderInt({
                    .label  = keys.animation.properties.frame,
                    .bind   = &frame,
                    .min    = 0,
                    .max    = maxFrame,
                    .format = "%d",
                });

                g.ReadOnly({
                    .label = keys.animation.properties.time,
                    .value = UI::Raw(std::format("{:.3f} s", state.keyframeTimeSeconds)),
                    .mono  = true,
                });

                g.Vec3({
                    .label      = chanKey,
                    .bind       = &val,
                    .resetValue = (state.keyframeSelection.channel == AnimationChannelType::Scale) ? 1.0f : 0.0f,
                });
            });

            if (modified) vm.Dispatch(AnimPropsSetKeyframeDataIntent{ frame, val });

            if (!UI::GetContext().Search().IsActive()) {
                UI::Space();
                const float halfW = (UI::RemainingWidth(0.0f, 80.0f) - 8.0f) * 0.5f;

                UI::Button({
                    .label   = keys.animation.properties.jump_playhead,
                    .icon    = UI::Icon::Clock,
                    .width   = halfW,
                    .onClick = [&] { vm.Dispatch(AnimPropsJumpToSelectedKeyIntent{}); },
                });

                UI::SameLine(8.0f);

                UI::Button({
                    .label    = keys.animation.properties.delete_key,
                    .icon     = UI::Icon::Trash,
                    .disabled = (state.keyframeChannelCount <= 1),
                    .width    = halfW,
                    .onClick  = [&] { vm.Dispatch(AnimPropsDeleteSelectedKeyIntent{}); },
                });
            }
        });
    }

    void AnimationPropertiesView::DrawNodeTransformCard(AnimationPropertiesViewModel& vm, const AnimationPropertiesState& state) {
        UI::Card({
            .title = keys.animation.properties.bone_transform_card,
            .icon  = UI::Icon::ArrowsAlt,
        }, [&] {
            glm::vec3 pos = state.nodePosition;
            glm::vec3 rot = state.nodeRotation;
            glm::vec3 scl = state.nodeScale;
            bool modified = false;

            UI::PropertyGrid({
                .id      = keys.animation.properties.bone_transform_card.id,
                .changed = &modified,
            }, [&](UI::PropertyScope& g) {
                g.Vec3({
                    .label = keys.animation.properties.position,
                    .bind  = &pos,
                });

                g.Vec3({
                    .label = keys.animation.properties.rotation,
                    .bind  = &rot,
                });

                g.Vec3({
                    .label      = keys.animation.properties.scale,
                    .bind       = &scl,
                    .resetValue = 1.0f,
                });
            });

            if (modified) vm.Dispatch(AnimPropsSetNodeTransformIntent{ pos, rot, scl });

            if (state.isAnimatedBone && !UI::GetContext().Search().IsActive()) {
                UI::Space();
                UI::Text({
                    .text = UI::Fmt(keys.animation.properties.insert_key_fmt, state.currentFrame),
                    .tone = UI::TextTone::Muted,
                });
                UI::Space();

                const float thirdW = (UI::RemainingWidth(0.0f, 120.0f) - 12.0f) / 3.0f;

                UI::Button({
                    .label   = keys.animation.properties.pos_short,
                    .icon    = UI::Icon::Plus,
                    .width   = thirdW,
                    .onClick = [&] { vm.Dispatch(AnimPropsInsertKeyAtPlayheadIntent{ AnimationChannelType::Position }); },
                });

                UI::SameLine(6.0f);

                UI::Button({
                    .label   = keys.animation.properties.rot_short,
                    .icon    = UI::Icon::Plus,
                    .width   = thirdW,
                    .onClick = [&] { vm.Dispatch(AnimPropsInsertKeyAtPlayheadIntent{ AnimationChannelType::Rotation }); },
                });

                UI::SameLine(6.0f);

                UI::Button({
                    .label   = keys.animation.properties.scale_short,
                    .icon    = UI::Icon::Plus,
                    .width   = thirdW,
                    .onClick = [&] { vm.Dispatch(AnimPropsInsertKeyAtPlayheadIntent{ AnimationChannelType::Scale }); },
                });
            }
        });
    }

    void AnimationPropertiesView::DrawSelectedNodeCard(const AnimationPropertiesState& state) {
        const TextKey kindKey = state.isAnimatedBone
            ? keys.animation.hierarchy.tooltip.kind_animated_bone
            : keys.animation.hierarchy.tooltip.kind_static_node;

        UI::PropertyCard({
            .title = keys.animation.properties.selected_node_card,
            .icon  = state.isAnimatedBone ? UI::Icon::Bone : UI::Icon::ProjectDiagram,
        }, [&](UI::PropertyScope& g) {
            g.ReadOnly({
                .label = keys.animation.properties.node_name,
                .value = UI::Raw(state.nodeName),
            });

            g.ReadOnly({
                .label = keys.animation.properties.node_type,
                .value = kindKey,
            });

            g.ReadOnly({
                .label = keys.animation.properties.node_index,
                .value = UI::Raw(std::format("#{}", state.selectedNodeIndex)),
                .mono  = true,
            });

            g.ReadOnly({
                .label = keys.animation.properties.parent_node,
                .value = UI::Raw(state.parentNodeName),
            });

            if (state.isAnimatedBone) {
                g.ReadOnly({
                    .label = keys.animation.properties.track_index,
                    .value = UI::Raw(std::format("#{}", state.trackIndex)),
                    .mono  = true,
                });

                g.ReadOnly({
                    .label = keys.animation.properties.position_keys,
                    .value = UI::Raw(std::to_string(state.positionKeyCount)),
                    .mono  = true,
                });

                g.ReadOnly({
                    .label = keys.animation.properties.rotation_keys,
                    .value = UI::Raw(std::to_string(state.rotationKeyCount)),
                    .mono  = true,
                });

                g.ReadOnly({
                    .label = keys.animation.properties.scale_keys,
                    .value = UI::Raw(std::to_string(state.scaleKeyCount)),
                    .mono  = true,
                });
            }
        });
    }

    void AnimationPropertiesView::DrawAnimationOverviewCard(AnimationPropertiesViewModel& vm, const AnimationPropertiesState& state) {
        const std::string baseModelStr = !state.baseModelName.empty()
            ? std::format("{} (#{})", state.baseModelName, state.baseModelId)
            : (state.baseModelId != 0xFFFFFFFF ? std::format("Model #{}", state.baseModelId) : std::string(LanguageManager::Instance().Get(keys.common.none)));

        UI::Card({
            .title = keys.animation.properties.overview_card,
            .icon  = UI::Icon::Film,
        }, [&] {
            UI::PropertyGrid({
                .id = keys.animation.properties.overview_card.id,
            }, [&](UI::PropertyScope& g) {
                g.ReadOnly({
                    .label = keys.animation.properties.animation_name,
                    .value = UI::Raw(state.animationName),
                });

                g.ReadOnly({
                    .label = keys.animation.properties.animation_id,
                    .value = UI::Raw(std::format("#{}", state.selectedAnimationId)),
                    .mono  = true,
                });

                if (!state.animationPath.empty()) {
                    g.ReadOnly({
                        .label    = keys.animation.properties.source_path,
                        .value    = UI::Raw(state.animationPath),
                        .tone     = UI::TextTone::Muted,
                        .mono     = true,
                        .copyable = true,
                    });
                }

                g.ReadOnly({
                    .label = keys.animation.properties.base_model,
                    .value = UI::Raw(baseModelStr),
                });

                g.ReadOnly({
                    .label = keys.animation.properties.duration,
                    .value = UI::Raw(std::format("{:.2f} s", state.durationInSeconds)),
                    .mono  = true,
                });

                g.ReadOnly({
                    .label = keys.animation.properties.frames,
                    .value = UI::Raw(std::to_string(state.frameCount)),
                    .mono  = true,
                });

                g.ReadOnly({
                    .label = keys.animation.properties.sample_rate,
                    .value = UI::Raw(std::format("{:.0f} fps", state.sampleRate)),
                    .mono  = true,
                });

                g.ReadOnly({
                    .label = keys.animation.properties.tick_rate,
                    .value = UI::Raw(std::format("{:.1f} ticks/s", state.ticksPerSecond)),
                    .mono  = true,
                });

                g.ReadOnly({
                    .label = keys.animation.properties.animated_bones,
                    .value = UI::Raw(std::format("{} / {}", state.trackCount, state.nodeCount)),
                    .mono  = true,
                });

                g.ReadOnly({
                    .label   = keys.animation.properties.allocated_vram,
                    .value   = UI::Raw(UI::FormatBytes(state.gpuMemoryBytes)),
                    .mono    = true,
                    .tooltip = UI::Raw(UI::FormatExactBytes(state.gpuMemoryBytes)),
                });

                g.ReadOnly({
                    .label = keys.animation.properties.global_bounds,
                    .value = UI::Raw(UI::FormatVec3Extent(state.globalAabbMin, state.globalAabbMax)),
                    .mono  = true,
                });

                g.ReadOnly({
                    .label = keys.animation.properties.bound_radius,
                    .value = UI::Raw(std::format("{:.2f}", state.globalRadius)),
                    .mono  = true,
                });
            });

            if (state.hasModifiedAnimation && !UI::GetContext().Search().IsActive()) {
                UI::Space();
                UI::Button({
                    .label     = keys.animation.properties.reset_edits,
                    .icon      = UI::Icon::Sync,
                    .fullWidth = true,
                    .onClick   = [&] { vm.Dispatch(AnimPropsResetAnimationIntent{}); },
                });
            }
        });
    }
}
