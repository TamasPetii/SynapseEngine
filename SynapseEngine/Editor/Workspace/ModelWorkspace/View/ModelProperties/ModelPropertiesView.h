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
#include "Editor/Widgets/CardWidget.h"
#include "EditorCore/ViewModels/ModelWorkspace/ModelProperties/ModelPropertiesViewModel.h"
#include <unordered_map>
#include <string>
#include <string_view>

namespace Syn {
    class ModelPropertiesView : public IView<ModelPropertiesViewModel> {
    public:
        void Draw(ModelPropertiesViewModel& vm) override;

    private:
        void RenderTopBar(UI::CardExpandCommand& outExpandCmd);
        void RenderNodeTransformCard(ModelPropertiesViewModel& vm, const ModelPropertiesState& state);
        void RenderSelectedNodeCard(const ModelPropertiesState& state);
        void RenderModelOverviewCard(ModelPropertiesViewModel& vm, const ModelPropertiesState& state);

        void DrawReadOnlyRow(const char* label, const std::string& value, bool mono = true, const char* tooltip = nullptr) const;
        bool MatchesFilter(std::string_view label, std::string_view value = {}) const;

    private:
        std::unordered_map<std::string, bool> _cardStates;
        char _searchBuffer[128] = {};
    };
}
