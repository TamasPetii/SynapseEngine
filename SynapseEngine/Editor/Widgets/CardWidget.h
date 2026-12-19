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
#include <imgui.h>

namespace Syn::UI {
    enum class CardExpandCommand {
        None,
        ExpandAll,
        CollapseAll
    };

    class ScopedCardExpandCommand {
    public:
        explicit ScopedCardExpandCommand(CardExpandCommand cmd);
        ~ScopedCardExpandCommand();
        ScopedCardExpandCommand(const ScopedCardExpandCommand&) = delete;
        ScopedCardExpandCommand& operator=(const ScopedCardExpandCommand&) = delete;
    private:
        CardExpandCommand _previous = CardExpandCommand::None;
    };

    bool BeginCard(const char* label, const char* icon, bool& isOpen);
    void EndCard();
}