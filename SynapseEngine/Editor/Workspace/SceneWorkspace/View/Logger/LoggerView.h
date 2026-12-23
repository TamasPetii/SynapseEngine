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
#include "Editor/Widgets/New/Core/UiTypes.h"
#include "Editor/Workspace/IView.h"
#include "EditorCore/ViewModels/SceneWorkspace/Logger/LoggerViewModel.h"
#include <cstdint>
#include <optional>

namespace Syn
{
    class LoggerView : public IView<LoggerViewModel>
    {
    public:
        void Draw(LoggerViewModel& vm) override;

    private:
        void DrawTopBar(LoggerViewModel& vm, const LoggerState& state);
        void DrawSettingsPopup(LoggerViewModel& vm, const LoggerState& state);
        void DrawLogTable(LoggerViewModel& vm, const LoggerState& state, float tableHeight);
        void DrawDetailPane(LoggerViewModel& vm, const LoggerEntry& entry, float detailHeight);
        void DrawEntryTooltip(const LoggerEntry& entry) const;
        void DrawEntryContextMenu(LoggerViewModel& vm, const LoggerEntry& entry) const;

        static UI::TextTone GetToneForLevel(LogLevel level);
        static std::optional<ImVec4> GetRowTintForLevel(LogLevel level);
        static const char* GetIconForLevel(LogLevel level);
        static const char* GetShortLevelTag(LogLevel level);

    private:
        uint64_t _lastScrolledVersion = 0;
    };
}
