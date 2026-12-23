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

#include "MaterialPropertiesView.h"
#include "Editor/Widgets/New/UiWidgets.h"
#include <array>
#include <format>
#include <vector>

namespace Syn
{
    void MaterialPropertiesView::Draw(MaterialPropertiesViewModel& vm) {
        const MaterialPropertiesState& state = vm.GetState();

        Material editedMat = state.materialData;
        bool isModified = false;

        UI::InspectorWindow({
            .title                   = keys.material.properties.window,
            .icon                    = UI::Icon::InfoCircle,
            .searchPlaceholder       = keys.material.properties.search_placeholder,
            .disableToolbarWhenEmpty = true,
            .isEmpty                 = !state.hasSelection,
            .emptyState              = {
                .icon  = UI::Icon::Brush,
                .title = keys.material.properties.no_selection,
            },
        }, [&] {
            DrawSurfaceCard(state, editedMat, isModified);
            DrawTextureMapsCard(state, editedMat, isModified);
        });

        if (state.hasSelection && isModified) vm.Dispatch(UpdateMaterialPropertyIntent{ editedMat });
    }

    void MaterialPropertiesView::DrawSurfaceCard(const MaterialPropertiesState& state, Material& editedMat, bool& isModified) {
        UI::PropertyCard({
            .title   = keys.material.properties.surface_card,
            .icon    = UI::Icon::Sliders,
            .changed = &isModified,
        }, [&](UI::PropertyScope& g) {
            g.Section(keys.material.properties.identity_section, [&] {
                g.ReadOnly({
                    .label = keys.material.properties.material_label,
                    .value = UI::Raw(state.materialName),
                });

                g.ReadOnly({
                    .label = keys.material.properties.resource_id,
                    .value = UI::Raw(std::format("#{}", state.selectedMaterialId)),
                    .mono  = true,
                });
            });

            g.Separator();

            g.Section(keys.material.properties.base_section, [&] {
                g.Color4({
                    .label = keys.material.properties.base_color,
                    .bind  = &editedMat.color,
                });

                g.Color3({
                    .label = keys.material.properties.emissive_color,
                    .bind  = &editedMat.emissiveColor,
                });

                g.SliderFloat({
                    .label  = keys.material.properties.emissive_intensity,
                    .bind   = &editedMat.emissiveIntensity,
                    .min    = 0.0f,
                    .max    = 20.0f,
                    .format = "%.2f",
                });

                g.DragVec2({
                    .label  = keys.material.properties.uv_scale,
                    .bind   = &editedMat.uvScale,
                    .speed  = 0.05f,
                    .min    = 0.01f,
                    .max    = 100.0f,
                    .format = "%.2f",
                });
            });

            g.Separator();

            g.Section(keys.material.properties.metallic_section, [&] {
                g.SliderFloat({
                    .label  = keys.material.properties.metalness,
                    .bind   = &editedMat.metalness,
                    .min    = 0.0f,
                    .max    = 1.0f,
                    .format = "%.2f",
                });

                g.SliderFloat({
                    .label  = keys.material.properties.roughness,
                    .bind   = &editedMat.roughness,
                    .min    = 0.0f,
                    .max    = 1.0f,
                    .format = "%.2f",
                });

                g.SliderFloat({
                    .label  = keys.material.properties.ao_strength,
                    .bind   = &editedMat.aoStrength,
                    .min    = 0.0f,
                    .max    = 1.0f,
                    .format = "%.2f",
                });
            });

            g.Separator();

            g.Section(keys.material.properties.clearcoat_section, [&] {
                g.SliderFloat({
                    .label  = keys.material.properties.clearcoat,
                    .bind   = &editedMat.clearcoatFactor,
                    .min    = 0.0f,
                    .max    = 1.0f,
                    .format = "%.2f",
                });

                g.SliderFloat({
                    .label  = keys.material.properties.cc_roughness,
                    .bind   = &editedMat.clearcoatRoughness,
                    .min    = 0.0f,
                    .max    = 1.0f,
                    .format = "%.2f",
                });

                g.SliderFloat({
                    .label  = keys.material.properties.ior,
                    .bind   = &editedMat.ior,
                    .min    = 1.0f,
                    .max    = 3.0f,
                    .format = "%.2f",
                });

                g.SliderFloat({
                    .label  = keys.material.properties.specular_factor,
                    .bind   = &editedMat.specularFactor,
                    .min    = 0.0f,
                    .max    = 1.0f,
                    .format = "%.2f",
                });

                g.Color3({
                    .label = keys.material.properties.specular_color,
                    .bind  = &editedMat.specularColor,
                });
            });

            g.Separator();

            g.Section(keys.material.properties.flags_section, [&] {
                g.Checkbox({
                    .label = keys.material.properties.double_sided,
                    .bind  = &editedMat.doubleSided,
                });

                g.Checkbox({
                    .label = keys.material.properties.transparent,
                    .bind  = &editedMat.isTransparent,
                });

                g.Checkbox({
                    .label = keys.material.properties.alpha_tested,
                    .bind  = &editedMat.isAlphaTested,
                });
            });
        });
    }

