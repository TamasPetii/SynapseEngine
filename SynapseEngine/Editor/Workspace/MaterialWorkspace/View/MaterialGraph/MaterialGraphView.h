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
#include "Editor/Workspace/IView.h"
#include "EditorCore/ViewModels/MaterialWorkspace/MaterialGraph/MaterialGraphViewModel.h"
#include <imgui.h>
#include <cstdint>
#include <glm/glm.hpp>
#include <string>

namespace ax {
    namespace NodeEditor {
        struct EditorContext;
    }
}

namespace Syn {
    class MaterialGraphView : public IView<MaterialGraphViewModel> {
    public:
        MaterialGraphView();
        ~MaterialGraphView() override;

        MaterialGraphView(const MaterialGraphView&) = delete;
        MaterialGraphView& operator=(const MaterialGraphView&) = delete;

        MaterialGraphView(MaterialGraphView&& other) noexcept;
        MaterialGraphView& operator=(MaterialGraphView&& other) noexcept;

        void Draw(MaterialGraphViewModel& vm) override;

    private:
        void ApplyNodeEditorStyle();
        void RenderTopBar(MaterialGraphViewModel& vm, const MaterialGraphState& state);
        void RenderCanvasInteractions(MaterialGraphViewModel& vm);
        void RenderSuspendedOverlays(MaterialGraphViewModel& vm, const MaterialGraphState& state);

        void DrawMaterialNode(MaterialGraphViewModel& vm, const GraphNodeData& node, const MaterialGraphState& state);
        void DrawTextureNode(MaterialGraphViewModel& vm, const GraphNodeData& node);
        void DrawColorNode(MaterialGraphViewModel& vm, const GraphNodeData& node);
        void DrawScalarNode(MaterialGraphViewModel& vm, const GraphNodeData& node);

        void DrawInputPinRow(const GraphPinData& pin, bool connected, const MaterialGraphState& state,
            const ImVec2& contentStart, float nodeWidth) const;
        void DrawOutputPinRow(const GraphPinData& pin, bool connected, const ImVec4& accentCol,
            const ImVec2& contentStart, float nodeWidth) const;
        void DrawPinSocket(const ImVec2& center, const ImVec4& color, bool connected) const;

        void RenderAddNodeMenuItems(MaterialGraphViewModel& vm, const MaterialGraphState& state,
            const glm::vec2& spawnPos, GraphID autoConnectPinId);

        static ImVec4 GetPinColor(GraphPinType type, GraphPinDataType dataType);
        static ImVec4 GetDataTypeColor(GraphPinDataType dataType);

    private:
        ax::NodeEditor::EditorContext* _context = nullptr;

        uint64_t _lastLayoutRevision = 0;
        bool _pendingFitView = false;
        glm::vec2 _visibleCanvasCenter{ 260.0f, 180.0f };
        int _toolbarSpawnCascade = 0;

        // Deferred popups (rendered inside ed::Suspend() for exact screen-space coordinates)
        GraphID _contextNodeId = 0;
        GraphID _contextLinkId = 0;
        GraphID _contextPinId = 0;
        GraphID _newNodeSourcePinId = 0;
        glm::vec2 _popupSpawnCanvasPos{ 120.0f, 120.0f };

        GraphID _texturePickerNodeId = 0;
        GraphID _colorPickerNodeId = 0;
        bool _openBgContextPopup = false;
        bool _openTexturePickerPopup = false;
        bool _openColorPickerPopup = false;

        std::string _texSearchQuery;
    };
}
