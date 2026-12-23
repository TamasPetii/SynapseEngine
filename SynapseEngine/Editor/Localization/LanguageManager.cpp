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

#include "LanguageManager.h"
#include <algorithm>
#include <fstream>
#include <nlohmann/json.hpp>
#include <print>

namespace Syn
{
    static void FlattenJsonObject(const nlohmann::json& node, const std::string& prefix, std::unordered_map<uint64_t, std::string>& outEntries) {
        for (const auto& [key, value] : node.items()) {
            if (prefix.empty() && key == "meta") continue;

            std::string fullKey;
            fullKey.reserve(prefix.size() + 1 + key.size());
            if (!prefix.empty()) {
                fullKey.append(prefix);
                fullKey.push_back('.');
            }
            fullKey.append(key);

            if (value.is_object()) FlattenJsonObject(value, fullKey, outEntries);
            else if (value.is_string()) outEntries[HashTextKey(fullKey)] = value.get<std::string>();
        }
    }

    LanguageManager& LanguageManager::Instance() {
        static LanguageManager instance;
        return instance;
    }

    bool LanguageManager::Initialize(std::filesystem::path directory, std::string_view fallbackCode) {
        _directory = std::move(directory);
        _fallbackCode.assign(fallbackCode.empty() ? "en" : fallbackCode);
        _activeCode = _fallbackCode;
        _active.clear();
        _fallback.clear();
        _reportedMissing.clear();

        ScanAvailableLanguages();
        return LoadFile(_directory / (_fallbackCode + ".json"), _fallback);
    }

    bool LanguageManager::SetActiveLanguage(std::string_view code) {
        if (code.empty()) return false;

        _reportedMissing.clear();
        if (code == _fallbackCode) {
            _active.clear();
            _activeCode = _fallbackCode;
            return true;
        }

        EntryMap loaded;
        if (!LoadFile(_directory / (std::string(code) + ".json"), loaded)) return false;

        _active = std::move(loaded);
        _activeCode.assign(code);
        return true;
    }

    bool LanguageManager::Reload() {
        if (_directory.empty()) return false;

        _reportedMissing.clear();
        ScanAvailableLanguages();

        EntryMap nextFallback;
        const bool fallbackOk = LoadFile(_directory / (_fallbackCode + ".json"), nextFallback);
        if (fallbackOk) _fallback = std::move(nextFallback);

        if (_activeCode == _fallbackCode) {
            _active.clear();
            return fallbackOk;
        }

        EntryMap nextActive;
        if (!LoadFile(_directory / (_activeCode + ".json"), nextActive)) return false;

        _active = std::move(nextActive);
        return fallbackOk;
    }

    std::string_view LanguageManager::Get(TextKey key) const {
        if (key.IsEmpty()) return {};

        if (!_active.empty()) {
            const auto it = _active.find(key.hash);
            if (it != _active.end()) return it->second;
        }

        const auto fbIt = _fallback.find(key.hash);
        if (fbIt != _fallback.end()) return fbIt->second;

        ReportMissing(key);
        return key.id;
    }

    bool LanguageManager::Has(TextKey key) const {
        if (key.IsEmpty()) return false;
        if (!_active.empty() && _active.contains(key.hash)) return true;
        return _fallback.contains(key.hash);
    }

    bool LanguageManager::LoadFile(const std::filesystem::path& filePath, EntryMap& outEntries) const {
        std::ifstream stream(filePath);
        if (!stream.is_open()) {
            std::println(stderr, "[Localization] Failed to open file: {}", filePath.string());
            return false;
        }

        const nlohmann::json root = nlohmann::json::parse(stream, nullptr, false);
        if (root.is_discarded() || !root.is_object()) {
            std::println(stderr, "[Localization] Failed to parse JSON: {}", filePath.string());
            return false;
        }

        outEntries.clear();
        FlattenJsonObject(root, {}, outEntries);
        return true;
    }

    void LanguageManager::ScanAvailableLanguages() {
        _languages.clear();

        std::error_code ec;
        if (!std::filesystem::exists(_directory, ec) || !std::filesystem::is_directory(_directory, ec)) return;

        for (const auto& entry : std::filesystem::directory_iterator(_directory, ec)) {
            if (!entry.is_regular_file(ec) || entry.path().extension() != ".json") continue;

            LanguageInfo info;
            info.code = entry.path().stem().string();
            info.name = info.code;

            std::ifstream stream(entry.path());
            if (stream.is_open()) {
                const nlohmann::json root = nlohmann::json::parse(stream, nullptr, false);
                if (!root.is_discarded() && root.is_object() && root.contains("meta") && root["meta"].is_object()) {
                    const auto& meta = root["meta"];
                    if (meta.contains("code") && meta["code"].is_string()) info.code = meta["code"].get<std::string>();
                    if (meta.contains("name") && meta["name"].is_string()) info.name = meta["name"].get<std::string>();
                }
            }

            _languages.push_back(std::move(info));
        }

        std::sort(_languages.begin(), _languages.end(), [](const LanguageInfo& a, const LanguageInfo& b) {
            return a.code < b.code;
        });
    }

    void LanguageManager::ReportMissing(TextKey key) const {
#ifdef SYN_DEBUG
        if (_reportedMissing.insert(key.hash).second)
            std::println(stderr, "[Localization] Missing key '{}' for language '{}'", key.id, _activeCode);
#else
        (void)key;
#endif
    }
}
