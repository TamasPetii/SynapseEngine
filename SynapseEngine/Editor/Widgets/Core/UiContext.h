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
#include "UiSearchFilter.h"
#include "UiStateStore.h"
#include "UiTypes.h"
#include <vector>

namespace Syn::UI
{
    class UiContext {
    public:
        void BeginFrame();

        UiStateStore& State() noexcept { return _state; }
        const UiStateStore& State() const noexcept { return _state; }

        UiSearchState& Search() noexcept { return _search; }
        const UiSearchState& Search() const noexcept { return _search; }

        void PushExpandCommand(ExpandCommand cmd);
        void PopExpandCommand();
        ExpandCommand CurrentExpandCommand() const noexcept;

        void PushIndent(int delta = 1);
        void PopIndent();
        int CurrentIndent() const noexcept;

        void PushDisabled(bool disabled);
        void PopDisabled();
        bool IsDisabled() const noexcept;

        void PushCardBottomY(float bottomY);
        void PopCardBottomY();
        bool HasCardBottomY() const noexcept;
        float CurrentCardBottomY() const noexcept;

    private:
        UiStateStore _state;
        UiSearchState _search;
        std::vector<int> _indentStack;
        std::vector<bool> _disabledStack;
        std::vector<ExpandCommand> _expandStack;
        std::vector<float> _cardBottomStack;
    };

    UiContext& GetContext();
    void BeginFrame();
}
