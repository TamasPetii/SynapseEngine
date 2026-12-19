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
#include "EditorCore/ViewModels/SceneWorkspace/Logger/LoggerViewModel.h"
#include <cstdint>
#include <imgui.h>
#include <string>
#include <unordered_map>

namespace Syn {
    class LoggerView : public IView<LoggerViewModel> {
    public:
        void Draw(LoggerViewModel& vm) override;

    private:
        void RenderTopBar(LoggerViewModel& vm, const LoggerState& state);
        void RenderSettingsPopup(LoggerViewModel& vm, const LoggerState& state);
        void RenderLogTable(LoggerViewModel& vm, const LoggerState& state, float tableHeight);
        void RenderDetailPane(LoggerViewModel& vm, const LoggerEntry& entry, float detailHeight);

        void DrawLevelFilterPill(LoggerViewModel& vm, const char* id, const char* icon,
            const char* name, LogLevel level, bool active, uint32_t count);
        void DrawEntryTooltip(const LoggerEntry& entry) const;
        void DrawEntryContextMenu(LoggerViewModel& vm, const LoggerEntry& entry) const;

        static ImVec4 GetColorForLevel(LogLevel level);
        static const char* GetIconForLevel(LogLevel level);
        static const char* GetShortLevelTag(LogLevel level);

    private:
        std::unordered_map<std::string, bool> _cardStates;
        uint64_t _lastScrolledVersion = 0;
        double _copiedFeedbackUntil = 0.0;
    };
}
