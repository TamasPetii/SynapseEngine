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

#include "UiStateStore.h"
#include "Editor/Localization/TextKey.h"
#include <imgui.h>

namespace Syn::UI
{
    uint64_t UiStateStore::HashId(std::string_view id) noexcept {
        return HashTextKey(id);
    }

    bool& UiStateStore::CardOpen(std::string_view stableId, bool defaultOpen) {
        return _cardStates.emplace(HashId(stableId), defaultOpen).first->second;
    }

    bool& UiStateStore::TreeNodeOpen(std::string_view stableId, bool defaultOpen) {
        return _treeNodeStates.emplace(HashId(stableId), defaultOpen).first->second;
    }

    float& UiStateStore::SplitRatio(std::string_view stableId, float defaultRatio) {
        return _splitRatios.emplace(HashId(stableId), defaultRatio).first->second;
    }

    std::string& UiStateStore::SearchQuery(std::string_view stableId) {
        return _searchQueries[HashId(stableId)];
    }

    void UiStateStore::TriggerCopyFeedback(std::string_view stableId, double durationSec) {
        if (stableId.empty()) return;
        _copyFeedbackUntil[HashId(stableId)] = ImGui::GetTime() + durationSec;
    }

    bool UiStateStore::IsCopyFeedbackActive(std::string_view stableId) const {
        if (stableId.empty()) return false;

        const auto it = _copyFeedbackUntil.find(HashId(stableId));
        if (it == _copyFeedbackUntil.end()) return false;

        return ImGui::GetTime() < it->second;
    }
}
