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

#include "MaterialPropertiesViewModel.h"

namespace Syn {
    MaterialPropertiesViewModel::MaterialPropertiesViewModel(IMaterialApi* materialApi, ITextureApi* textureApi)
        : _materialApi(materialApi), _textureApi(textureApi)
    {}

    void MaterialPropertiesViewModel::SyncWithEngine() {
        if (!_materialApi) return;

        const uint32_t selectedId = _materialApi->GetSelectedMaterial();
        if (selectedId == INVALID_MATERIAL_ID) {
            _state.hasSelection = false;
            _state.selectedMaterialId = INVALID_MATERIAL_ID;
            return;
        }

        RefreshTextureCatalogIfNeeded();

        Material matData{};
        if (_materialApi->GetMaterialData(selectedId, matData)) {
            _state.hasSelection = true;
            if (_state.selectedMaterialId != selectedId || _state.materialName.empty()) {
                _state.selectedMaterialId = selectedId;
                _state.materialName = _materialApi->GetMaterialName(selectedId);
            }
            _state.materialData = matData;
            RefreshSlotDisplays();
        } else {
            _state.hasSelection = false;
            _state.selectedMaterialId = INVALID_MATERIAL_ID;
        }
    }

    void MaterialPropertiesViewModel::Dispatch(const MaterialPropertiesIntent& intent) {
        std::visit([this](auto&& arg) {
            using T = std::decay_t<decltype(arg)>;

            if constexpr (std::is_same_v<T, UpdateMaterialPropertyIntent>) {
                if (_state.hasSelection && _materialApi) {
                    _materialApi->UpdateMaterialData(_state.selectedMaterialId, arg.updatedMaterial);
                    _state.materialData = arg.updatedMaterial;
                    RefreshSlotDisplays();
                }
            }
        }, intent);
    }

    void MaterialPropertiesViewModel::RefreshTextureCatalogIfNeeded() {
        if (!_textureApi) return;

        const uint64_t currentVersion = _textureApi->GetVersion();
        if (currentVersion == _lastTextureCatalogVersion && !_state.availableSamplers.empty()) {
            return;
        }
        _lastTextureCatalogVersion = currentVersion;

        _state.availableTextures.clear();
        const auto texs = _textureApi->GetAllTextures();
        _state.availableTextures.reserve(texs.size());
        for (const auto& t : texs) {
            _state.availableTextures.push_back({ t.id, t.name, t.handle });
        }

        _state.availableSamplers.clear();
        const auto samps = _textureApi->GetAllSamplers();
        _state.availableSamplers.reserve(samps.size());
        for (const auto& s : samps) {
            _state.availableSamplers.push_back({ s.id, s.name });
        }
    }

    void MaterialPropertiesViewModel::RefreshSlotDisplays() {
        const Material& m = _state.materialData;
        auto setSlot = [&](MaterialTextureSlot slot, uint32_t texId, uint32_t sampId) {
            _state.textureSlots[static_cast<size_t>(slot)] = BuildSlotDisplay(texId, sampId);
        };

        setSlot(MaterialTextureSlot::Albedo,             m.albedoTexture,             m.albedoSampler);
        setSlot(MaterialTextureSlot::Normal,             m.normalTexture,             m.normalSampler);
        setSlot(MaterialTextureSlot::Metalness,          m.metalnessTexture,          m.metalnessSampler);
        setSlot(MaterialTextureSlot::Roughness,          m.roughnessTexture,          m.roughnessSampler);
        setSlot(MaterialTextureSlot::MetallicRoughness,  m.metallicRoughnessTexture,  m.metallicRoughnessSampler);
        setSlot(MaterialTextureSlot::Emissive,           m.emissiveTexture,           m.emissiveSampler);
        setSlot(MaterialTextureSlot::AmbientOcclusion,   m.ambientOcclusionTexture,   m.ambientOcclusionSampler);
        setSlot(MaterialTextureSlot::Opacity,            m.opacityTexture,            m.opacitySampler);
        setSlot(MaterialTextureSlot::Clearcoat,          m.clearcoatTexture,          m.clearcoatSampler);
        setSlot(MaterialTextureSlot::ClearcoatRoughness, m.clearcoatRoughnessTexture, m.clearcoatRoughnessSampler);
        setSlot(MaterialTextureSlot::ClearcoatNormal,    m.clearcoatNormalTexture,    m.clearcoatNormalSampler);
        setSlot(MaterialTextureSlot::Specular,           m.specularTexture,           m.specularSampler);
        setSlot(MaterialTextureSlot::SpecularColor,      m.specularColorTexture,      m.specularColorSampler);
    }

    TextureSlotDisplay MaterialPropertiesViewModel::BuildSlotDisplay(uint32_t texId, uint32_t sampId) const {
        TextureSlotDisplay slot{};

        if (texId != INVALID_TEXTURE_ID) {
            slot.textureName = "Unknown";
            for (const auto& t : _state.availableTextures) {
                if (t.id == texId) {
                    slot.textureName = t.name;
                    slot.previewHandle = t.handle;
                    break;
                }
            }
            if (slot.previewHandle == InvalidTextureHandle && _textureApi) {
                slot.previewHandle = _textureApi->GetTextureHandle(texId);
            }
        }

        if (sampId != INVALID_SAMPLER_ID && sampId != INVALID_SAMPLER_INDEX) {
            slot.samplerName = "Unknown";
            for (const auto& s : _state.availableSamplers) {
                if (s.id == sampId) {
                    slot.samplerName = s.name;
                    break;
                }
            }
        }

        return slot;
    }
}
