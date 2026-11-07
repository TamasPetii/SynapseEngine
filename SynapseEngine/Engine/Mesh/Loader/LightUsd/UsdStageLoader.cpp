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

#include "UsdStageLoader.h"
#include "UsdAssetResolver.h"
#include "Engine/Logger/SynLog.h"

#include <lightusd.hh>
#include <composition.hh>
#include <asset-resolution.hh>
#include <usdShade.hh>
#include <usdMtlx.hh>

#include <algorithm>
#include <limits>
#include <sstream>
#include <utility>
 
namespace Syn
{
    namespace
    {
        constexpr size_t MaxReportSamples = 24;
        constexpr size_t MaxLoggedWarningChars = 4096;

        void LogWarningText(const char* prefix, const std::string& warn)
        {
            if (warn.empty()) {
                return;
            }
            if (warn.size() <= MaxLoggedWarningChars) {
                Warning("{}{}", prefix, warn);
            }
            else {
                Warning("{}{} ... ({} more characters)", prefix, warn.substr(0, MaxLoggedWarningChars), warn.size() - MaxLoggedWarningChars);
            }
        }

        lightusd::USDLoadOptions MakeLoadOptions(const UsdImportConfig& config)
        {
            lightusd::USDLoadOptions options{};
            options.max_memory_limit_in_mb = static_cast<int32_t>(
                std::min<size_t>(config.maxLayerMemoryMB, static_cast<size_t>(std::numeric_limits<int32_t>::max())));
            return options;
        }

        bool HasUnresolvedArcs(const lightusd::Layer& layer)
        {
            return layer.check_unresolved_references() || layer.check_unresolved_payload()
                || layer.check_unresolved_inherits() || layer.check_unresolved_variant()
                || layer.check_unresolved_specializes();
        }

        bool IsTydraSurface(const lightusd::Stage& stage, const lightusd::Path& target)
        {
            const lightusd::Prim* prim = nullptr;
            std::string err;
            if (!stage.find_prim_at_path(lightusd::Path(target.prim_part(), ""), prim, &err) || !prim) {
                return true;
            }
            // NodeGraph passthroughs are resolved by Tydra itself.
            const auto* shader = prim->as<lightusd::Shader>();
            if (!shader) {
                return true;
            }
            const auto& value = shader->value;
            return value.as<lightusd::UsdPreviewSurface>() || value.as<lightusd::OpenPBRSurface>()
                || value.as<lightusd::MtlxOpenPBRSurface>() || value.as<lightusd::MtlxAutodeskStandardSurface>();
        }

        size_t DetachUnsupportedSurfaces(const lightusd::Stage& stage, lightusd::Prim& prim)
        {
            size_t detached = 0;
            if (auto* material = prim.get_data().as<lightusd::Material>()) {
                const auto targets = material->surface.get_connections();
                if (targets.size() == 1 && !IsTydraSurface(stage, targets[0])) {
                    material->surface = {};
                    ++detached;
                }
            }
            for (lightusd::Prim& child : prim.children()) {
                detached += DetachUnsupportedSurfaces(stage, child);
            }
            return detached;
        }

        // Tydra aborts the whole conversion when an outputs:surface points to a shader it cannot read
        // (typically MDL). Detached, the material becomes a warning and a default material instead.
        size_t DetachUnsupportedSurfaces(lightusd::Stage& stage)
        {
            size_t detached = 0;
            for (lightusd::Prim& root : stage.root_prims()) {
                detached += DetachUnsupportedSurfaces(stage, root);
            }
            return detached;
        }
    }

    bool UsdStageLoader::Load(const std::filesystem::path& path, lightusd::Stage& outStage)
    {
        m_path = path;
        m_report = CompositionReport{};
        if (!(lightusd::IsUSDZ(path.string()) ? LoadUsdz(outStage) : LoadLayered(outStage))) {
            return false;
        }
        if (const size_t detached = DetachUnsupportedSurfaces(outStage); detached > 0) {
            Warning("LightUSD: {} materials connect outputs:surface to a shader Tydra cannot read (MDL?), defaults used.", detached);
        }
        return true;
    }

    bool UsdStageLoader::LoadUsdz(lightusd::Stage& outStage)
    {
        std::string warn, err;
        if (!lightusd::LoadUSDFromFile(m_path.string(), &outStage, &warn, &err, MakeLoadOptions(m_config))) {
            Error("LightUSD: failed to load USDZ '{}': {}", m_path.string(), err);
            return false;
        }
        LogWarningText("LightUSD: ", warn);
        return true;
    }

