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
#include "MaterialGraphState.h"
#include "MaterialGraphIntent.h"
#include "EditorCore/Api/IMaterialApi.h"
#include "EditorCore/Api/ITextureApi.h"
#include "EditorCore/Api/IPreviewApi.h"

namespace Syn {
    class MaterialGraphViewModel : public IViewModel<MaterialGraphState, MaterialGraphIntent> {
    public:
        MaterialGraphViewModel(IMaterialApi* materialApi, ITextureApi* textureApi, IPreviewApi* previewApi = nullptr);

        const MaterialGraphState& GetState() const override { return _state; }

        void SyncWithEngine() override;
        void Dispatch(const MaterialGraphIntent& intent) override;

        bool CanCreateLink(GraphID pinA, GraphID pinB) const;
        bool IsPinConnected(GraphID pinId) const;
        const GraphPinData* FindPin(GraphID pinId) const;
        const GraphNodeData* FindNode(GraphID nodeId) const;

    private:
        void RefreshTextureCatalogIfNeeded();
        void RefreshMaterialPreview();
        void RebuildGraphForSelectedMaterial(uint32_t materialId);
        void SyncExternalMaterialChanges();
        void ApplyAutoLayout();

        void HandleCreateLink(const CreateLinkIntent& intent);
        void HandleDeleteLink(const DeleteLinkIntent& intent);
        void HandleBreakPinLinks(GraphID pinId);
        void HandleDeleteNode(GraphID nodeId);

        void PopulateTextureNodeAsset(GraphNodeData& node, uint32_t textureId) const;
        void PropagateNodeOutputToMaterial(const GraphNodeData& node);
        void ApplyLinkToMaterial(const GraphNodeData& sourceNode, const GraphPinData& targetPin);
        void ClearMaterialPin(GraphPinType targetPinType);
        void PushMaterialUpdate();

        GraphNodeData* FindNodeMut(GraphID nodeId);
        const GraphTextureOption* FindTextureOption(uint32_t textureId) const;

    private:
        IMaterialApi* _materialApi = nullptr;
        ITextureApi* _textureApi = nullptr;
        IPreviewApi* _previewApi = nullptr;

        MaterialGraphState _state;

        uint32_t _lastSelectedMaterial = INVALID_MATERIAL_ID;
        uint64_t _lastEngineVersion = UINT64_MAX;
        uint64_t _lastTextureVersion = UINT64_MAX;
        bool _suppressNextExternalRebuild = false;
    };
}
