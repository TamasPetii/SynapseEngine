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
#include "Editor/Widgets/New/Core/UiCallback.h"
#include "Editor/Widgets/New/Core/UiText.h"
#include "Editor/Widgets/New/Core/UiTypes.h"
#include <cstddef>
#include <imgui.h>
#include <utility>

namespace Syn::UI
{
    struct TexturePreviewProps {
        ImTextureID texture = 0;
        float aspectRatio = 1.0f;
        float maxWidth = 0.0f;
        float maxHeight = 220.0f;
        bool showCheckerboard = true;
        bool useDeepBg = false;
        bool hideWhenSearching = true;
        bool hoverZoom = false;
        float hoverZoomMax = 240.0f;
        UiText hoverCaption{};
        float checkerCellSize = 8.0f;
        ImVec2 uv0 = ImVec2(0.0f, 0.0f);
        ImVec2 uv1 = ImVec2(1.0f, 1.0f);
        ImVec4 tint = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
        const char* emptyIcon = Icon::Image;
    };

    struct WaveformPreviewProps {
        size_t chunkCount = 0;
        float height = 56.0f;
        bool hideWhenSearching = true;
        UiFn<std::pair<float, float>(size_t)> sampleAt{};
    };

    class TexturePreviewWidget {
    public:
        static void operator()(const TexturePreviewProps& props);
    };

    class WaveformPreviewWidget {
    public:
        static void operator()(const WaveformPreviewProps& props);
    };

    inline constexpr TexturePreviewWidget TexturePreview{};
    inline constexpr WaveformPreviewWidget WaveformPreview{};
}