    bool UsdStageLoader::LoadLayered(lightusd::Stage& outStage)
    {
        std::string warn, err;

        lightusd::Layer layer;
        if (!lightusd::LoadLayerFromFile(m_path.string(), &layer, &warn, &err, MakeLoadOptions(m_config))) {
            Error("LightUSD: failed to load root layer '{}': {}", m_path.string(), err);
            return false;
        }

        const std::string rootDir = m_path.parent_path().string();
        lightusd::AssetResolutionResolver resolver;
        resolver.set_current_working_path(rootDir);
        resolver.set_search_paths({ rootDir });
        resolver.set_enable_suffix_fallback(m_config.enableSuffixFallback);

        UsdAssetResolver assetResolver(m_path.parent_path());
        if (m_config.useCustomAssetResolver) {
            assetResolver.Install(resolver);
        }

        // Composed prims share data with the cached layers, keep the cache alive until LayerToStage.
        std::map<std::string, lightusd::Layer> layerCache;
        const bool composed = Compose(resolver, layer, layerCache, warn, err);

        m_report.indexResolved = assetResolver.GetIndexHits();
        m_report.ambiguous = assetResolver.GetAmbiguousHits();
        CollectMissingAssets(warn);
        LogWarningText("LightUSD composition: ", warn);
        AnalyzeLayer(layer);

        if (!composed) {
            Error("LightUSD: composition failed for '{}': {}", m_path.string(), err);
            LogCompositionReport(-1);
            return false;
        }

        std::string stageWarn;
        if (!lightusd::LayerToStage(std::move(layer), &outStage, &stageWarn, &err)) {
            Error("LightUSD: LayerToStage failed for '{}': {}", m_path.string(), err);
            return false;
        }
        LogWarningText("LightUSD LayerToStage: ", stageWarn);
        return true;
    }

    bool UsdStageLoader::Compose(lightusd::AssetResolutionResolver& resolver, lightusd::Layer& layer,
        std::map<std::string, lightusd::Layer>& layerCache, std::string& warn, std::string& err)
    {
        if (!layer.metas().subLayers.empty()) {
            lightusd::SublayersCompositionOptions options{};
            options.allow_parent_relative_paths = m_config.allowParentRelativePaths;
            options.error_when_asset_not_found = false;
            options.max_memory_limit_mb = m_config.maxLayerMemoryMB;
            options.max_asset_bytes = m_config.maxLayerMemoryMB * 1024 * 1024;

            lightusd::Layer composed;
            if (!lightusd::CompositeSublayers(resolver, layer, &composed, &warn, &err, options)) {
                return false;
            }
            layer = std::move(composed);
        }

        lightusd::AllArcsCompositionOptions options{};
        auto setupArc = [&](auto& arc) {
            arc.allow_parent_relative_paths = m_config.allowParentRelativePaths;
            arc.error_when_asset_not_found = false;
            arc.max_memory_limit_mb = m_config.maxLayerMemoryMB;
            arc.max_asset_bytes = m_config.maxLayerMemoryMB * 1024 * 1024;
            if (m_config.shareParsedLayers) {
                arc.layer_cache = &layerCache;
            }
        };
        setupArc(options.references);
        setupArc(options.payload);

        // One CompositeAllArcs call is one LIVRPS pass; a pass can reveal new arcs.
        int pass = 0;
        for (; pass < m_config.maxCompositionPasses && HasUnresolvedArcs(layer); ++pass) {
            lightusd::Layer composed;
            if (!lightusd::CompositeAllArcs(resolver, layer, &composed, &warn, &err, options)) {
                m_report.passes = pass;
                return false;
            }
            layer = std::move(composed);
        }

        m_report.passes = pass;
        if (pass == m_config.maxCompositionPasses && HasUnresolvedArcs(layer)) {
            Warning("LightUSD: composition did not converge after {} passes.", pass);
        }
        return true;
    }

    void UsdStageLoader::AddSample(std::string line)
    {
        if (m_report.samples.size() < MaxReportSamples) {
            m_report.samples.push_back(std::move(line));
        }
    }

