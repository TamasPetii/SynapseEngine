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
#include <imgui.h>
#include <optional>
#include <string_view>

namespace Syn::UI
{
    struct ItemCardProps {
        std::string_view id{};
        UiText title{};
        float thumbnailSize = 96.0f;

        ImTextureID texture = 0;
        ImVec2 uv0 = ImVec2(0.0f, 0.0f);
        ImVec2 uv1 = ImVec2(1.0f, 1.0f);
        ImVec4 imageTint = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);

        const char* glyph = Icon::None;
        std::optional<ImVec4> glyphColor{};
        std::string_view badge{};
        std::optional<ImVec4> accentColor{};

        bool selected = false;

        UiAction onClick{};
        UiAction onDoubleClick{};
        UiAction onDragDropSource{};
        UiAction onContextMenu{};
        UiAction onHover{};
    };

    struct ItemCardGridProps {
        std::string_view id{};
        int itemCount = 0;
        float thumbnailSize = 96.0f;
        float spacing = 12.0f;
    };

    class ItemCardWidget {
    public:
        static WidgetResult operator()(const ItemCardProps& props);
        static float Width(float thumbnailSize);
        static float Height(float thumbnailSize);

    private:
        static const char* Utf8Next(const char* s, const char* end);
        static const char* ComputeLineEnd(const char* lineStart, const char* textEnd, float maxWidth, const char** outNextStart);
        static ImVec4 BlendColor(const ImVec4& base, const ImVec4& tint, float t);
    };

    class ItemCardGridWidget {
    public:
        static void operator()(const ItemCardGridProps& props, UiFn<void(int)> drawItem);
    };

    inline constexpr ItemCardWidget ItemCard{};
    inline constexpr ItemCardGridWidget ItemCardGrid{};
}
