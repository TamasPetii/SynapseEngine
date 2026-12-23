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

#include "UiSearchFilter.h"
#include <cctype>

namespace Syn::UI
{
    std::string UiSearchFilter::ToLowerAscii(std::string_view input) {
        std::string out;
        out.reserve(input.size());
        for (char c : input) out.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
        return out;
    }

    UiSearchFilter::UiSearchFilter(std::string_view query) {
        SetQuery(query);
    }

    void UiSearchFilter::SetQuery(std::string_view query) {
        _raw.assign(query);
        _tokens.clear();

        const std::string lower = ToLowerAscii(query);
        size_t i = 0;

        while (i < lower.size()) {
            while (i < lower.size() && std::isspace(static_cast<unsigned char>(lower[i]))) ++i;

            const size_t start = i;
            while (i < lower.size() && !std::isspace(static_cast<unsigned char>(lower[i]))) ++i;

            if (i > start) _tokens.emplace_back(lower.substr(start, i - start));
        }
    }

    bool UiSearchFilter::Matches(std::string_view text) const {
        if (_tokens.empty()) return true;
        if (text.empty()) return false;

        const std::string lowerText = ToLowerAscii(text);
        for (const auto& token : _tokens) {
            if (lowerText.find(token) == std::string::npos) return false;
        }

        return true;
    }

    bool UiSearchFilter::MatchesAny(std::string_view a, std::string_view b) const {
        if (_tokens.empty()) return true;
        if (a.empty() && b.empty()) return false;

        std::string combined;
        combined.reserve(a.size() + 1 + b.size());
        combined.append(a);
        combined.push_back(' ');
        combined.append(b);
        return Matches(combined);
    }

    void UiSearchState::ResetFrame() {
        _filterStack.clear();
        _dryRunDepth = 0;
        _dryRunMatches.clear();
    }

    void UiSearchState::Push(const UiSearchFilter* filter) {
        _filterStack.push_back(filter);
    }

    void UiSearchState::Pop() {
        if (!_filterStack.empty()) _filterStack.pop_back();
    }

    const UiSearchFilter* UiSearchState::Current() const noexcept {
        return _filterStack.empty() ? nullptr : _filterStack.back();
    }

    bool UiSearchState::IsActive() const noexcept {
        const auto* f = Current();
        return f && f->IsActive();
    }

    void UiSearchState::BeginDryRun() {
        ++_dryRunDepth;
        _dryRunMatches.push_back(0);
    }

    int UiSearchState::EndDryRun() {
        int matches = 0;
        if (!_dryRunMatches.empty()) {
            matches = _dryRunMatches.back();
            _dryRunMatches.pop_back();
        }

        if (_dryRunDepth > 0) --_dryRunDepth;
        if (!_dryRunMatches.empty()) _dryRunMatches.back() += matches;
        return matches;
    }

    void UiSearchState::RecordMatch() noexcept {
        if (!_dryRunMatches.empty()) ++_dryRunMatches.back();
    }
}
