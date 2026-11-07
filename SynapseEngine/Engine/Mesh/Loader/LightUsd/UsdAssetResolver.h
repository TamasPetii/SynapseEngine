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
#include <atomic>
#include <cstddef>
#include <filesystem>
#include <mutex>
#include <string>
#include <vector>

namespace lightusd { class AssetResolutionResolver; }

namespace Syn
{
    // LightUSD's built-in lookup rejects every path containing "..", which silently drops
    // most references in production scenes. This resolver handles them.
    class UsdAssetResolver
    {
    public:
        explicit UsdAssetResolver(std::filesystem::path sceneRoot);

        UsdAssetResolver(const UsdAssetResolver&) = delete;
        UsdAssetResolver& operator=(const UsdAssetResolver&) = delete;

        // Must outlive 'resolver'.
        void Install(lightusd::AssetResolutionResolver& resolver);

        bool Resolve(const std::string& assetPath, const std::vector<std::string>& searchPaths, std::string& outResolved);

        size_t GetIndexHits() const noexcept { return m_indexHits; }
        size_t GetAmbiguousHits() const noexcept { return m_ambiguousHits; }

    private:
        bool ResolveFromSceneIndex(const std::filesystem::path& assetPath, std::string& outResolved);

        std::filesystem::path m_sceneRoot;
        const lightusd::AssetResolutionResolver* m_resolver = nullptr;

        std::once_flag m_indexOnce;
        std::vector<std::string> m_indexedFiles;
        std::atomic<size_t> m_indexHits{ 0 };
        std::atomic<size_t> m_ambiguousHits{ 0 };
    };
}
