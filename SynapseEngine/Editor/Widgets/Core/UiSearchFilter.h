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
#include <string>
#include <string_view>
#include <vector>

namespace Syn::UI
{
    class UiSearchFilter {
    public:
        UiSearchFilter() = default;
        explicit UiSearchFilter(std::string_view query);

        void SetQuery(std::string_view query);
        bool IsActive() const noexcept { return !_tokens.empty(); }
        std::string_view RawQuery() const noexcept { return _raw; }

        bool Matches(std::string_view text) const;
        bool MatchesAny(std::string_view a, std::string_view b) const;

    private:
        static std::string ToLowerAscii(std::string_view input);

        std::string _raw;
        std::vector<std::string> _tokens;
    };

    // Tracks the active search filter stack and two-pass dry-run match counting.
    class UiSearchState {
    public:
        void ResetFrame();

        void Push(const UiSearchFilter* filter);
        void Pop();
        const UiSearchFilter* Current() const noexcept;
        bool IsActive() const noexcept;

        void BeginDryRun();
        int EndDryRun();
        bool IsDryRun() const noexcept { return _dryRunDepth > 0; }
        void RecordMatch() noexcept;

    private:
        std::vector<const UiSearchFilter*> _filterStack;
        int _dryRunDepth = 0;
        std::vector<int> _dryRunMatches;
    };
}
