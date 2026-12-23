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
#include <cstdint>
#include <imgui.h>
#include <string_view>

namespace Syn::UI
{
    struct TextureSlotProps {
        std::string_view id{};
        UiText label{};
        ImTextureID texture = 0;
        std::string_view assetName{};
        float previewSize = 48.0f;
        bool hasTexture = false;
        UiAction onPick{};
        UiAction onClear{};
        UiAction onDragDropTarget{};
        UiAction onPreviewHover{};
    };

    struct TextureChannelOption {
        uint32_t id = 0;
        std::string_view name{};
    };

    struct TextureChannelSlotProps {
        UiText label{};
        std::string_view id{};
        ImTextureID preview = 0;
        uint32_t textureId = 0xFFFFFFFFu;
        uint32_t invalidTextureId = 0xFFFFFFFFu;
        std::string_view textureName{};
        UiSpan<TextureChannelOption> textures{};
        uint32_t samplerId = 0xFFFFFFFFu;
        uint32_t invalidSamplerId = 0xFFFFFFFFu;
        uint32_t defaultSamplerSentinel = 0u;
        std::string_view samplerName{};
        UiSpan<TextureChannelOption> samplers{};
        UiText clearTooltip{};
        UiText textureLabel{};
        UiText samplerLabel{};
        UiText filterPlaceholder{};
        UiText noTextureText{};
        UiText defaultLabel{};
        bool drawBottomDivider = false;
        UiFn<void(uint32_t)> onTextureChange{};
        UiFn<void(uint32_t)> onSamplerChange{};
    };

    class TextureSlotWidget {
    public:
        static void operator()(const TextureSlotProps& props);
        static void operator()(const TextureSlotProps& props, UiAction extraControls);

    private:
        static void DrawHeader(const TextureSlotProps& props);
    };

    class TextureChannelSlotWidget {
    public:
        static void operator()(const TextureChannelSlotProps& props);
    };

    inline constexpr TextureSlotWidget TextureSlot{};
    inline constexpr TextureChannelSlotWidget TextureChannelSlot{};
}
