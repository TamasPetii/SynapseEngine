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
#include <string>
#include <variant>
#include <glm/glm.hpp>
#include "MaterialGraphState.h"

namespace Syn
{
    struct CreateLinkIntent {
        GraphID startPinId;
        GraphID endPinId;
    };

    struct DeleteLinkIntent {
        GraphID linkId;
    };

    struct BreakPinLinksIntent {
        GraphID pinId;
    };

    struct CreateTextureNodeIntent {
        uint32_t textureId = 0xFFFFFFFF;
        glm::vec2 position{ 0.0f, 0.0f };
        GraphID autoConnectPinId = 0;
    };

    struct CreateColorNodeIntent {
        glm::vec4 color{ 1.0f, 1.0f, 1.0f, 1.0f };
        std::string label = "Color";
        glm::vec2 position{ 0.0f, 0.0f };
        GraphID autoConnectPinId = 0;
    };

    struct CreateScalarNodeIntent {
        float value = 0.5f;
        float minVal = 0.0f;
        float maxVal = 1.0f;
        std::string label = "Scalar";
        glm::vec2 position{ 0.0f, 0.0f };
        GraphID autoConnectPinId = 0;
    };

    struct DeleteNodeIntent {
        GraphID nodeId;
    };

    struct SetTextureNodeAssetIntent {
        GraphID nodeId;
        uint32_t textureId;
    };

    struct SetColorNodeValueIntent {
        GraphID nodeId;
        glm::vec4 color;
    };

    struct SetScalarNodeValueIntent {
        GraphID nodeId;
        float value;
    };

    struct RequestAutoLayoutIntent {};
    struct RefreshMaterialGraphIntent {};
    struct ClearPendingNodePositionsIntent {};

    using MaterialGraphIntent = std::variant<
        CreateLinkIntent,
        DeleteLinkIntent,
        BreakPinLinksIntent,
        CreateTextureNodeIntent,
        CreateColorNodeIntent,
        CreateScalarNodeIntent,
        DeleteNodeIntent,
        SetTextureNodeAssetIntent,
        SetColorNodeValueIntent,
        SetScalarNodeValueIntent,
        RequestAutoLayoutIntent,
        RefreshMaterialGraphIntent,
        ClearPendingNodePositionsIntent
    >;
}