    void MaterialPropertiesView::DrawTextureMapsCard(const MaterialPropertiesState& state, Material& editedMat, bool& isModified) {
        struct ChannelBinding {
            TextKey label;
            MaterialTextureSlot slot;
            uint32_t* texId;
            uint32_t* sampId;
        };

        const std::array<ChannelBinding, 13> channels{{
            { keys.material.properties.slot.albedo,              MaterialTextureSlot::Albedo,             &editedMat.albedoTexture,             &editedMat.albedoSampler             },
            { keys.material.properties.slot.normal,              MaterialTextureSlot::Normal,             &editedMat.normalTexture,             &editedMat.normalSampler             },
            { keys.material.properties.slot.metalness,           MaterialTextureSlot::Metalness,          &editedMat.metalnessTexture,          &editedMat.metalnessSampler          },
            { keys.material.properties.slot.roughness,           MaterialTextureSlot::Roughness,          &editedMat.roughnessTexture,          &editedMat.roughnessSampler          },
            { keys.material.properties.slot.metallic_roughness,  MaterialTextureSlot::MetallicRoughness,  &editedMat.metallicRoughnessTexture,  &editedMat.metallicRoughnessSampler  },
            { keys.material.properties.slot.emissive,            MaterialTextureSlot::Emissive,           &editedMat.emissiveTexture,           &editedMat.emissiveSampler           },
            { keys.material.properties.slot.ambient_occlusion,   MaterialTextureSlot::AmbientOcclusion,   &editedMat.ambientOcclusionTexture,   &editedMat.ambientOcclusionSampler   },
            { keys.material.properties.slot.opacity,             MaterialTextureSlot::Opacity,            &editedMat.opacityTexture,            &editedMat.opacitySampler            },
            { keys.material.properties.slot.clearcoat,           MaterialTextureSlot::Clearcoat,          &editedMat.clearcoatTexture,          &editedMat.clearcoatSampler          },
            { keys.material.properties.slot.clearcoat_roughness, MaterialTextureSlot::ClearcoatRoughness, &editedMat.clearcoatRoughnessTexture, &editedMat.clearcoatRoughnessSampler },
            { keys.material.properties.slot.clearcoat_normal,    MaterialTextureSlot::ClearcoatNormal,    &editedMat.clearcoatNormalTexture,    &editedMat.clearcoatNormalSampler    },
            { keys.material.properties.slot.specular,            MaterialTextureSlot::Specular,           &editedMat.specularTexture,           &editedMat.specularSampler           },
            { keys.material.properties.slot.specular_color,      MaterialTextureSlot::SpecularColor,      &editedMat.specularColorTexture,      &editedMat.specularColorSampler      },
        }};

        std::vector<UI::TextureChannelOption> texOpts;
        texOpts.reserve(state.availableTextures.size());
        for (const auto& t : state.availableTextures) texOpts.push_back({ t.id, t.name });

        std::vector<UI::TextureChannelOption> sampOpts;
        sampOpts.reserve(state.availableSamplers.size());
        for (const auto& s : state.availableSamplers) sampOpts.push_back({ s.id, s.name });

        UI::Card({
            .title = keys.material.properties.textures_card,
            .icon  = UI::Icon::Image,
        }, [&] {
            for (size_t i = 0; i < channels.size(); ++i) {
                const ChannelBinding& ch = channels[i];
                const TextureSlotDisplay& slotDisplay = state.GetSlot(ch.slot);

                UI::TextureChannelSlot({
                    .label                  = ch.label,
                    .preview                = slotDisplay.previewHandle,
                    .textureId              = *ch.texId,
                    .invalidTextureId       = INVALID_TEXTURE_ID,
                    .textureName            = slotDisplay.textureName,
                    .textures               = texOpts,
                    .samplerId              = *ch.sampId,
                    .invalidSamplerId       = INVALID_SAMPLER_ID,
                    .defaultSamplerSentinel = INVALID_SAMPLER_INDEX,
                    .samplerName            = slotDisplay.samplerName,
                    .samplers               = sampOpts,
                    .clearTooltip           = keys.material.properties.clear_texture_tip,
                    .textureLabel           = keys.material.properties.texture_label,
                    .samplerLabel           = keys.material.properties.sampler_label,
                    .filterPlaceholder      = keys.material.properties.filter_textures,
                    .noTextureText          = keys.material.properties.no_texture_assigned,
                    .defaultLabel           = keys.material.properties.default_sampler,
                    .drawBottomDivider      = (i + 1 < channels.size()),
                    .onTextureChange        = [&](uint32_t nextId) {
                        *ch.texId = nextId;
                        isModified = true;
                    },
                    .onSamplerChange        = [&](uint32_t nextId) {
                        *ch.sampId = nextId;
                        isModified = true;
                    },
                });
            }
        });
    }
}
