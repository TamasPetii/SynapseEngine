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

#include "UiContext.h"
#include <algorithm>

namespace Syn::UI
{
    void UiContext::BeginFrame() {
        _search.ResetFrame();
        _expandStack.clear();
        _indentStack.clear();
        _disabledStack.clear();
        _cardBottomStack.clear();
    }

    void UiContext::PushExpandCommand(ExpandCommand cmd) {
        _expandStack.push_back(cmd);
    }

    void UiContext::PopExpandCommand() {
        if (!_expandStack.empty()) _expandStack.pop_back();
    }

    ExpandCommand UiContext::CurrentExpandCommand() const noexcept {
        return _expandStack.empty() ? ExpandCommand::None : _expandStack.back();
    }

    void UiContext::PushIndent(int delta) {
        _indentStack.push_back(std::max(0, CurrentIndent() + delta));
    }

    void UiContext::PopIndent() {
        if (!_indentStack.empty()) _indentStack.pop_back();
    }

    int UiContext::CurrentIndent() const noexcept {
        return _indentStack.empty() ? 0 : _indentStack.back();
    }

    void UiContext::PushDisabled(bool disabled) {
        _disabledStack.push_back(IsDisabled() || disabled);
    }

    void UiContext::PopDisabled() {
        if (!_disabledStack.empty()) _disabledStack.pop_back();
    }

    bool UiContext::IsDisabled() const noexcept {
        return !_disabledStack.empty() && _disabledStack.back();
    }

    void UiContext::PushCardBottomY(float bottomY) {
        _cardBottomStack.push_back(bottomY);
    }

    void UiContext::PopCardBottomY() {
        if (!_cardBottomStack.empty()) _cardBottomStack.pop_back();
    }

    bool UiContext::HasCardBottomY() const noexcept {
        return !_cardBottomStack.empty();
    }

    float UiContext::CurrentCardBottomY() const noexcept {
        return _cardBottomStack.empty() ? 0.0f : _cardBottomStack.back();
    }

    UiContext& GetContext() {
        static UiContext s_context;
        return s_context;
    }

    void BeginFrame() {
        GetContext().BeginFrame();
    }
}
