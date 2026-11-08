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
#include "Engine/SynApi.h"
#include "../IMeshLoader.h"

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace Syn
{
    struct UsdImportConfig
    {
        int maxCompositionPasses = 16;
        bool allowParentRelativePaths = true;
        bool useCustomAssetResolver = true;
        bool enableSuffixFallback = true;
        bool shareParsedLayers = true;
        bool alwaysLogCompositionReport = false;
        // Per-layer file size and USDC decode budget; LightUSD's default 512 MB is too small for production layers.
        size_t maxLayerMemoryMB = 16384;

        bool expandPointInstancers = true;
        bool computeTangents = true;

        bool flipTexcoordV = true;
    };

    // LightUSD reports one line per prim; identical messages are grouped and logged with a count.
    void LogLightUsdWarnings(std::string_view prefix, const std::string& text);

    class SYN_API LightUsdLoader : public IMeshLoader
    {
    public:
        LightUsdLoader() = default;
        explicit LightUsdLoader(const UsdImportConfig& config) : m_config(config) {}
        virtual ~LightUsdLoader() = default;

        virtual std::optional<RawModel> LoadFile(const std::filesystem::path& path) override;
        virtual std::vector<std::string> GetSupportedExtensions() const override;

        UsdImportConfig& GetConfig() noexcept { return m_config; }
    private:
        UsdImportConfig m_config{};
    };
}
