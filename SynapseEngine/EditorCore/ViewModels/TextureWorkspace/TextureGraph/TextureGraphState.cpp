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

#include "TextureGraphState.h"
#include <array>

namespace Syn::TexturePinRegistry {

    namespace {
        constexpr std::array<TexturePinSpec, 5> kOutputInputSpecs = {{
            { TextureGraphPinType::SourceTexture, TexturePinDataType::Texture, "Source",   0.0f, 0.0f,  1.0f },
            { TextureGraphPinType::TintColor,     TexturePinDataType::Color,   "Tint",     1.0f, 0.0f,  1.0f },
            { TextureGraphPinType::Exposure,      TexturePinDataType::Scalar,  "Exposure", 1.0f, 0.0f,  4.0f },
            { TextureGraphPinType::UvScale,       TexturePinDataType::Scalar,  "UV Scale", 1.0f, 0.25f, 8.0f },
            { TextureGraphPinType::SamplerInput,  TexturePinDataType::Sampler, "Sampler",  0.0f, 0.0f,  1.0f }
        }};
    }

    std::span<const TexturePinSpec> GetOutputInputSpecs() {
        return kOutputInputSpecs;
    }

    const TexturePinSpec* FindSpec(TextureGraphPinType type) {
        for (const auto& spec : kOutputInputSpecs) {
            if (spec.pinType == type) return &spec;
        }
        return nullptr;
    }

    const char* GetDisplayName(TextureGraphPinType type) {
        if (const TexturePinSpec* spec = FindSpec(type)) {
            return spec->displayName;
        }
        switch (type) {
            case TextureGraphPinType::TextureOutput: return "RGBA";
            case TextureGraphPinType::ColorOutput:   return "Color";
            case TextureGraphPinType::ScalarOutput:  return "Value";
            case TextureGraphPinType::SamplerOutput: return "Sampler";
            default:                                 return "Pin";
        }
    }

    TexturePinDataType GetDataType(TextureGraphPinType type) {
        if (const TexturePinSpec* spec = FindSpec(type)) {
            return spec->dataType;
        }
        switch (type) {
            case TextureGraphPinType::ColorOutput:   return TexturePinDataType::Color;
            case TextureGraphPinType::ScalarOutput:  return TexturePinDataType::Scalar;
            case TextureGraphPinType::SamplerOutput: return TexturePinDataType::Sampler;
            default:                                 return TexturePinDataType::Texture;
        }
    }

}
