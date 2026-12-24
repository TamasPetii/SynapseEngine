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
#include <string_view>

namespace Syn
{
    constexpr uint64_t HashTextKey(std::string_view key) noexcept {
        uint64_t hash = 14695981039346656037ULL;
        for (char c : key) {
            hash ^= static_cast<uint64_t>(static_cast<unsigned char>(c));
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    struct TextKey {
        std::string_view id{};
        uint64_t hash = 0;

        constexpr TextKey() noexcept = default;
        constexpr TextKey(const char* keyId) noexcept
            : id(keyId)
            , hash(HashTextKey(keyId))
        {}

        constexpr bool IsEmpty() const noexcept { return id.empty(); }
        constexpr bool operator==(const TextKey& rhs) const noexcept = default;
    };
}