    void UsdStageLoader::AnalyzeLayer(const lightusd::Layer& layer)
    {
        m_report.valid = true;

        struct Entry
        {
            const lightusd::PrimSpec* spec;
            std::string parentPath;
        };

        std::vector<Entry> stack;
        for (const auto& [name, spec] : layer.primspecs()) {
            stack.push_back(Entry{ &spec, "" });
        }

        while (!stack.empty()) {
            Entry entry = std::move(stack.back());
            stack.pop_back();

            const lightusd::PrimSpec& spec = *entry.spec;
            const std::string primPath = entry.parentPath + "/" + spec.name();

            ++m_report.primSpecs;
            ++m_report.primTypes[spec.typeName().empty() ? std::string("<untyped>") : spec.typeName()];

            switch (spec.specifier()) {
            case lightusd::Specifier::Def:   ++m_report.defs; break;
            case lightusd::Specifier::Over:  ++m_report.overs; break;
            case lightusd::Specifier::Class: ++m_report.classes; break;
            default: break;
            }

            const lightusd::PrimMeta& metas = spec.metas();
            if (metas.has_instanceable() && metas.get_instanceable()) {
                ++m_report.instanceable;
            }

            auto collectArcs = [&](const auto& listOps, const char* kind) {
                if (!listOps.has_value()) {
                    return;
                }
                for (const auto& [qual, items] : listOps.value()) {
                    for (const auto& item : items) {
                        ++m_report.remainingArcs;
                        AddSample(std::string("unresolved ") + kind + " " + primPath + " -> '" + item.asset_path.GetAssetPath() + "'");
                    }
                }
            };
            collectArcs(metas.references, "reference");
            collectArcs(metas.payload, "payload");

            for (const auto& child : spec.children()) {
                stack.push_back(Entry{ &child, primPath });
            }
        }
    }

    // LightUSD drops arcs whose asset was not found; the warning text is their only trace.
    void UsdStageLoader::CollectMissingAssets(const std::string& warn)
    {
        std::istringstream lines(warn);
        std::string line;
        while (std::getline(lines, line)) {
            if (line.find("Asset not found") != std::string::npos || line.find("Unsafe asset path") != std::string::npos) {
                ++m_report.missingAssets;
                AddSample(line);
            }
        }
    }

    void UsdStageLoader::LogCompositionReport(long long tydraMeshCount) const
    {
        const std::string file = m_path.filename().string();
        if (!m_report.valid) {
            Warning("LightUSD [{}]: no composition report (USDZ input).", file);
            return;
        }

        Info("LightUSD [{}] composition: passes={} primSpecs={} def={} over={} class={} instanceable={}",
            file, m_report.passes, m_report.primSpecs, m_report.defs, m_report.overs, m_report.classes, m_report.instanceable);
        for (const auto& [type, count] : m_report.primTypes) {
            Info("LightUSD [{}]   {:<20} x{}", file, type, count);
        }

        if (m_report.indexResolved > 0 || m_report.ambiguous > 0) {
            Warning("LightUSD [{}] {} assets found only via the scene file index, {} refused as ambiguous.",
                file, m_report.indexResolved, m_report.ambiguous);
        }

        const size_t lostArcs = m_report.missingAssets + m_report.remainingArcs;
        if (lostArcs > 0) {
            Warning("LightUSD [{}] lost arcs: {} missing assets, {} unresolved arcs:", file, m_report.missingAssets, m_report.remainingArcs);
            for (const std::string& line : m_report.samples) {
                Warning("LightUSD [{}]   {}", file, line);
            }
        }

        size_t geometry = 0;
        for (const char* type : { "Mesh", "PointInstancer", "BasisCurves", "Points" }) {
            if (auto it = m_report.primTypes.find(type); it != m_report.primTypes.end()) {
                geometry += it->second;
            }
        }

        if (geometry == 0 && lostArcs > 0) {
            Warning("LightUSD [{}] diagnosis: no geometry after composition and {} arcs were lost. The geometry is in files "
                "that were never loaded (missing download, omniverse:// or http URL, absolute path).", file, lostArcs);
        }
        else if (geometry == 0 && m_report.overs > m_report.defs) {
            Warning("LightUSD [{}] diagnosis: mostly 'over' prims and no geometry: the layers that define it were never loaded.", file);
        }
        else if (geometry == 0) {
            Warning("LightUSD [{}] diagnosis: the composed scene contains no geometry. Cross-check with usd_inspect.py.", file);
        }
        else if (tydraMeshCount == 0) {
            Warning("LightUSD [{}] diagnosis: {} geometry prims exist but Tydra produced 0 meshes "
                "(geometry only under 'over'/'class', invisible or guide purpose, unsupported instancing).", file, geometry);
        }
    }
}
