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
#include "Editor/Localization/TextKey.h"
#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace Syn
{
    struct LanguageInfo {
        std::string code;
        std::string name;
    };

    class LanguageManager {
    public:
        static LanguageManager& Instance();

        bool Initialize(std::filesystem::path directory, std::string_view fallbackCode = "en");
        bool SetActiveLanguage(std::string_view code);
        bool Reload();

        std::string_view Get(TextKey key) const;
        bool Has(TextKey key) const;

        std::string_view ActiveLanguage() const noexcept { return _activeCode; }
        std::span<const LanguageInfo> AvailableLanguages() const noexcept { return _languages; }

    private:
        using EntryMap = std::unordered_map<uint64_t, std::string>;

        LanguageManager() = default;

        bool LoadFile(const std::filesystem::path& filePath, EntryMap& outEntries) const;
        void ScanAvailableLanguages();
        void ReportMissing(TextKey key) const;

        std::filesystem::path _directory;
        std::string _activeCode = "en";
        std::string _fallbackCode = "en";
        EntryMap _active;
        EntryMap _fallback;
        std::vector<LanguageInfo> _languages;
        mutable std::unordered_set<uint64_t> _reportedMissing;
    };
}
