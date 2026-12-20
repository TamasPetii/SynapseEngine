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
#include "EditorCore/ViewModels/IViewModel.h"
#include "TextureGraphState.h"
#include "TextureGraphIntent.h"
#include "EditorCore/Api/ITextureApi.h"

namespace Syn {
    class TextureGraphViewModel : public IViewModel<TextureGraphState, TextureGraphIntent> {
    public:
        explicit TextureGraphViewModel(ITextureApi* textureApi);
        ~TextureGraphViewModel() override = default;

        const TextureGraphState& GetState() const override { return _state; }

        void SyncWithEngine() override;
        void Dispatch(const TextureGraphIntent& intent) override;

        bool CanCreateLink(TextureGraphID pinA, TextureGraphID pinB) const;
        bool IsPinConnected(TextureGraphID pinId) const;
        const TextureGraphPinData* FindPin(TextureGraphID pinId) const;
        const TextureGraphNodeData* FindNode(TextureGraphID nodeId) const;

    private:
        void RefreshCatalogsIfNeeded();
        void RebuildGraphForSelectedTexture(uint32_t textureId);
        void EvaluateOutputNode();
        void ApplyAutoLayout();

        void HandleCreateLink(const TexGraphCreateLinkIntent& intent);
        void HandleDeleteLink(const TexGraphDeleteLinkIntent& intent);
        void HandleBreakPinLinks(TextureGraphID pinId);
        void HandleDeleteNode(TextureGraphID nodeId);

        void PopulateTextureNode(TextureGraphNodeData& node, uint32_t textureId) const;
        void PopulateSamplerNode(TextureGraphNodeData& node, uint32_t samplerId) const;

        TextureGraphNodeData* FindNodeMut(TextureGraphID nodeId);
        const TexGraphTextureOption* FindTextureOption(uint32_t textureId) const;
        const TexGraphSamplerOption* FindSamplerOption(uint32_t samplerId) const;

    private:
        ITextureApi* _textureApi = nullptr;
        uint32_t _lastSelectedId = INVALID_TEXTURE_ID;
        uint64_t _lastEngineVersion = UINT64_MAX;
        TextureGraphState _state;
    };
}
