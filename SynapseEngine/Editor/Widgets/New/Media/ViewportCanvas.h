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
#include "Engine/Scene/Settings/LightingSettings.h"
#include <cstdint>
#include <glm/glm.hpp>
#include <imgui.h>
#include <ImGuizmo.h>

namespace Syn::UI
{
    struct ViewportCanvasLayout {
        ImVec2 panelPos{};
        ImVec2 panelSize{};
        ImVec2 displayPos{};
        ImVec2 displaySize{};
        bool isHovered = false;
        bool isFocused = false;
    };

    struct ViewportGizmoProps {
        bool enabled = false;
        bool hasTarget = false;
        glm::mat4 cameraView{ 1.0f };
        glm::mat4 cameraProj{ 1.0f };
        glm::mat4 targetTransform{ 1.0f };
        ImGuizmo::OPERATION operation = ImGuizmo::TRANSLATE;
        ImGuizmo::MODE mode = ImGuizmo::WORLD;
        bool useSnap = false;
        glm::vec3 snapTranslate{ 1.0f };
        float snapAngle = 45.0f;
        float snapScale = 0.5f;
        UiFn<void(const glm::mat4&)> onTransform{};
    };

    struct ViewportCanvasProps {
        ImTextureID texture = 0;
        uint32_t renderWidth = 0;
        uint32_t renderHeight = 0;
        RenderResolutionPreset renderResolution = RenderResolutionPreset::Viewport;
        ViewportDisplayMode displayMode = ViewportDisplayMode::AspectFit;
        UiText unavailableText{};
        ViewportGizmoProps gizmo{};
        UiFn<void(uint32_t width, uint32_t height)> onResize{};
        UiFn<void(uint32_t pixelX, uint32_t pixelY, float u, float v)> onPick{};
        UiFn<void(ImGuizmo::OPERATION)> onShortcutOperation{};
    };

    class ViewportCanvasWidget {
    public:
        static ViewportCanvasLayout operator()(const ViewportCanvasProps& props, UiFn<void(const ViewportCanvasLayout&)> overlay = {});

    private:
        static void DrawGizmo(const ViewportGizmoProps& gizmo, const ImVec2& displayPos, const ImVec2& displaySize);
    };

    inline constexpr ViewportCanvasWidget ViewportCanvas{};
}
