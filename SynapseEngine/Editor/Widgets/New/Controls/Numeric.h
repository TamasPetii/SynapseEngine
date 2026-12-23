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
#include <glm/glm.hpp>
#include <string_view>

namespace Syn::UI
{
    struct SliderFloatProps {
        std::string_view id{};
        float value = 0.0f;
        float* bind = nullptr;
        float min = 0.0f;
        float max = 1.0f;
        const char* format = "%.3f";
        float width = 0.0f;
        bool disabled = false;
        UiText tooltip{};
        UiFn<void(float)> onChange{};
        UiAction onActivated{};
        UiFn<void(float)> onDeactivated{};
    };

    struct SliderIntProps {
        std::string_view id{};
        int value = 0;
        int* bind = nullptr;
        int min = 0;
        int max = 100;
        const char* format = "%d";
        float width = 0.0f;
        bool disabled = false;
        UiText tooltip{};
        UiFn<void(int)> onChange{};
        UiAction onActivated{};
        UiFn<void(int)> onDeactivated{};
    };

    struct DragFloatProps {
        std::string_view id{};
        float value = 0.0f;
        float* bind = nullptr;
        float speed = 0.1f;
        float min = 0.0f;
        float max = 0.0f;
        const char* format = "%.3f";
        float width = 0.0f;
        bool disabled = false;
        UiText tooltip{};
        UiFn<void(float)> onChange{};
        UiAction onActivated{};
        UiFn<void(float)> onDeactivated{};
    };

    struct DragIntProps {
        std::string_view id{};
        int value = 0;
        int* bind = nullptr;
        float speed = 1.0f;
        int min = 0;
        int max = 0;
        const char* format = "%d";
        float width = 0.0f;
        bool disabled = false;
        UiText tooltip{};
        UiFn<void(int)> onChange{};
        UiAction onActivated{};
        UiFn<void(int)> onDeactivated{};
    };

    struct DragVec2Props {
        std::string_view id{};
        glm::vec2 value{ 0.0f };
        glm::vec2* bind = nullptr;
        float speed = 0.1f;
        float min = 0.0f;
        float max = 0.0f;
        const char* format = "%.3f";
        bool disabled = false;
        UiText tooltip{};
        UiFn<void(glm::vec2)> onChange{};
        UiAction onActivated{};
        UiFn<void(glm::vec2)> onDeactivated{};
    };

    struct DragVec3Props {
        std::string_view id{};
        glm::vec3 value{ 0.0f };
        glm::vec3* bind = nullptr;
        float speed = 0.1f;
        float min = 0.0f;
        float max = 0.0f;
        const char* format = "%.3f";
        bool disabled = false;
        UiText tooltip{};
        UiFn<void(glm::vec3)> onChange{};
        UiAction onActivated{};
        UiFn<void(glm::vec3)> onDeactivated{};
    };

    struct DragVec4Props {
        std::string_view id{};
        glm::vec4 value{ 0.0f };
        glm::vec4* bind = nullptr;
        float speed = 0.1f;
        float min = 0.0f;
        float max = 0.0f;
        const char* format = "%.3f";
        bool disabled = false;
        UiText tooltip{};
        UiFn<void(glm::vec4)> onChange{};
        UiAction onActivated{};
        UiFn<void(glm::vec4)> onDeactivated{};
    };

    struct Vec3ControlProps {
        std::string_view id{};
        glm::vec3 value{ 0.0f };
        glm::vec3* bind = nullptr;
        float resetValue = 0.0f;
        float speed = 0.1f;
        const char* format = "%.3f";
        bool disabled = false;
        UiFn<void(glm::vec3)> onChange{};
        UiAction onActivated{};
        UiFn<void(glm::vec3)> onDeactivated{};
    };

    class SliderChromeBase {
    protected:
        static void DrawFillChrome(const ImVec2& min, const ImVec2& max, float fraction, bool hovered, bool active, const char* text);
        static void PushTransparentColors();
        static void PopTransparentColors();
    };

    class SliderFloatWidget : private SliderChromeBase {
    public:
        static WidgetResult operator()(const SliderFloatProps& props);
    };

    class SliderIntWidget : private SliderChromeBase {
    public:
        static WidgetResult operator()(const SliderIntProps& props);
    };

    class DragFloatWidget {
    public:
        static WidgetResult operator()(const DragFloatProps& props);
    };

    class DragIntWidget {
    public:
        static WidgetResult operator()(const DragIntProps& props);
    };

    class DragVec2Widget {
    public:
        static WidgetResult operator()(const DragVec2Props& props);
    };

    class DragVec3Widget {
    public:
        static WidgetResult operator()(const DragVec3Props& props);
    };

    class DragVec4Widget {
    public:
        static WidgetResult operator()(const DragVec4Props& props);
    };

    class Vec3ControlWidget {
    public:
        static WidgetResult operator()(const Vec3ControlProps& props);

    private:
        static bool DrawAxis(const char* axisLabel, const char* dragId, float& value, float resetValue, float speed, const char* format, float groupWidth, float lineHeight, const ImVec4& axisColor, const ImVec4& axisHoverColor, WidgetResult& outRes);
    };

    inline constexpr SliderFloatWidget SliderFloat{};
    inline constexpr SliderIntWidget SliderInt{};
    inline constexpr DragFloatWidget DragFloat{};
    inline constexpr DragIntWidget DragInt{};
    inline constexpr DragVec2Widget DragVec2{};
    inline constexpr DragVec3Widget DragVec3{};
    inline constexpr DragVec4Widget DragVec4{};
    inline constexpr Vec3ControlWidget Vec3Control{};
}
