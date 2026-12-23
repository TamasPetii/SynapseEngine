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

#include "ViewportCanvas.h"
#include <algorithm>
#include <glm/gtc/type_ptr.hpp>

namespace Syn::UI
{
    ViewportCanvasLayout ViewportCanvasWidget::operator()(const ViewportCanvasProps& props, UiFn<void(const ViewportCanvasLayout&)> overlay) {
        ViewportCanvasLayout layout{};

        ImVec2 panelSize = ImGui::GetContentRegionAvail();
        const uint32_t currentWidth = static_cast<uint32_t>(std::max(0.0f, panelSize.x));
        const uint32_t currentHeight = static_cast<uint32_t>(std::max(0.0f, panelSize.y));

        const auto [expectedW, expectedH] = ResolveRenderResolution(props.renderResolution, currentWidth, currentHeight);
        const bool isResizing = (expectedW > 0 && expectedH > 0 && (expectedW != props.renderWidth || expectedH != props.renderHeight));

        if (props.onResize) props.onResize(currentWidth, currentHeight);

        const ImVec2 panelStartPos = ImGui::GetCursorScreenPos();
        if (panelSize.x <= 0.0f) panelSize.x = 1.0f;
        if (panelSize.y <= 0.0f) panelSize.y = 1.0f;

        ImVec2 displayStartPos = panelStartPos;
        ImVec2 displaySize = panelSize;

        if (props.displayMode == ViewportDisplayMode::AspectFit && props.renderWidth > 0 && props.renderHeight > 0) {
            const float targetAspect = static_cast<float>(props.renderWidth) / static_cast<float>(props.renderHeight);
            const float panelAspect = panelSize.x / panelSize.y;

            if (panelAspect > targetAspect) {
                displaySize.y = panelSize.y;
                displaySize.x = panelSize.y * targetAspect;
                displayStartPos.x += (panelSize.x - displaySize.x) * 0.5f;
            } else {
                displaySize.x = panelSize.x;
                displaySize.y = panelSize.x / targetAspect;
                displayStartPos.y += (panelSize.y - displaySize.y) * 0.5f;
            }
        }

        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddRectFilled(panelStartPos, ImVec2(panelStartPos.x + panelSize.x, panelStartPos.y + panelSize.y), IM_COL32(0, 0, 0, 255));

        ImGui::SetCursorScreenPos(displayStartPos);

        if (props.texture && !isResizing) {
            const bool isOneToOne = (static_cast<uint32_t>(displaySize.x) == props.renderWidth && static_cast<uint32_t>(displaySize.y) == props.renderHeight);
            if (isOneToOne) {
                dl->AddCallback(ImGui::GetPlatformIO().DrawCallback_SetSamplerNearest, nullptr);
                ImGui::Image(props.texture, displaySize);
                dl->AddCallback(ImGui::GetPlatformIO().DrawCallback_SetSamplerLinear, nullptr);
            } else {
                ImGui::Image(props.texture, displaySize);
            }
        } else {
            ImGui::Dummy(displaySize);
            if (!isResizing && !props.texture && props.renderWidth > 0 && props.renderHeight > 0 && !props.unavailableText.IsEmpty()) {
                const std::string_view msg = props.unavailableText.Resolve();
                const ImVec2 textSize = ImGui::CalcTextSize(msg.data(), msg.data() + msg.size());
                dl->AddText(
                    ImVec2(panelStartPos.x + (panelSize.x - textSize.x) * 0.5f, panelStartPos.y + (panelSize.y - textSize.y) * 0.5f),
                    IM_COL32(180, 180, 180, 255),
                    msg.data(),
                    msg.data() + msg.size()
                );
            }
        }

        const bool isImageHovered = ImGui::IsItemHovered();
        layout.panelPos = panelStartPos;
        layout.panelSize = panelSize;
        layout.displayPos = displayStartPos;
        layout.displaySize = displaySize;
        layout.isHovered = ImGui::IsWindowHovered();
        layout.isFocused = ImGui::IsWindowFocused();

        if (overlay) overlay(layout);

        if (props.gizmo.enabled && props.gizmo.hasTarget) DrawGizmo(props.gizmo, displayStartPos, displaySize);

        if (props.onPick && (!props.gizmo.enabled || (!ImGuizmo::IsUsing() && !ImGuizmo::IsOver()))) {
            if (isImageHovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !ImGui::IsAnyItemHovered()) {
                const ImVec2 mousePos = ImGui::GetMousePos();
                if (displaySize.x > 0.0f && displaySize.y > 0.0f) {
                    const float u = (mousePos.x - displayStartPos.x) / displaySize.x;
                    const float v = (mousePos.y - displayStartPos.y) / displaySize.y;
                    if (u >= 0.0f && u < 1.0f && v >= 0.0f && v < 1.0f) {
                        const uint32_t px = (props.renderWidth > 0) ? static_cast<uint32_t>(u * static_cast<float>(props.renderWidth)) : 0u;
                        const uint32_t py = (props.renderHeight > 0) ? static_cast<uint32_t>(v * static_cast<float>(props.renderHeight)) : 0u;
                        props.onPick(px, py, u, v);
                    }
                }
            }
        }

        if (props.onShortcutOperation && (layout.isFocused || layout.isHovered)) {
            if (ImGui::IsKeyPressed(ImGuiKey_1)) props.onShortcutOperation(ImGuizmo::TRANSLATE);
            if (ImGui::IsKeyPressed(ImGuiKey_2)) props.onShortcutOperation(ImGuizmo::ROTATE);
            if (ImGui::IsKeyPressed(ImGuiKey_3)) props.onShortcutOperation(ImGuizmo::SCALE);
        }

        return layout;
    }

    void ViewportCanvasWidget::DrawGizmo(const ViewportGizmoProps& gizmo, const ImVec2& displayPos, const ImVec2& displaySize) {
        ImGuizmo::SetOrthographic(false);
        ImGuizmo::SetDrawlist();
        ImGuizmo::SetRect(displayPos.x, displayPos.y, displaySize.x, displaySize.y);

        glm::mat4 view = gizmo.cameraView;
        glm::mat4 proj = gizmo.cameraProj;
        glm::mat4 transform = gizmo.targetTransform;

        float* snapPtr = nullptr;
        glm::vec3 snapTrans = gizmo.snapTranslate;
        float snapAngle = gizmo.snapAngle;
        float snapScale = gizmo.snapScale;

        if (gizmo.useSnap) {
            switch (gizmo.operation) {
                case ImGuizmo::TRANSLATE: snapPtr = glm::value_ptr(snapTrans); break;
                case ImGuizmo::ROTATE:    snapPtr = &snapAngle; break;
                case ImGuizmo::SCALE:     snapPtr = &snapScale; break;
                default: break;
            }
        }

        ImGuizmo::Manipulate(
            glm::value_ptr(view),
            glm::value_ptr(proj),
            gizmo.operation,
            gizmo.mode,
            glm::value_ptr(transform),
            nullptr,
            snapPtr
        );

        if (ImGuizmo::IsUsing() && gizmo.onTransform) gizmo.onTransform(transform);
    }
}
