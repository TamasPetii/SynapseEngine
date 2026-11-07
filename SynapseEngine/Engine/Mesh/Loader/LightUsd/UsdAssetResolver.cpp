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

#include "UsdAssetResolver.h"

#include <asset-resolution.hh>

#include <fstream>
#include <system_error>

namespace Syn
{
    namespace
    {
        namespace fs = std::filesystem;

        constexpr size_t MaxIndexedFiles = 500000;

        bool IsRegularFile(const fs::path& path)
        {
            std::error_code ec;
            return fs::is_regular_file(path, ec) && !ec;
        }

        bool TryBase(const fs::path& base, const fs::path& asset, std::string& out)
        {
            if (base.empty()) {
                return false;
            }
            const fs::path candidate = (base / asset).lexically_normal();
            if (!IsRegularFile(candidate)) {
                return false;
            }
            out = candidate.generic_string();
            return true;
        }

        int ResolveCallback(const char* assetName, const std::vector<std::string>& searchPaths, std::string* resolved, std::string*, void* userdata)
        {
            if (!assetName || !resolved || !userdata) {
                return -1;
            }
            return static_cast<UsdAssetResolver*>(userdata)->Resolve(assetName, searchPaths, *resolved) ? 0 : -1;
        }

        int SizeCallback(const char* resolvedName, uint64_t* nbytes, std::string* err, void*)
        {
            std::error_code ec;
            const auto size = fs::file_size(fs::path(resolvedName), ec);
            if (ec) {
                if (err) *err += "Cannot stat " + std::string(resolvedName) + ": " + ec.message() + "\n";
                return -1;
            }
            *nbytes = static_cast<uint64_t>(size);
            return 0;
        }

        int ReadCallback(const char* resolvedName, uint64_t reqBytes, uint8_t* outBuf, uint64_t* nbytes, std::string* err, void*)
        {
            std::ifstream file(fs::path(resolvedName), std::ios::binary);
            if (!file) {
                if (err) *err += "Cannot open " + std::string(resolvedName) + "\n";
                return -1;
            }
            file.read(reinterpret_cast<char*>(outBuf), static_cast<std::streamsize>(reqBytes));
            *nbytes = static_cast<uint64_t>(file.gcount());
            return 0;
        }
    }

    UsdAssetResolver::UsdAssetResolver(std::filesystem::path sceneRoot)
        : m_sceneRoot(std::move(sceneRoot))
    {
    }

    void UsdAssetResolver::Install(lightusd::AssetResolutionResolver& resolver)
    {
        m_resolver = &resolver;

        lightusd::AssetResolutionHandler handler{};
        handler.resolve_fun = &ResolveCallback;
        handler.size_fun = &SizeCallback;
        handler.read_fun = &ReadCallback;
        handler.userdata = this;
        resolver.register_wildcard_asset_resolution_handler(handler);
    }

    bool UsdAssetResolver::Resolve(const std::string& assetPath, const std::vector<std::string>& searchPaths, std::string& outResolved)
    {
        if (assetPath.empty() || assetPath.find("://") != std::string::npos) {
            return false;
        }

        const fs::path asset = fs::path(assetPath).lexically_normal();
        if (asset.is_absolute()) {
            if (!IsRegularFile(asset)) {
                return false;
            }
            outResolved = asset.generic_string();
            return true;
        }

        // LightUSD sets the working path to the directory of the layer that authored the arc.
        if (m_resolver && TryBase(m_resolver->current_working_path(), asset, outResolved)) {
            return true;
        }
        for (const std::string& searchPath : searchPaths) {
            if (TryBase(searchPath, asset, outResolved)) {
                return true;
            }
        }
        return TryBase(m_sceneRoot, asset, outResolved) || ResolveFromSceneIndex(asset, outResolved);
    }

    // Fallback for arcs whose authoring directory LightUSD loses (e.g. payloads inside variants):
    // accept a file under the scene root whose path ends with the authored path, if it is unique.
    bool UsdAssetResolver::ResolveFromSceneIndex(const fs::path& asset, std::string& outResolved)
    {
        fs::path tail;
        bool leading = true;
        for (const fs::path& part : asset) {
            if (leading && (part == ".." || part == ".")) {
                continue;
            }
            leading = false;
            tail /= part;
        }
        if (tail.empty() || m_sceneRoot.empty()) {
            return false;
        }

        std::call_once(m_indexOnce, [this] {
            std::error_code ec;
            fs::recursive_directory_iterator it(m_sceneRoot, fs::directory_options::skip_permission_denied, ec);
            for (fs::recursive_directory_iterator end; !ec && it != end && m_indexedFiles.size() < MaxIndexedFiles; it.increment(ec)) {
                std::error_code typeEc;
                if (it->is_regular_file(typeEc) && !typeEc) {
                    m_indexedFiles.push_back(it->path().lexically_normal().generic_string());
                }
            }
        });

        const std::string suffix = "/" + tail.generic_string();
        const std::string* match = nullptr;
        for (const std::string& file : m_indexedFiles) {
            if (file.size() < suffix.size() || file.compare(file.size() - suffix.size(), suffix.size(), suffix) != 0) {
                continue;
            }
            if (match) {
                ++m_ambiguousHits;
                return false;
            }
            match = &file;
        }

        if (!match) {
            return false;
        }
        ++m_indexHits;
        outResolved = *match;
        return true;
    }
}
