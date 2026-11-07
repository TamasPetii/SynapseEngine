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
#include "LightUsdLoader.h"

#include <cstddef>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace lightusd
{
    class Stage;
    class Layer;
    class AssetResolutionResolver;
}

namespace Syn
{
    class UsdStageLoader
    {
    public:
        explicit UsdStageLoader(const UsdImportConfig& config) : m_config(config) {}

        bool Load(const std::filesystem::path& path, lightusd::Stage& outStage);
        void LogCompositionReport(long long tydraMeshCount) const;
    private:
        struct CompositionReport
        {
            bool valid = false;
            int passes = 0;
            size_t primSpecs = 0;
            size_t defs = 0;
            size_t overs = 0;
            size_t classes = 0;
            size_t instanceable = 0;
            size_t remainingArcs = 0;
            size_t missingAssets = 0;
            size_t indexResolved = 0;
            size_t ambiguous = 0;
            std::map<std::string, size_t> primTypes;
            std::vector<std::string> samples;
        };

        bool LoadUsdz(lightusd::Stage& outStage);
        bool LoadLayered(lightusd::Stage& outStage);
        bool Compose(lightusd::AssetResolutionResolver& resolver, lightusd::Layer& layer, std::map<std::string, lightusd::Layer>& layerCache, std::string& warn, std::string& err);

        void AnalyzeLayer(const lightusd::Layer& layer);
        void CollectMissingAssets(const std::string& warn);
        void AddSample(std::string line);

        const UsdImportConfig& m_config;
        std::filesystem::path m_path;
        CompositionReport m_report;
    };
}
