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

#include "TydraSceneConverter.h"
#include "UsdAssetResolver.h"
#include "Engine/Logger/SynLog.h"

#include <lightusd.hh>
#include <asset-resolution.hh>
#include <tydra/render-data.hh>
#include <tydra/render-data-converter.hh>

namespace Syn
{
    namespace
    {
        // Files inside a USDZ are not reachable by path, so their still-encoded bytes are embedded.
        void EmbedUsdzTextures(const lightusd::USDZAsset& usdz, lightusd::tydra::RenderScene& scene)
        {
            const uint8_t* base = usdz.is_mmaped() ? usdz.addr : usdz.data.data();
            const size_t size = usdz.is_mmaped() ? usdz.size : usdz.data.size();
            for (auto& image : scene.images) {
                if (image.buffer_id >= 0) {
                    continue;
                }
                std::string name = image.asset_identifier;
                if (name.rfind("./", 0) == 0) {
                    name.erase(0, 2);
                }
                const auto it = usdz.asset_map.find(name);
                if (it == usdz.asset_map.end() || it->second.first >= it->second.second || it->second.second > size) {
                    Warning("LightUSD: texture '{}' not found in the USDZ archive.", image.asset_identifier);
                    continue;
                }
                lightusd::tydra::BufferData buffer;
                buffer.data.assign(base + it->second.first, base + it->second.second);
                image.buffer_id = static_cast<int64_t>(scene.buffers.size());
                scene.buffers.push_back(std::move(buffer));
            }
        }
    }

    bool TydraSceneConverter::Convert(const lightusd::Stage& stage, const std::filesystem::path& path, lightusd::tydra::RenderScene& outScene) const
    {
        using MeshConfig = lightusd::tydra::MeshConverterConfig;
        const std::string pathStr = path.string();

        lightusd::tydra::RenderSceneConverterEnv env(stage);
        env.usd_filename = pathStr;

        auto& scene = env.scene_config;
        scene.merge_meshes = false;
        scene.flatten_optimized_render_tree = false;
        scene.num_threads = 0;
        // Tydra only resolves texture paths; the ImageManager loads and decodes them asynchronously.
        scene.load_texture_assets = false;
        scene.expand_point_instancers = m_config.expandPointInstancers;
        scene.enable_value_clips = false;
        // Flattened instances get one copy of the material each; merge the identical ones.
        scene.dedup_materials_by_texture_identity = true;

        auto& mesh = env.mesh_config;
        mesh.triangulate = true;
        mesh.triangulation_method = MeshConfig::TriangulationMethod::Earcut;
        mesh.validate_geomsubset = true;
        mesh.build_vertex_indices = true;
        mesh.prefer_non_indexed = false;
        mesh.compute_normals = true;
        mesh.compute_tangents_and_binormals = m_config.computeTangents;
        mesh.compute_tangents_only_with_normal_map = true;
        mesh.defer_tangent_computation = false;
        mesh.normal_storage = MeshConfig::NormalStorageFormat::Float3;
        mesh.tangent_storage = MeshConfig::TangentStorageFormat::Float3;
        mesh.extract_all_texcoords = false;
        mesh.subdivision_level = 0;

        auto& material = env.material_config;
        material.assign_default_material = false;
        material.allow_texture_load_failure = true;
        material.allow_missing_asset = true;
        material.strict_material_check = false;

        // Both are referenced by env.asset_resolver until ConvertToRenderScene returns.
        lightusd::USDZAsset usdzAsset{};
        UsdAssetResolver assetResolver(path.parent_path());

        if (!lightusd::IsUSDZ(pathStr)) {
            env.set_search_paths({ path.parent_path().string() });
            if (m_config.useCustomAssetResolver) {
                assetResolver.Install(env.asset_resolver);
            }
        }
        else {
            std::string usdzWarn, usdzErr;
            if (!lightusd::ReadUSDZAssetInfoFromFile(pathStr, &usdzAsset, &usdzWarn, &usdzErr)) {
                Warning("LightUSD: USDZ asset info read failed for '{}': {}", pathStr, usdzErr);
            }
            else if (!lightusd::SetupUSDZAssetResolution(env.asset_resolver, &usdzAsset)) {
                Warning("LightUSD: failed to bind USDZ asset resolver for '{}'.", pathStr);
            }
            if (!usdzWarn.empty()) {
                Warning("LightUSD USDZ: {}", usdzWarn);
            }
        }

        lightusd::tydra::RenderSceneConverter converter;
        const bool ok = converter.ConvertToRenderScene(env, &outScene);
        LogLightUsdWarnings("LightUSD Tydra: ", converter.GetWarning());
        if (!ok) {
            Error("LightUSD: Tydra conversion failed for '{}': {}", pathStr, converter.GetError());
            return false;
        }
        if (lightusd::IsUSDZ(pathStr)) {
            EmbedUsdzTextures(usdzAsset, outScene);
        }

        Info("LightUSD: '{}' -> tydra meshes={} materials={} textures={} instances={} lights={}",
            path.filename().string(), outScene.meshes.size(), outScene.materials.size(),
            outScene.textures.size(), outScene.instances.size(), outScene.lights.size());
        return true;
    }
}
