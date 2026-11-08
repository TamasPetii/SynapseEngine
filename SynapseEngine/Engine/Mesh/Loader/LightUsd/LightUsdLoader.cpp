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

#include "LightUsdLoader.h"
#include "UsdStageLoader.h"
#include "TydraSceneConverter.h"
#include "TydraToRawConverter.h"
#include "Engine/Logger/SynLog.h"
#include "Engine/ServiceLocator.h"

#include <lightusd.hh>
#include <tydra/render-data.hh>
#include <taskflow/taskflow.hpp>

#include <algorithm>
#include <cctype>

namespace Syn
{
    namespace
    {
        constexpr size_t MaxLoggedWarnings = 3;
        constexpr size_t MaxWarningLineChars = 300;

        bool IsSourceLocation(std::string_view token)
        {
            for (std::string_view ext : { ".cc:", ".cpp:", ".hh:", ".h:" }) {
                if (token.find(ext) != std::string_view::npos) {
                    return true;
                }
            }
            return false;
        }

        // Drops the "<file>.cc:Func():123" tokens LightUSD prefixes every message with.
        std::string StripSourceLocations(std::string_view line)
        {
            std::string out;
            size_t pos = 0;
            while (pos < line.size() && out.size() < MaxWarningLineChars) {
                const size_t end = std::min(line.find(' ', pos), line.size());
                const std::string_view token = line.substr(pos, end - pos);
                pos = end + 1;
                if (token.empty() || IsSourceLocation(token)) {
                    continue;
                }
                if (!out.empty()) out += ' ';
                out += token;
            }
            return out;
        }

        // "drawn" counts every mesh descriptor: an engine that copies geometry per descriptor stores that much.
        void LogGeometryStats(const RawModel& model)
        {
            constexpr double MiB = 1024.0 * 1024.0;
            using VertexType = decltype(RawMesh::vertices)::value_type;

            size_t uniqueVertices = 0, uniqueIndices = 0;
            for (const RawMesh& mesh : model.meshes) {
                uniqueVertices += mesh.vertices.size();
                uniqueIndices += mesh.indices.size();
            }
            size_t drawnVertices = 0, drawnIndices = 0;
            for (const MeshInstanceDescriptor& desc : model.meshNodeDescriptors) {
                drawnVertices += desc.vertexCount;
                drawnIndices += desc.indexCount;
            }

            const auto mib = [](size_t v, size_t i) { return static_cast<double>(v * sizeof(VertexType) + i * sizeof(uint32_t)) / MiB; };
            Info("LightUSD: geometry unique {} verts / {} tris ({:.1f} MiB), drawn {} verts / {} tris ({:.1f} MiB, x{:.1f})",
                uniqueVertices, uniqueIndices / 3, mib(uniqueVertices, uniqueIndices),
                drawnVertices, drawnIndices / 3, mib(drawnVertices, drawnIndices),
                uniqueIndices > 0 ? static_cast<double>(drawnIndices) / static_cast<double>(uniqueIndices) : 0.0);
        }
    }

    // Tydra writes one line per prim (e.g. a missing `extent` on every mesh): log only the first few and a count.
    void LogLightUsdWarnings(std::string_view prefix, const std::string& text)
    {
        size_t total = 0;
        size_t pos = 0;
        while (pos < text.size()) {
            const size_t end = std::min(text.find('\n', pos), text.size());
            const std::string_view line(text.data() + pos, end - pos);
            pos = end + 1;
            if (line.find_first_not_of(" \t\r") == std::string_view::npos) {
                continue;
            }
            if (total++ < MaxLoggedWarnings) {
                Warning("{}{}", prefix, StripSourceLocations(line));
            }
        }
        if (total > MaxLoggedWarnings) {
            Warning("{}... {} more warnings not shown ({} total).", prefix, total - MaxLoggedWarnings, total);
        }
    }

    std::vector<std::string> LightUsdLoader::GetSupportedExtensions() const
    {
        return { ".usd", ".usda", ".usdc", ".usdz" };
    }

    std::optional<RawModel> LightUsdLoader::LoadFile(const std::filesystem::path& path)
    {
        UsdStageLoader stageLoader(m_config);
        lightusd::Stage stage;
        if (!stageLoader.Load(path, stage)) {
            return std::nullopt;
        }

        lightusd::tydra::RenderScene scene;
        if (!TydraSceneConverter(m_config).Convert(stage, path, scene)) {
            stageLoader.LogCompositionReport(-1);
            return std::nullopt;
        }

        if (scene.meshes.empty()) {
            stageLoader.LogCompositionReport(0);
            Error("LightUSD: '{}' produced no meshes, see the composition report above.", path.string());
            return std::nullopt;
        }
        if (m_config.alwaysLogCompositionReport) {
            stageLoader.LogCompositionReport(static_cast<long long>(scene.meshes.size()));
        }

        auto model = TydraToRawConverter(m_config).Convert(scene, *ServiceLocator::Get<tf::Executor>());
        if (!model) {
            return std::nullopt;
        }
        if (model->meshes.empty()) {
            Error("LightUSD: '{}' produced no renderable geometry (all {} meshes were rejected).", path.string(), scene.meshes.size());
            return std::nullopt;
        }

        LogGeometryStats(*model);
        Info("LightUSD: '{}' -> meshes={} materials={} nodes={}", path.filename().string(), model->meshes.size(), model->materials.size(), model->nodeTransforms.size());
        return model;
    }
}
