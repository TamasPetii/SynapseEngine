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
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>

namespace Syn::UI
{
    // Persistent per-ID widget state (card open flags, tree expansion, split ratios, copy feedback timers).
    class UiStateStore {
    public:
        bool& CardOpen(std::string_view stableId, bool defaultOpen = true);
        bool& TreeNodeOpen(std::string_view stableId, bool defaultOpen = false);
        float& SplitRatio(std::string_view stableId, float defaultRatio = 0.25f);
        std::string& SearchQuery(std::string_view stableId);

        void TriggerCopyFeedback(std::string_view stableId, double durationSec = 1.8);
        bool IsCopyFeedbackActive(std::string_view stableId) const;

    private:
        static uint64_t HashId(std::string_view id) noexcept;

        std::unordered_map<uint64_t, bool> _cardStates;
        std::unordered_map<uint64_t, bool> _treeNodeStates;
        std::unordered_map<uint64_t, float> _splitRatios;
        std::unordered_map<uint64_t, double> _copyFeedbackUntil;
        std::unordered_map<uint64_t, std::string> _searchQueries;
    };
}
