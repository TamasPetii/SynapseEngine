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

#pragma once
#include "TextureGraphState.h"
#include <glm/glm.hpp>
#include <string>
#include <variant>

namespace Syn {
    struct TexGraphCreateLinkIntent {
        TextureGraphID startPinId;
        TextureGraphID endPinId;
    };

    struct TexGraphDeleteLinkIntent {
        TextureGraphID linkId;
    };

    struct TexGraphBreakPinLinksIntent {
        TextureGraphID pinId;
    };

    struct TexGraphCreateTextureNodeIntent {
        uint32_t textureId = 0xFFFFFFFF;
        glm::vec2 position{ 80.0f, 80.0f };
        TextureGraphID autoConnectPinId = 0;
    };

    struct TexGraphCreateColorNodeIntent {
        glm::vec4 color{ 1.0f, 1.0f, 1.0f, 1.0f };
        std::string label = "Color Tint";
        glm::vec2 position{ 80.0f, 80.0f };
        TextureGraphID autoConnectPinId = 0;
    };

    struct TexGraphCreateScalarNodeIntent {
        float value = 1.0f;
        float minVal = 0.0f;
        float maxVal = 4.0f;
        std::string label = "Scalar";
        glm::vec2 position{ 80.0f, 80.0f };
        TextureGraphID autoConnectPinId = 0;
    };

    struct TexGraphCreateSamplerNodeIntent {
        uint32_t samplerId = 0xFFFFFFFF;
        glm::vec2 position{ 80.0f, 80.0f };
        TextureGraphID autoConnectPinId = 0;
    };

    struct TexGraphDeleteNodeIntent {
        TextureGraphID nodeId;
    };

    struct TexGraphSetTextureAssetIntent {
        TextureGraphID nodeId;
        uint32_t textureId;
    };

    struct TexGraphSetColorValueIntent {
        TextureGraphID nodeId;
        glm::vec4 color;
    };

    struct TexGraphSetScalarValueIntent {
        TextureGraphID nodeId;
        float value;
    };

    struct TexGraphSetSamplerIntent {
        TextureGraphID nodeId;
        uint32_t samplerId;
    };

    struct TexGraphSetChannelMaskIntent {
        TextureChannelMask mask;
    };

    struct TexGraphAutoLayoutIntent {};
    struct TexGraphRefreshIntent {};
    struct TexGraphClearPendingPositionsIntent {};

    using TextureGraphIntent = std::variant<
        TexGraphCreateLinkIntent,
        TexGraphDeleteLinkIntent,
        TexGraphBreakPinLinksIntent,
        TexGraphCreateTextureNodeIntent,
        TexGraphCreateColorNodeIntent,
        TexGraphCreateScalarNodeIntent,
        TexGraphCreateSamplerNodeIntent,
        TexGraphDeleteNodeIntent,
        TexGraphSetTextureAssetIntent,
        TexGraphSetColorValueIntent,
        TexGraphSetScalarValueIntent,
        TexGraphSetSamplerIntent,
        TexGraphSetChannelMaskIntent,
        TexGraphAutoLayoutIntent,
        TexGraphRefreshIntent,
        TexGraphClearPendingPositionsIntent
    >;
}
