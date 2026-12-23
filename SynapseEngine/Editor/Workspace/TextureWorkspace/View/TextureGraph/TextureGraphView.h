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
#include "EditorCore/ViewModels/TextureWorkspace/TextureGraph/TextureGraphViewModel.h"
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
    class TextureGraphView : public IView<TextureGraphViewModel> {
    public:
        TextureGraphView();
        ~TextureGraphView() override;

        TextureGraphView(const TextureGraphView&) = delete;
        TextureGraphView& operator=(const TextureGraphView&) = delete;
        TextureGraphView(TextureGraphView&& other) noexcept;
        TextureGraphView& operator=(TextureGraphView&& other) noexcept;

        void Draw(TextureGraphViewModel& vm) override;

    private:
        void ApplyNodeEditorStyle();
        void RenderTopBar(TextureGraphViewModel& vm, const TextureGraphState& state);
        void RenderCanvasInteractions(TextureGraphViewModel& vm);
        void RenderSuspendedOverlays(TextureGraphViewModel& vm, const TextureGraphState& state);

        void DrawOutputNode(TextureGraphViewModel& vm, const TextureGraphNodeData& node, const TextureGraphState& state);
        void DrawTextureSourceNode(TextureGraphViewModel& vm, const TextureGraphNodeData& node);
        void DrawColorNode(TextureGraphViewModel& vm, const TextureGraphNodeData& node);
        void DrawScalarNode(TextureGraphViewModel& vm, const TextureGraphNodeData& node);
        void DrawSamplerNode(TextureGraphViewModel& vm, const TextureGraphNodeData& node);

        void DrawInputPinRow(const TextureGraphPinData& pin, bool connected, const TextureGraphState& state,
            const ImVec2& contentStart, float nodeWidth) const;
        void DrawOutputPinRow(const TextureGraphPinData& pin, bool connected, const ImVec4& accentCol,
            const ImVec2& contentStart, float nodeWidth) const;
        void DrawPinSocket(const ImVec2& center, const ImVec4& color, bool connected) const;

        void RenderAddNodeMenuItems(TextureGraphViewModel& vm, const TextureGraphState& state,
            const glm::vec2& spawnPos, TextureGraphID autoConnectPinId);

        static ImVec4 GetDataTypeColor(TexturePinDataType dataType);

    private:
        ax::NodeEditor::EditorContext* _context = nullptr;

        uint64_t _lastLayoutRevision = 0;
        bool _pendingFitView = false;
        glm::vec2 _visibleCanvasCenter{ 260.0f, 180.0f };
        int _toolbarSpawnCascade = 0;

        TextureGraphID _contextNodeId = 0;
        TextureGraphID _contextLinkId = 0;
        TextureGraphID _contextPinId = 0;
        TextureGraphID _newNodeSourcePinId = 0;
        glm::vec2 _popupSpawnCanvasPos{ 120.0f, 120.0f };

        TextureGraphID _texturePickerNodeId = 0;
        TextureGraphID _colorPickerNodeId = 0;
        TextureGraphID _samplerPickerNodeId = 0;
        bool _openBgContextPopup = false;
        bool _openTexturePickerPopup = false;
        bool _openColorPickerPopup = false;
        bool _openSamplerPickerPopup = false;

        std::string _texSearchQuery;
    };
}
