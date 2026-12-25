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

#include "TestSceneSource.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Scene/Insiders/SceneInsider.h"
#include "Engine/ServiceLocator.h"
#include "Engine/Component/Core/TransformComponent.h"
#include "Engine/Component/Core/CameraComponent.h"
#include "Engine/Component/Core/TagComponent.h"
#include "Engine/Component/Rendering/ModelComponent.h"
#include "Engine/Mesh/Factory/MeshFactory.h"
#include "Engine/Mesh/ModelManager.h"
#include "Engine/Shader/ShaderManager.h"
#include "Engine/Mesh/MeshSourceNames.h"
#include "Engine/Component/Rendering/MaterialOverrideComponent.h"
#include "Engine/Component/Rendering/PipelineOverrideComponent.h"
#include "Engine/Material/MaterialManager.h"
#include "Engine/Animation/AnimationManager.h"
#include "Engine/Component/Rendering/AnimationComponent.h"
#include "Engine/Component/Light/Point/PointLightComponent.h"
#include "Engine/Component/Light/Spot/SpotLightComponent.h"
#include "Engine/Component/Light/Direction/DirectionLightComponent.h"
#include "Engine/Component/Physics/BoxColliderComponent.h"
#include "Engine/Component/Physics/SphereColliderComponent.h"
#include "Engine/Component/Physics/CapsuleColliderComponent.h"
#include "Engine/Component/Physics/ConvexColliderComponent.h"
#include "Engine/Component/Physics/MeshColliderComponent.h"
#include "Engine/Component/Physics/RigidBodyComponent.h"
#include "Engine/Component/Audio/AudioSourceComponent.h"
#include "Engine/Component/Audio/AudioListenerComponent.h"
#include "Engine/Image/ImageManager.h"
#include "Engine/Logger/SynLog.h"
#include "Engine/Utils/PathUtils.h"
#include "Engine/Audio/AudioManager.h"
#include "Engine/Video/VideoManager.h"
#include "Engine/Environment/EnvironmentManager.h"
 
#include <algorithm>
#include <random>
#include <fstream>
#include <string>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace Syn
{
    namespace
    {
        glm::vec3 ReadVec3(const json& j, const char* key, const glm::vec3& def)
        {
            if (!j.contains(key)) return def;
            const json& v = j[key];
            if (v.is_number()) return glm::vec3(v.get<float>());
            if (v.is_array() && v.size() == 3) return glm::vec3(v[0].get<float>(), v[1].get<float>(), v[2].get<float>());
            return def;
        }

        glm::vec4 ReadColor(const json& j, const char* key, const glm::vec4& def)
        {
            if (!j.contains(key)) return def;
            const json& v = j[key];
            if (v.is_array() && (v.size() == 3 || v.size() == 4))
                return glm::vec4(v[0].get<float>(), v[1].get<float>(), v[2].get<float>(), v.size() == 4 ? v[3].get<float>() : 1.0f);
            return def;
        }
    }

    bool TestSceneSource::Populate(Scene& scene)
    {
        Registry& registry = SceneInsider::GetRegistry(scene, SceneInsider::GetKey());
        EntityID& sceneCam = SceneInsider::GetSceneCameraEntity(scene, SceneInsider::GetKey());
        EntityID& debugCam = SceneInsider::GetDebugCameraEntity(scene, SceneInsider::GetKey());
        HierarchyManager* hm = scene.GetHierarchyManager();

        auto modelManager = ServiceLocator::Get<ModelManager>();
        auto animationManager = ServiceLocator::Get<AnimationManager>();
        auto materialManager = ServiceLocator::Get<MaterialManager>();
        auto audioManager = ServiceLocator::Get<AudioManager>();
        auto videoManager = ServiceLocator::Get<VideoManager>();

        json config = json::object();
        std::string path = PathUtils::GetAbsolutePathString("Engine/Scene/Source/Procedural/test_config.json");
        std::ifstream configFile(path);

        if (configFile.is_open())
        {
            try {
                configFile >> config;
                Syn::Info("Test Scene configuration loaded successfully!");
            }
            catch (const json::parse_error& e) {
                Syn::Error("JSON parsing error: {}. Using default settings.", e.what());
                config = json::object();
            }
        }
        else
        {
            Syn::Warning("test_config.json not found, using default settings.");
        }

        bool useSeed = config.value("/random/use_seed"_json_pointer, false);
        uint32_t seed = useSeed ? config.value("/random/seed"_json_pointer, 42u) : std::random_device{}();
        Syn::Info("Test Scene random: {} (seed {})", useSeed ? "seeded" : "random", seed);

        std::mt19937 rng(seed);
        auto RandFloat = [&](float minValue, float maxValue) -> float {
            if (maxValue <= minValue) return minValue;
            return std::uniform_real_distribution<float>(minValue, maxValue)(rng);
            };
        auto RandIndex = [&](size_t size) -> size_t {
            return std::uniform_int_distribution<size_t>(0, size - 1)(rng);
            };

        {
            uint32_t entityEstimate = 512;
            for (const char* section : { "sponza", "bistro_exterior", "bistro_interior", "usd_city", "damaged_helmet", "dragon", "tree", "characters", "custom_shape" })
            {
                const json cfg = config.value(section, json::object());
                if (cfg.value("enabled", false))
                    entityEstimate += std::max(0, cfg.value("count", 1));
            }
            {
                const json cfg = config.value("new_sponza", json::object());
                if (cfg.value("enabled", false))
                    entityEstimate += std::max(0, cfg.value("count", 1)) * 4;
            }

            entityEstimate += std::max(0, config.value("/static_geometry/count"_json_pointer, 0));
            entityEstimate += std::max(0, config.value("/physics/boxes"_json_pointer, 0));
            entityEstimate += std::max(0, config.value("/physics/spheres"_json_pointer, 0));
            entityEstimate += std::max(0, config.value("/physics/capsules"_json_pointer, 0));
            entityEstimate += std::max(0, config.value("/lights/directional/count"_json_pointer, 1));
            entityEstimate += std::max(0, config.value("/lights/point/count"_json_pointer, 0));
            entityEstimate += std::max(0, config.value("/lights/spot/count"_json_pointer, 0));

            std::vector<uint32_t> levelEstimates = { 512, entityEstimate };
            hm->ReserveLevels(levelEstimates);
        }

        { // Environment Map
            std::string envMap = config.value("/environment/environment_map"_json_pointer, "Assets/Engine/Environment/MainScene.hdr");
            if (!envMap.empty())
            {
                auto envId = ServiceLocator::Get<EnvironmentManager>()->LoadEnvironmentSync(PathUtils::GetAbsolutePathString(envMap));
                scene.GetSettings()->environment.activeEnvironmentId = envId;
            }
        }

        auto CreateRoot = [&](const std::string& name) -> EntityID {
            EntityID root = scene.CreateEntity();
            registry.AddComponent<TagComponent>(root);
            registry.GetComponent<TagComponent>(root).name = name;
            registry.GetComponent<TagComponent>(root).tag = "Root";
            registry.AddComponent<TransformComponent>(root);
            registry.GetPool<TransformComponent>()->SetCategory(root, StorageCategory::Static);
            registry.GetPool<TagComponent>()->SetCategory(root, StorageCategory::Static);
            return root;
            };

        EntityID rootCameras = CreateRoot("Cameras");
        EntityID rootEnvironment = CreateRoot("Environment");
        EntityID rootCharacters = CreateRoot("Characters");
        EntityID rootStaticGeo = CreateRoot("Static Geometry");
        EntityID rootPhysics = CreateRoot("Physics Objects");
        EntityID rootLights = CreateRoot("Lights");
        EntityID rootAudios = CreateRoot("Audios");

        { // Background Music
            const json audioCfg = config.value("background_audio", json::object());
            bool enabled = audioCfg.value("enabled", false);
            std::string audioPath = audioCfg.value("path", std::string());
            float volume = audioCfg.value("volume", 0.1f);
            bool loop = audioCfg.value("loop", true);

            if (enabled && !audioPath.empty())
            {
                EntityID bgAudio = scene.CreateEntity();
                registry.AddComponent<TagComponent>(bgAudio);
                registry.GetComponent<TagComponent>(bgAudio).name = "Background_Music";
                registry.GetComponent<TagComponent>(bgAudio).tag = "Audio";
                registry.AddComponent<TransformComponent>(bgAudio);
                registry.AddComponent<AudioSourceComponent>(bgAudio);

                auto& bgSource = registry.GetComponent<AudioSourceComponent>(bgAudio);
                bgSource.soundIndex = audioManager->LoadAudioSync(PathUtils::GetAbsolutePathString(audioPath));
                bgSource.isSpatialized = false;
                bgSource.loop = loop;
                bgSource.play = true;
                bgSource.volume = volume;

                registry.GetPool<TransformComponent>()->SetCategory(bgAudio, StorageCategory::Static);
                registry.GetPool<AudioSourceComponent>()->SetCategory(bgAudio, StorageCategory::Static);
                registry.GetPool<TagComponent>()->SetCategory(bgAudio, StorageCategory::Static);

                hm->AttachChild(rootAudios, bgAudio);
            }
        }


        { // Video Screen (Local)
            const json cfg = config.value("video_local", json::object());
            bool enabled = cfg.value("enabled", false);
            std::string source = cfg.value("source", std::string("Assets/Engine/Video/budapest.mp4"));

            if (enabled && !source.empty())
            {
                uint32_t videoId = videoManager->LoadVideoAsync(PathUtils::GetAbsolutePathString(source));

                EntityID tvEntity = scene.CreateEntity();
                registry.AddComponent<TagComponent>(tvEntity);
                registry.GetComponent<TagComponent>(tvEntity).name = "Cinema_Screen_Local";
                registry.GetComponent<TagComponent>(tvEntity).tag = "Model";
                registry.AddComponent<TransformComponent>(tvEntity);
                registry.AddComponent<ModelComponent>(tvEntity);
                registry.AddComponent<MaterialOverrideComponent>(tvEntity);
                registry.AddComponent<PipelineOverrideComponent>(tvEntity);

                auto& tvTransform = registry.GetComponent<TransformComponent>(tvEntity);
                tvTransform.translation = glm::vec3(15.0f, 25.0f, -18.0f);
                tvTransform.rotation = glm::vec3(-90.0f, 105.0f, 0.0f);
                tvTransform.scale = glm::vec3(32.0f, 1.0f, 18.0f);
                registry.GetComponent<ModelComponent>(tvEntity).modelIndex = modelManager->GetResourceIndex(MeshSourceNames::Quad);

                Material tvMaterial{};
                tvMaterial.color = glm::vec4(1.0f);
                tvMaterial.emissiveColor = glm::vec3(1.0f);
                tvMaterial.emissiveIntensity = 0.0f;
                tvMaterial.videoTexture = videoId;

                uint32_t tvMatId = materialManager->LoadMaterialDirect("VideoScreenMat_Cinema_Screen_Local", tvMaterial);
                registry.GetComponent<MaterialOverrideComponent>(tvEntity).materials.push_back(tvMatId);

                registry.GetPool<TransformComponent>()->SetCategory(tvEntity, StorageCategory::Static);
                registry.GetPool<ModelComponent>()->SetCategory(tvEntity, StorageCategory::Static);
                registry.GetPool<MaterialOverrideComponent>()->SetCategory(tvEntity, StorageCategory::Static);
                registry.GetPool<PipelineOverrideComponent>()->SetCategory(tvEntity, StorageCategory::Static);
                registry.GetPool<TagComponent>()->SetCategory(tvEntity, StorageCategory::Static);

                hm->AttachChild(rootEnvironment, tvEntity);
            }
        }

        { // Video Screen (Network)
            const json cfg = config.value("video_network", json::object());
            bool enabled = cfg.value("enabled", false);
            std::string source = cfg.value("source", std::string("https://github.com/TamasPetii/SynapseEngine/releases/download/v1.0.0/network_test_video.mp4"));

            if (enabled && !source.empty())
            {
                uint32_t videoId = videoManager->LoadVideoFromNetworkAsync(source);

                EntityID tvEntity = scene.CreateEntity();
                registry.AddComponent<TagComponent>(tvEntity);
                registry.GetComponent<TagComponent>(tvEntity).name = "Cinema_Screen_Network";
                registry.GetComponent<TagComponent>(tvEntity).tag = "Model";
                registry.AddComponent<TransformComponent>(tvEntity);
                registry.AddComponent<ModelComponent>(tvEntity);
                registry.AddComponent<MaterialOverrideComponent>(tvEntity);
                registry.AddComponent<PipelineOverrideComponent>(tvEntity);

                auto& tvTransform = registry.GetComponent<TransformComponent>(tvEntity);
                tvTransform.translation = glm::vec3(15.0f, 25.0f, 18.0f);
                tvTransform.rotation = glm::vec3(-90.0f, 75.0f, 0.0f);
                tvTransform.scale = glm::vec3(32.0f, 1.0f, 18.0f);
                registry.GetComponent<ModelComponent>(tvEntity).modelIndex = modelManager->GetResourceIndex(MeshSourceNames::Quad);

                Material tvMaterial{};
                tvMaterial.color = glm::vec4(1.0f);
                tvMaterial.emissiveColor = glm::vec3(1.0f);
                tvMaterial.emissiveIntensity = 0.0f;
                tvMaterial.videoTexture = videoId;

                uint32_t tvMatId = materialManager->LoadMaterialDirect("VideoScreenMat_Cinema_Screen_Network", tvMaterial);
                registry.GetComponent<MaterialOverrideComponent>(tvEntity).materials.push_back(tvMatId);

                registry.GetPool<TransformComponent>()->SetCategory(tvEntity, StorageCategory::Static);
                registry.GetPool<ModelComponent>()->SetCategory(tvEntity, StorageCategory::Static);
                registry.GetPool<MaterialOverrideComponent>()->SetCategory(tvEntity, StorageCategory::Static);
                registry.GetPool<PipelineOverrideComponent>()->SetCategory(tvEntity, StorageCategory::Static);
                registry.GetPool<TagComponent>()->SetCategory(tvEntity, StorageCategory::Static);

                hm->AttachChild(rootEnvironment, tvEntity);
            }
        }

        { // Cameras (Main & Debug)
            sceneCam = scene.CreateEntity();
            registry.AddComponent<TagComponent>(sceneCam);
            registry.GetComponent<TagComponent>(sceneCam).name = "Main Camera";
            registry.GetComponent<TagComponent>(sceneCam).tag = "Camera";
            registry.AddComponent<CameraComponent>(sceneCam);
            registry.AddComponent<TransformComponent>(sceneCam);
            registry.AddComponent<AudioListenerComponent>(sceneCam);
            registry.GetPool<CameraComponent>()->SetCategory(sceneCam, StorageCategory::Stream);
            registry.GetPool<TransformComponent>()->SetCategory(sceneCam, StorageCategory::Stream);
            registry.GetPool<TagComponent>()->SetCategory(sceneCam, StorageCategory::Static);
            registry.GetPool<AudioListenerComponent>()->SetCategory(sceneCam, StorageCategory::Stream);
            hm->AttachChild(rootCameras, sceneCam);

            debugCam = scene.CreateEntity();
            registry.AddComponent<TagComponent>(debugCam);
            registry.GetComponent<TagComponent>(debugCam).name = "Debug Camera";
            registry.GetComponent<TagComponent>(debugCam).tag = "Camera";
            registry.AddComponent<CameraComponent>(debugCam);
            registry.AddComponent<TransformComponent>(debugCam);
            registry.GetPool<CameraComponent>()->SetCategory(debugCam, StorageCategory::Stream);
            registry.GetPool<TransformComponent>()->SetCategory(debugCam, StorageCategory::Stream);
            registry.GetPool<TagComponent>()->SetCategory(debugCam, StorageCategory::Static);
            hm->AttachChild(rootCameras, debugCam);
        }

        bool useUniqueMaterials = config.value("/materials/use_unique_materials"_json_pointer, false);
        int sharedMatCount = config.value("/materials/shared_material_count"_json_pointer, 25);
        bool randomTransparency = config.value("/materials/random_transparency"_json_pointer, true);
        float emissiveChance = config.value("/materials/emissive_chance"_json_pointer, 0.12f);
        float minEmissiveIntensity = config.value("/materials/min_emissive_intensity"_json_pointer, 8.0f);
        float maxEmissiveIntensity = config.value("/materials/max_emissive_intensity"_json_pointer, 18.0f);

        auto ApplyEmissive = [&](MaterialInfo& matInfo, float r, float g, float b) {
            if (RandFloat(0.0f, 1.0f) < emissiveChance) {
                float maxCh = std::max({ r, g, b, 0.001f });
                matInfo.emissiveFactor = glm::vec3(r, g, b) / maxCh; // Vivid full-brightness neon hue
                matInfo.emissiveIntensity = RandFloat(minEmissiveIntensity, maxEmissiveIntensity);
            } else {
                matInfo.emissiveFactor = glm::vec3(0.0f);
                matInfo.emissiveIntensity = 0.0f;
            }
        };

        std::vector<uint32_t> sharedMaterialIds;
        if (!useUniqueMaterials) {
            for (int j = 0; j < sharedMatCount; j++) {
                float r = RandFloat(0.0f, 1.0f);
                float g = RandFloat(0.0f, 1.0f);
                float b = RandFloat(0.0f, 1.0f);

                MaterialInfo matInfo{};
                matInfo.color = glm::vec4(r, g, b, RandFloat(0.1f, 1.0f));
                matInfo.doubleSided = RandIndex(2) == 1;
                matInfo.isTransparent = randomTransparency && RandIndex(2) == 1;
                ApplyEmissive(matInfo, r, g, b);
                matInfo.metallicFactor = RandFloat(0.0f, 1.0f);
                matInfo.roughnessFactor = RandFloat(0.0f, 1.0f);
                matInfo.aoStrength = RandFloat(0.0f, 1.0f);

                sharedMaterialIds.push_back(materialManager->LoadMaterialSync("SharedMat_" + std::to_string(j), matInfo));
            }
        }

        uint32_t uniqueMaterialCounter = 0;
        auto ApplyMaterial = [&](EntityID e) {
            auto& overrideComp = registry.GetComponent<MaterialOverrideComponent>(e);
            if (useUniqueMaterials) {
                float r = RandFloat(0.0f, 1.0f);
                float g = RandFloat(0.0f, 1.0f);
                float b = RandFloat(0.0f, 1.0f);
                MaterialInfo matInfo{};
                matInfo.color = glm::vec4(r, g, b, 1.0f);
                ApplyEmissive(matInfo, r, g, b);
                matInfo.metallicFactor = RandFloat(0.0f, 1.0f);
                matInfo.roughnessFactor = RandFloat(0.0f, 1.0f);
                overrideComp.materials.push_back(materialManager->LoadMaterialSync("UniqueMat_" + std::to_string(uniqueMaterialCounter++), matInfo));
            }
            else if (!sharedMaterialIds.empty()) {
                overrideComp.materials.push_back(sharedMaterialIds[RandIndex(sharedMaterialIds.size())]);
            }
            };

        { // Sponza
            const json cfg = config.value("sponza", json::object());
            bool enabled = cfg.value("enabled", false);
            std::string modelPath = cfg.value("path", std::string("../External/glTF-Sample-Assets/Models/Sponza/glTF/Sponza.gltf"));
            int count = cfg.value("count", 1);
            float scale = cfg.value("scale", 25.0f);
            bool firstAtOrigin = cfg.value("first_at_origin", true);
            float spread = cfg.value("spread", 0.0f);
            float minHeight = cfg.value("min_height", 0.0f);
            float maxHeight = cfg.value("max_height", 0.0f);
            bool randomRotation = cfg.value("random_rotation", false);

            if (enabled && !modelPath.empty() && count > 0)
            {
                uint32_t modelId = modelManager->LoadModelAsync(PathUtils::GetAbsolutePathString(modelPath));

                for (int i = 0; i < count; i++)
                {
                    EntityID e = scene.CreateEntity();
                    registry.AddComponent<TagComponent>(e);
                    registry.GetComponent<TagComponent>(e).name = count == 1 ? std::string("Classic_Sponza") : "Classic_Sponza_" + std::to_string(i);
                    registry.GetComponent<TagComponent>(e).tag = "Model";
                    registry.AddComponent<TransformComponent>(e);
                    registry.AddComponent<ModelComponent>(e);
                    registry.AddComponent<MaterialOverrideComponent>(e);
                    registry.AddComponent<PipelineOverrideComponent>(e);
                    registry.AddComponent<MeshColliderComponent>(e);
                    registry.AddComponent<RigidBodyComponent>(e);

                    auto& transform = registry.GetComponent<TransformComponent>(e);
                    if (i > 0 || !firstAtOrigin) {
                        transform.translation = glm::vec3(RandFloat(-spread * 0.5f, spread * 0.5f), RandFloat(minHeight, maxHeight), RandFloat(-spread * 0.5f, spread * 0.5f));
                        if (randomRotation)
                            transform.rotation = glm::vec3(RandFloat(0.0f, 360.0f), RandFloat(0.0f, 360.0f), RandFloat(0.0f, 360.0f));
                    }
                    transform.scale = glm::vec3(scale);

                    registry.GetComponent<ModelComponent>(e).modelIndex = modelId;
                    registry.GetComponent<RigidBodyComponent>(e).motionType = PhysicsMotionType::Static;

                    registry.GetPool<TransformComponent>()->SetCategory(e, StorageCategory::Static);
                    registry.GetPool<ModelComponent>()->SetCategory(e, StorageCategory::Static);
                    registry.GetPool<MaterialOverrideComponent>()->SetCategory(e, StorageCategory::Static);
                    registry.GetPool<PipelineOverrideComponent>()->SetCategory(e, StorageCategory::Static);
                    registry.GetPool<TagComponent>()->SetCategory(e, StorageCategory::Static);
                    registry.GetPool<RigidBodyComponent>()->SetCategory(e, StorageCategory::Stream);
                    registry.GetPool<MeshColliderComponent>()->SetCategory(e, StorageCategory::Stream);

                    hm->AttachChild(rootEnvironment, e);
                }
            }
        }

        { // New Sponza
            const json cfg = config.value("new_sponza", json::object());
            bool enabled = cfg.value("enabled", false);
            int count = cfg.value("count", 1);
            float scale = cfg.value("scale", 1.0f);
            bool firstAtOrigin = cfg.value("first_at_origin", true);
            float spread = cfg.value("spread", 0.0f);
            float minHeight = cfg.value("min_height", 0.0f);
            float maxHeight = cfg.value("max_height", 0.0f);
            bool randomRotation = cfg.value("random_rotation", false);

            if (enabled && count > 0)
            {
                struct NewSponzaPart {
                    const char* name;
                    std::string path;
                };

                const NewSponzaPart partConfigs[] = {
                    { "Main",     cfg.value("main_path", std::string()) },
                    { "Curtains", cfg.value("curtains_path", std::string()) },
                    { "Flowers",  cfg.value("flowers_path", std::string()) },
                    { "Tree",     cfg.value("tree_path", std::string()) }
                };

                struct LoadedPart {
                    const char* name;
                    uint32_t modelId;
                };

                std::vector<LoadedPart> loadedParts;
                for (const auto& part : partConfigs)
                {
                    if (!part.path.empty())
                    {
                        loadedParts.push_back({ part.name, modelManager->LoadModelAsync(PathUtils::GetAbsolutePathString(part.path)) });
                    }
                }

                for (int i = 0; i < count; i++)
                {
                    glm::vec3 translation(0.0f);
                    glm::vec3 rotation(0.0f);
                    if (i > 0 || !firstAtOrigin) {
                        translation = glm::vec3(RandFloat(-spread * 0.5f, spread * 0.5f), RandFloat(minHeight, maxHeight), RandFloat(-spread * 0.5f, spread * 0.5f));
                        if (randomRotation)
                            rotation = glm::vec3(RandFloat(0.0f, 360.0f), RandFloat(0.0f, 360.0f), RandFloat(0.0f, 360.0f));
                    }

                    for (const auto& part : loadedParts)
                    {
                        EntityID e = scene.CreateEntity();
                        registry.AddComponent<TagComponent>(e);
                        registry.GetComponent<TagComponent>(e).name = count == 1
                            ? std::string("New_Sponza_") + part.name
                            : std::string("New_Sponza_") + part.name + "_" + std::to_string(i);
                        registry.GetComponent<TagComponent>(e).tag = "Model";
                        registry.AddComponent<TransformComponent>(e);
                        registry.AddComponent<ModelComponent>(e);
                        registry.AddComponent<MaterialOverrideComponent>(e);
                        registry.AddComponent<PipelineOverrideComponent>(e);

                        auto& transform = registry.GetComponent<TransformComponent>(e);
                        transform.translation = translation;
                        transform.rotation = rotation;
                        transform.scale = glm::vec3(scale);

                        registry.GetComponent<ModelComponent>(e).modelIndex = part.modelId;

                        registry.GetPool<TransformComponent>()->SetCategory(e, StorageCategory::Static);
                        registry.GetPool<ModelComponent>()->SetCategory(e, StorageCategory::Static);
                        registry.GetPool<MaterialOverrideComponent>()->SetCategory(e, StorageCategory::Static);
                        registry.GetPool<PipelineOverrideComponent>()->SetCategory(e, StorageCategory::Static);
                        registry.GetPool<TagComponent>()->SetCategory(e, StorageCategory::Static);

                        hm->AttachChild(rootEnvironment, e);
                    }
                }
            }
        }

        { // Bistro Exterior
            const json cfg = config.value("bistro_exterior", json::object());
            bool enabled = cfg.value("enabled", false);
            std::string modelPath = cfg.value("path", std::string());
            int count = cfg.value("count", 1);
            float scale = cfg.value("scale", 5.0f);
            bool firstAtOrigin = cfg.value("first_at_origin", true);
            float spread = cfg.value("spread", 0.0f);
            float minHeight = cfg.value("min_height", 0.0f);
            float maxHeight = cfg.value("max_height", 0.0f);
            bool randomRotation = cfg.value("random_rotation", false);

            if (enabled && !modelPath.empty() && count > 0)
            {
                uint32_t modelId = modelManager->LoadModelAsync(PathUtils::GetAbsolutePathString(modelPath));

                for (int i = 0; i < count; i++)
                {
                    EntityID e = scene.CreateEntity();
                    registry.AddComponent<TagComponent>(e);
                    registry.GetComponent<TagComponent>(e).name = count == 1 ? std::string("Bistro_Exterior") : "Bistro_Exterior_" + std::to_string(i);
                    registry.GetComponent<TagComponent>(e).tag = "Model";
                    registry.AddComponent<TransformComponent>(e);
                    registry.AddComponent<ModelComponent>(e);
                    registry.AddComponent<MaterialOverrideComponent>(e);
                    registry.AddComponent<PipelineOverrideComponent>(e);
                    registry.AddComponent<MeshColliderComponent>(e);
                    registry.AddComponent<RigidBodyComponent>(e);

                    auto& transform = registry.GetComponent<TransformComponent>(e);
                    if (i > 0 || !firstAtOrigin) {
                        transform.translation = glm::vec3(RandFloat(-spread * 0.5f, spread * 0.5f), RandFloat(minHeight, maxHeight), RandFloat(-spread * 0.5f, spread * 0.5f));
                        if (randomRotation)
                            transform.rotation = glm::vec3(RandFloat(0.0f, 360.0f), RandFloat(0.0f, 360.0f), RandFloat(0.0f, 360.0f));
                    }
                    transform.scale = glm::vec3(scale);

                    registry.GetComponent<ModelComponent>(e).modelIndex = modelId;
                    registry.GetComponent<RigidBodyComponent>(e).motionType = PhysicsMotionType::Static;

                    registry.GetPool<TransformComponent>()->SetCategory(e, StorageCategory::Static);
                    registry.GetPool<ModelComponent>()->SetCategory(e, StorageCategory::Static);
                    registry.GetPool<MaterialOverrideComponent>()->SetCategory(e, StorageCategory::Static);
                    registry.GetPool<PipelineOverrideComponent>()->SetCategory(e, StorageCategory::Static);
                    registry.GetPool<TagComponent>()->SetCategory(e, StorageCategory::Static);
                    registry.GetPool<RigidBodyComponent>()->SetCategory(e, StorageCategory::Stream);
                    registry.GetPool<MeshColliderComponent>()->SetCategory(e, StorageCategory::Stream);

                    hm->AttachChild(rootEnvironment, e);
                }
            }
        }

        { // Bistro Interior
            const json cfg = config.value("bistro_interior", json::object());
            bool enabled = cfg.value("enabled", false);
            std::string modelPath = cfg.value("path", std::string());
            int count = cfg.value("count", 1);
            float scale = cfg.value("scale", 5.0f);
            bool firstAtOrigin = cfg.value("first_at_origin", true);
            float spread = cfg.value("spread", 0.0f);
            float minHeight = cfg.value("min_height", 0.0f);
            float maxHeight = cfg.value("max_height", 0.0f);
            bool randomRotation = cfg.value("random_rotation", false);

            if (enabled && !modelPath.empty() && count > 0)
            {
                uint32_t modelId = modelManager->LoadModelAsync(PathUtils::GetAbsolutePathString(modelPath));

                for (int i = 0; i < count; i++)
                {
                    EntityID e = scene.CreateEntity();
                    registry.AddComponent<TagComponent>(e);
                    registry.GetComponent<TagComponent>(e).name = count == 1 ? std::string("Bistro_Interior") : "Bistro_Interior_" + std::to_string(i);
                    registry.GetComponent<TagComponent>(e).tag = "Model";
                    registry.AddComponent<TransformComponent>(e);
                    registry.AddComponent<ModelComponent>(e);
                    registry.AddComponent<MaterialOverrideComponent>(e);
                    registry.AddComponent<PipelineOverrideComponent>(e);

                    auto& transform = registry.GetComponent<TransformComponent>(e);
                    if (i > 0 || !firstAtOrigin) {
                        transform.translation = glm::vec3(RandFloat(-spread * 0.5f, spread * 0.5f), RandFloat(minHeight, maxHeight), RandFloat(-spread * 0.5f, spread * 0.5f));
                        if (randomRotation)
                            transform.rotation = glm::vec3(RandFloat(0.0f, 360.0f), RandFloat(0.0f, 360.0f), RandFloat(0.0f, 360.0f));
                    }
                    transform.scale = glm::vec3(scale);

                    registry.GetComponent<ModelComponent>(e).modelIndex = modelId;

                    registry.GetPool<TransformComponent>()->SetCategory(e, StorageCategory::Static);
                    registry.GetPool<ModelComponent>()->SetCategory(e, StorageCategory::Static);
                    registry.GetPool<MaterialOverrideComponent>()->SetCategory(e, StorageCategory::Static);
                    registry.GetPool<PipelineOverrideComponent>()->SetCategory(e, StorageCategory::Static);
                    registry.GetPool<TagComponent>()->SetCategory(e, StorageCategory::Static);

                    hm->AttachChild(rootEnvironment, e);
                }
            }
        }

        { // USD City
            const json cfg = config.value("usd_city", json::object());
            bool enabled = cfg.value("enabled", false);
            std::string modelPath = cfg.value("path", std::string());
            int count = cfg.value("count", 1);
            float scale = cfg.value("scale", 1.0f);
            bool firstAtOrigin = cfg.value("first_at_origin", true);
            float spread = cfg.value("spread", 0.0f);
            float minHeight = cfg.value("min_height", 0.0f);
            float maxHeight = cfg.value("max_height", 0.0f);
            bool randomRotation = cfg.value("random_rotation", false);

            if (enabled && !modelPath.empty() && count > 0)
            {
                uint32_t modelId = modelManager->LoadModelAsync(PathUtils::GetAbsolutePathString(modelPath));

                for (int i = 0; i < count; i++)
                {
                    EntityID e = scene.CreateEntity();
                    registry.AddComponent<TagComponent>(e);
                    registry.GetComponent<TagComponent>(e).name = count == 1 ? std::string("USD_City_Demo") : "USD_City_Demo_" + std::to_string(i);
                    registry.GetComponent<TagComponent>(e).tag = "Model";
                    registry.AddComponent<TransformComponent>(e);
                    registry.AddComponent<ModelComponent>(e);
                    registry.AddComponent<MaterialOverrideComponent>(e);
                    registry.AddComponent<PipelineOverrideComponent>(e);

                    auto& transform = registry.GetComponent<TransformComponent>(e);
                    if (i > 0 || !firstAtOrigin) {
                        transform.translation = glm::vec3(RandFloat(-spread * 0.5f, spread * 0.5f), RandFloat(minHeight, maxHeight), RandFloat(-spread * 0.5f, spread * 0.5f));
                        if (randomRotation)
                            transform.rotation = glm::vec3(RandFloat(0.0f, 360.0f), RandFloat(0.0f, 360.0f), RandFloat(0.0f, 360.0f));
                    }
                    transform.scale = glm::vec3(scale);

                    registry.GetComponent<ModelComponent>(e).modelIndex = modelId;

                    registry.GetPool<TransformComponent>()->SetCategory(e, StorageCategory::Static);
                    registry.GetPool<ModelComponent>()->SetCategory(e, StorageCategory::Static);
                    registry.GetPool<MaterialOverrideComponent>()->SetCategory(e, StorageCategory::Static);
                    registry.GetPool<PipelineOverrideComponent>()->SetCategory(e, StorageCategory::Static);
                    registry.GetPool<TagComponent>()->SetCategory(e, StorageCategory::Static);

                    hm->AttachChild(rootEnvironment, e);
                }
            }
        }

        { // Damaged Helmet
            const json cfg = config.value("damaged_helmet", json::object());
            bool enabled = cfg.value("enabled", false);
            std::string modelPath = cfg.value("path", std::string("../External/glTF-Sample-Assets/Models/DamagedHelmet/glTF/DamagedHelmet.gltf"));
            int count = cfg.value("count", 1);
            float scale = cfg.value("scale", 5.0f);
            bool firstAtOrigin = cfg.value("first_at_origin", true);
            float spread = cfg.value("spread", 0.0f);
            float minHeight = cfg.value("min_height", 0.0f);
            float maxHeight = cfg.value("max_height", 0.0f);
            bool randomRotation = cfg.value("random_rotation", false);

            if (enabled && !modelPath.empty() && count > 0)
            {
                uint32_t modelId = modelManager->LoadModelAsync(PathUtils::GetAbsolutePathString(modelPath));
                uint32_t soundId = audioManager->LoadAudioSync(PathUtils::GetAbsolutePathString("Assets/Engine/Audio/alien.wav"));

                for (int i = 0; i < count; i++)
                {
                    EntityID e = scene.CreateEntity();
                    registry.AddComponent<TagComponent>(e);
                    registry.GetComponent<TagComponent>(e).name = count == 1 ? std::string("Damaged_Helmet") : "Damaged_Helmet_" + std::to_string(i);
                    registry.GetComponent<TagComponent>(e).tag = "Model";
                    registry.AddComponent<TransformComponent>(e);
                    registry.AddComponent<ModelComponent>(e);
                    registry.AddComponent<MaterialOverrideComponent>(e);
                    registry.AddComponent<PipelineOverrideComponent>(e);

                    auto& transform = registry.GetComponent<TransformComponent>(e);
                    if (i > 0 || !firstAtOrigin) {
                        transform.translation = glm::vec3(RandFloat(-spread * 0.5f, spread * 0.5f), RandFloat(minHeight, maxHeight), RandFloat(-spread * 0.5f, spread * 0.5f));
                        if (randomRotation)
                            transform.rotation = glm::vec3(RandFloat(0.0f, 360.0f), RandFloat(0.0f, 360.0f), RandFloat(0.0f, 360.0f));
                    }
                    transform.scale = glm::vec3(scale);

                    if (i == 0)
                    {
                        registry.AddComponent<AudioSourceComponent>(e);
                        registry.GetComponent<ModelComponent>(e).modelIndex = modelId;
                        auto& audio = registry.GetComponent<AudioSourceComponent>(e);
                        audio.soundIndex = soundId;
                        audio.isSpatialized = true;
                        audio.loop = true;
                        audio.play = true;
                        audio.volume = 0.3f;
                        audio.minDistance = 2.0f;
                        audio.maxDistance = 50.0f;
                        registry.GetPool<AudioSourceComponent>()->SetCategory(e, StorageCategory::Static);
                    }

                    registry.GetPool<TransformComponent>()->SetCategory(e, StorageCategory::Static);
                    registry.GetPool<ModelComponent>()->SetCategory(e, StorageCategory::Static);
                    registry.GetPool<MaterialOverrideComponent>()->SetCategory(e, StorageCategory::Static);
                    registry.GetPool<PipelineOverrideComponent>()->SetCategory(e, StorageCategory::Static);
                    registry.GetPool<TagComponent>()->SetCategory(e, StorageCategory::Static);

                    hm->AttachChild(rootEnvironment, e);
                }
            }
        }

        { // Dragon
            const json cfg = config.value("dragon", json::object());
            bool enabled = cfg.value("enabled", false);
            std::string modelPath = cfg.value("path", std::string());
            int count = cfg.value("count", 1000);
            float scale = cfg.value("scale", 1.0f);
            bool firstAtOrigin = cfg.value("first_at_origin", true);
            float spread = cfg.value("spread", 400.0f);
            float minHeight = cfg.value("min_height", 0.0f);
            float maxHeight = cfg.value("max_height", 100.0f);
            bool randomRotation = cfg.value("random_rotation", true);

            if (enabled && !modelPath.empty() && count > 0)
            {
                uint32_t modelId = modelManager->LoadModelAsync(PathUtils::GetAbsolutePathString(modelPath));

                for (int i = 0; i < count; i++)
                {
                    EntityID e = scene.CreateEntity();
                    registry.AddComponent<TagComponent>(e);
                    registry.GetComponent<TagComponent>(e).name = count == 1 ? std::string("Dragon") : "Dragon_" + std::to_string(i);
                    registry.GetComponent<TagComponent>(e).tag = "Model";
                    registry.AddComponent<TransformComponent>(e);
                    registry.AddComponent<ModelComponent>(e);
                    registry.AddComponent<MaterialOverrideComponent>(e);
                    registry.AddComponent<PipelineOverrideComponent>(e);

                    auto& transform = registry.GetComponent<TransformComponent>(e);
                    if (i > 0 || !firstAtOrigin) {
                        transform.translation = glm::vec3(RandFloat(-spread * 0.5f, spread * 0.5f), RandFloat(minHeight, maxHeight), RandFloat(-spread * 0.5f, spread * 0.5f));
                        if (randomRotation)
                            transform.rotation = glm::vec3(RandFloat(0.0f, 360.0f), RandFloat(0.0f, 360.0f), RandFloat(0.0f, 360.0f));
                    }
                    transform.scale = glm::vec3(scale);

                    registry.GetComponent<ModelComponent>(e).modelIndex = modelId;

                    registry.GetPool<TransformComponent>()->SetCategory(e, StorageCategory::Static);
                    registry.GetPool<ModelComponent>()->SetCategory(e, StorageCategory::Static);
                    registry.GetPool<MaterialOverrideComponent>()->SetCategory(e, StorageCategory::Static);
                    registry.GetPool<PipelineOverrideComponent>()->SetCategory(e, StorageCategory::Static);
                    registry.GetPool<TagComponent>()->SetCategory(e, StorageCategory::Static);

                    hm->AttachChild(rootEnvironment, e);
                }
            }
        }

        { // Trees
            const json cfg = config.value("tree", json::object());
            bool enabled = cfg.value("enabled", false);
            std::string modelPath = cfg.value("path", std::string());
            int count = cfg.value("count", 100);
            float scale = cfg.value("scale", 1.5f);
            bool firstAtOrigin = cfg.value("first_at_origin", false);
            float spread = cfg.value("spread", 400.0f);
            float minHeight = cfg.value("min_height", 0.0f);
            float maxHeight = cfg.value("max_height", 0.0f);
            bool randomRotation = cfg.value("random_rotation", false);

            if (enabled && !modelPath.empty() && count > 0)
            {
                uint32_t modelId = modelManager->LoadModelAsync(PathUtils::GetAbsolutePathString(modelPath));

                for (int i = 0; i < count; i++)
                {
                    EntityID e = scene.CreateEntity();
                    registry.AddComponent<TagComponent>(e);
                    registry.GetComponent<TagComponent>(e).name = count == 1 ? std::string("Tree") : "Tree_" + std::to_string(i);
                    registry.GetComponent<TagComponent>(e).tag = "Model";
                    registry.AddComponent<TransformComponent>(e);
                    registry.AddComponent<ModelComponent>(e);
                    registry.AddComponent<MaterialOverrideComponent>(e);
                    registry.AddComponent<PipelineOverrideComponent>(e);

                    auto& transform = registry.GetComponent<TransformComponent>(e);
                    if (i > 0 || !firstAtOrigin) {
                        transform.translation = glm::vec3(RandFloat(-spread * 0.5f, spread * 0.5f), RandFloat(minHeight, maxHeight), RandFloat(-spread * 0.5f, spread * 0.5f));
                        if (randomRotation)
                            transform.rotation = glm::vec3(RandFloat(0.0f, 360.0f), RandFloat(0.0f, 360.0f), RandFloat(0.0f, 360.0f));
                    }
                    transform.scale = glm::vec3(scale);

                    registry.GetComponent<ModelComponent>(e).modelIndex = modelId;
                    registry.GetComponent<PipelineOverrideComponent>(e).pipelines = { 1 };

                    registry.GetPool<TransformComponent>()->SetCategory(e, StorageCategory::Static);
                    registry.GetPool<ModelComponent>()->SetCategory(e, StorageCategory::Static);
                    registry.GetPool<MaterialOverrideComponent>()->SetCategory(e, StorageCategory::Static);
                    registry.GetPool<PipelineOverrideComponent>()->SetCategory(e, StorageCategory::Static);
                    registry.GetPool<TagComponent>()->SetCategory(e, StorageCategory::Static);

                    hm->AttachChild(rootEnvironment, e);
                }
            }
        }

        { // Animated Characters
            const json cfg = config.value("characters", json::object());
            bool enabled = cfg.value("enabled", false);
            std::string modelPath = cfg.value("path", std::string("../External/glTF-Sample-Assets/Models/BrainStem/glTF/BrainStem.gltf"));
            int count = cfg.value("count", 100);
            float scale = cfg.value("scale", 5.0f);
            bool firstAtOrigin = cfg.value("first_at_origin", false);
            float spread = cfg.value("spread", 400.0f);
            float minHeight = cfg.value("min_height", 0.0f);
            float maxHeight = cfg.value("max_height", 0.0f);
            bool randomRotation = cfg.value("random_rotation", false);

            if (enabled && !modelPath.empty() && count > 0)
            {
                uint32_t modelId = modelManager->LoadModelAsync(PathUtils::GetAbsolutePathString(modelPath));
                uint32_t animationId = animationManager->LoadAnimationAsync(PathUtils::GetAbsolutePathString(modelPath), modelId);

                for (int i = 0; i < count; i++)
                {
                    EntityID e = scene.CreateEntity();
                    registry.AddComponent<TagComponent>(e);
                    registry.GetComponent<TagComponent>(e).name = count == 1 ? std::string("Mutant") : "Mutant_" + std::to_string(i);
                    registry.GetComponent<TagComponent>(e).tag = "Character";
                    registry.AddComponent<TransformComponent>(e);
                    registry.AddComponent<ModelComponent>(e);
                    registry.AddComponent<MaterialOverrideComponent>(e);
                    registry.AddComponent<PipelineOverrideComponent>(e);
                    registry.AddComponent<AnimationComponent>(e);

                    auto& transform = registry.GetComponent<TransformComponent>(e);
                    if (i > 0 || !firstAtOrigin) {
                        transform.translation = glm::vec3(RandFloat(-spread * 0.5f, spread * 0.5f), RandFloat(minHeight, maxHeight), RandFloat(-spread * 0.5f, spread * 0.5f));
                        if (randomRotation)
                            transform.rotation = glm::vec3(RandFloat(0.0f, 360.0f), RandFloat(0.0f, 360.0f), RandFloat(0.0f, 360.0f));
                    }
                    transform.scale = glm::vec3(scale);

                    registry.GetComponent<ModelComponent>(e).modelIndex = modelId;
                    auto& animComp = registry.GetComponent<AnimationComponent>(e);
                    animComp.animationIndex = animationId;
                    animComp.speed = RandFloat(0.5f, 2.0f);

                    registry.GetPool<TransformComponent>()->SetCategory(e, StorageCategory::Static);
                    registry.GetPool<ModelComponent>()->SetCategory(e, StorageCategory::Static);
                    registry.GetPool<MaterialOverrideComponent>()->SetCategory(e, StorageCategory::Static);
                    registry.GetPool<PipelineOverrideComponent>()->SetCategory(e, StorageCategory::Static);
                    registry.GetPool<TagComponent>()->SetCategory(e, StorageCategory::Static);
                    registry.GetPool<AnimationComponent>()->SetCategory(e, StorageCategory::Stream);

                    hm->AttachChild(rootCharacters, e);
                }
            }
        }

        { // Custom Shapes
            const json cfg = config.value("custom_shape", json::object());
            bool enabled = cfg.value("enabled", false);
            std::string shapeName = cfg.value("shape", std::string("Cube"));
            int count = cfg.value("count", 1000);
            float scale = cfg.value("scale", 1.0f);
            bool firstAtOrigin = cfg.value("first_at_origin", false);
            float spread = cfg.value("spread", 800.0f);
            float minHeight = cfg.value("min_height", 5.0f);
            float maxHeight = cfg.value("max_height", 105.0f);
            bool randomRotation = cfg.value("random_rotation", true);

            if (enabled && !shapeName.empty() && count > 0)
            {
                uint32_t modelId = modelManager->GetResourceIndex(shapeName);
                MaterialInfo whiteMatInfo{};
                whiteMatInfo.color = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f);
                whiteMatInfo.roughnessFactor = 0.8f;
                whiteMatInfo.metallicFactor = 0.1f;
                uint32_t whiteMatId = materialManager->LoadMaterialSync("DefaultWhiteMat_" + shapeName, whiteMatInfo);

                for (int i = 0; i < count; i++)
                {
                    EntityID e = scene.CreateEntity();
                    registry.AddComponent<TagComponent>(e);
                    registry.GetComponent<TagComponent>(e).name = count == 1 ? std::string("CustomShape") : "CustomShape_" + std::to_string(i);
                    registry.GetComponent<TagComponent>(e).tag = "Shape";
                    registry.AddComponent<TransformComponent>(e);
                    registry.AddComponent<ModelComponent>(e);
                    registry.AddComponent<MaterialOverrideComponent>(e);
                    registry.AddComponent<PipelineOverrideComponent>(e);

                    auto& transform = registry.GetComponent<TransformComponent>(e);
                    if (i > 0 || !firstAtOrigin) {
                        transform.translation = glm::vec3(RandFloat(-spread * 0.5f, spread * 0.5f), RandFloat(minHeight, maxHeight), RandFloat(-spread * 0.5f, spread * 0.5f));
                        if (randomRotation)
                            transform.rotation = glm::vec3(RandFloat(0.0f, 360.0f), RandFloat(0.0f, 360.0f), RandFloat(0.0f, 360.0f));
                    }
                    transform.scale = glm::vec3(scale);

                    registry.GetComponent<ModelComponent>(e).modelIndex = modelId;
                    registry.GetComponent<MaterialOverrideComponent>(e).materials.push_back(whiteMatId);
                    registry.GetComponent<PipelineOverrideComponent>(e).pipelines = { 1 };

                    registry.GetPool<TransformComponent>()->SetCategory(e, StorageCategory::Static);
                    registry.GetPool<ModelComponent>()->SetCategory(e, StorageCategory::Static);
                    registry.GetPool<MaterialOverrideComponent>()->SetCategory(e, StorageCategory::Static);
                    registry.GetPool<PipelineOverrideComponent>()->SetCategory(e, StorageCategory::Static);
                    registry.GetPool<TagComponent>()->SetCategory(e, StorageCategory::Static);

                    hm->AttachChild(rootStaticGeo, e);
                }
            }
        }

        { // Floor
            const json floorCfg = config.value("floor", json::object());
            bool enabled = floorCfg.value("enabled", false);
            glm::vec3 position = ReadVec3(floorCfg, "position", glm::vec3(0.0f, -1.0f, 0.0f));
            glm::vec3 scale = ReadVec3(floorCfg, "scale", glm::vec3(500.0f, 1.0f, 500.0f));
            glm::vec4 color = ReadColor(floorCfg, "color", glm::vec4(0.2f, 0.2f, 0.2f, 1.0f));

            if (enabled)
            {
                EntityID floorEntity = scene.CreateEntity();
                registry.AddComponent<TagComponent>(floorEntity);
                registry.GetComponent<TagComponent>(floorEntity).name = "Ground_Floor";
                registry.GetComponent<TagComponent>(floorEntity).tag = "Shape";
                registry.AddComponent<TransformComponent>(floorEntity);
                registry.AddComponent<ModelComponent>(floorEntity);
                registry.AddComponent<RigidBodyComponent>(floorEntity);
                registry.AddComponent<BoxColliderComponent>(floorEntity);
                registry.AddComponent<MaterialOverrideComponent>(floorEntity);
                registry.AddComponent<PipelineOverrideComponent>(floorEntity);

                auto& floorTransform = registry.GetComponent<TransformComponent>(floorEntity);
                floorTransform.translation = position;
                floorTransform.scale = scale;

                registry.GetComponent<ModelComponent>(floorEntity).modelIndex = modelManager->GetResourceIndex(MeshSourceNames::Cube);
                registry.GetComponent<RigidBodyComponent>(floorEntity).motionType = PhysicsMotionType::Static;

                registry.GetPool<TransformComponent>()->SetCategory(floorEntity, StorageCategory::Static);
                registry.GetPool<ModelComponent>()->SetCategory(floorEntity, StorageCategory::Static);
                registry.GetPool<RigidBodyComponent>()->SetCategory(floorEntity, StorageCategory::Static);
                registry.GetPool<BoxColliderComponent>()->SetCategory(floorEntity, StorageCategory::Static);
                registry.GetPool<MaterialOverrideComponent>()->SetCategory(floorEntity, StorageCategory::Static);
                registry.GetPool<PipelineOverrideComponent>()->SetCategory(floorEntity, StorageCategory::Static);
                registry.GetPool<TagComponent>()->SetCategory(floorEntity, StorageCategory::Static);

                MaterialInfo floorMatInfo{};
                floorMatInfo.color = color;
                uint32_t floorMatId = materialManager->LoadMaterialSync("FloorMat", floorMatInfo);
                registry.GetComponent<MaterialOverrideComponent>(floorEntity).materials.push_back(floorMatId);

                hm->AttachChild(rootEnvironment, floorEntity);
            }
        }

        { // Static Geometry
            const json staticCfg = config.value("static_geometry", json::object());
            int count = staticCfg.value("count", 0);
            float spread = staticCfg.value("spread", 800.0f);
            float minHeight = staticCfg.value("min_height", 5.0f);
            float maxHeight = staticCfg.value("max_height", 805.0f);
            bool randomRotation = staticCfg.value("random_rotation", true);
            int pipeline = staticCfg.value("pipeline", 1);
            bool randomPipeline = staticCfg.value("random_pipeline", false);

            std::vector<uint32_t> geoIds = {
                modelManager->GetResourceIndex(MeshSourceNames::Cube),
                modelManager->GetResourceIndex(MeshSourceNames::Sphere),
                modelManager->GetResourceIndex(MeshSourceNames::Quad),
                modelManager->GetResourceIndex(MeshSourceNames::ScreenQuad),
                modelManager->GetResourceIndex(MeshSourceNames::Cylinder),
                modelManager->GetResourceIndex(MeshSourceNames::Cone),
                modelManager->GetResourceIndex(MeshSourceNames::Capsule),
                modelManager->GetResourceIndex(MeshSourceNames::Hemisphere),
                modelManager->GetResourceIndex(MeshSourceNames::Pyramid),
                modelManager->GetResourceIndex(MeshSourceNames::Grid),
                modelManager->GetResourceIndex(MeshSourceNames::Torus)
            };

            for (int i = 0; i < count; i++) {
                EntityID e = scene.CreateEntity();
                registry.AddComponent<TagComponent>(e);
                registry.GetComponent<TagComponent>(e).name = "StaticGeo_" + std::to_string(i);
                registry.GetComponent<TagComponent>(e).tag = "Shape";
                registry.AddComponent<TransformComponent>(e);
                registry.AddComponent<ModelComponent>(e);
                registry.AddComponent<MaterialOverrideComponent>(e);
                registry.AddComponent<PipelineOverrideComponent>(e);

                auto& transform = registry.GetComponent<TransformComponent>(e);
                transform.translation = glm::vec3(RandFloat(-spread * 0.5f, spread * 0.5f), RandFloat(minHeight, maxHeight), RandFloat(-spread * 0.5f, spread * 0.5f));
                if (randomRotation)
                    transform.rotation = glm::vec3(RandFloat(0.0f, 360.0f), RandFloat(0.0f, 360.0f), RandFloat(0.0f, 360.0f));

                registry.GetComponent<ModelComponent>(e).modelIndex = geoIds[RandIndex(geoIds.size())];
                registry.GetComponent<PipelineOverrideComponent>(e).pipelines = { randomPipeline ? static_cast<uint32_t>(RandIndex(2)) : static_cast<uint32_t>(pipeline) };

                registry.GetPool<MaterialOverrideComponent>()->SetCategory(e, StorageCategory::Static);
                registry.GetPool<PipelineOverrideComponent>()->SetCategory(e, StorageCategory::Static);
                registry.GetPool<TagComponent>()->SetCategory(e, StorageCategory::Static);
                registry.GetPool<TransformComponent>()->SetCategory(e, StorageCategory::Static);
                registry.GetPool<ModelComponent>()->SetCategory(e, StorageCategory::Static);

                ApplyMaterial(e);
                hm->AttachChild(rootStaticGeo, e);
            }
        }

        const json physicsCfg = config.value("physics", json::object());
        float physicsSpread = physicsCfg.value("spread", 100.0f);
        float physicsMinHeight = physicsCfg.value("min_height", 5.0f);
        float physicsMaxHeight = physicsCfg.value("max_height", 205.0f);

        { // Physics Boxes
            int count = physicsCfg.value("boxes", 0);
            uint32_t cubeMeshId = modelManager->GetResourceIndex(MeshSourceNames::Cube);

            for (int i = 0; i < count; i++) {
                EntityID e = scene.CreateEntity();
                registry.AddComponent<TagComponent>(e);
                registry.GetComponent<TagComponent>(e).name = "PhysicsBox_" + std::to_string(i);
                registry.GetComponent<TagComponent>(e).tag = "Physics";
                registry.AddComponent<TransformComponent>(e);
                registry.AddComponent<ModelComponent>(e);
                registry.AddComponent<RigidBodyComponent>(e);
                registry.AddComponent<BoxColliderComponent>(e);
                registry.AddComponent<MaterialOverrideComponent>(e);
                registry.AddComponent<PipelineOverrideComponent>(e);

                registry.GetComponent<TransformComponent>(e).translation = glm::vec3(RandFloat(-physicsSpread * 0.5f, physicsSpread * 0.5f), RandFloat(physicsMinHeight, physicsMaxHeight), RandFloat(-physicsSpread * 0.5f, physicsSpread * 0.5f));
                registry.GetComponent<ModelComponent>(e).modelIndex = cubeMeshId;
                registry.GetComponent<RigidBodyComponent>(e).motionType = PhysicsMotionType::Dynamic;

                registry.GetPool<MaterialOverrideComponent>()->SetCategory(e, StorageCategory::Static);
                registry.GetPool<PipelineOverrideComponent>()->SetCategory(e, StorageCategory::Static);
                registry.GetPool<TagComponent>()->SetCategory(e, StorageCategory::Static);
                registry.GetPool<TransformComponent>()->SetCategory(e, StorageCategory::Stream);
                registry.GetPool<ModelComponent>()->SetCategory(e, StorageCategory::Static);
                registry.GetPool<RigidBodyComponent>()->SetCategory(e, StorageCategory::Static);
                registry.GetPool<BoxColliderComponent>()->SetCategory(e, StorageCategory::Static);

                ApplyMaterial(e);
                hm->AttachChild(rootPhysics, e);
            }
        }

        { // Physics Spheres
            int count = physicsCfg.value("spheres", 0);
            uint32_t sphereMeshId = modelManager->GetResourceIndex(MeshSourceNames::IcoSphere);

            for (int i = 0; i < count; i++) {
                EntityID e = scene.CreateEntity();
                registry.AddComponent<TagComponent>(e);
                registry.GetComponent<TagComponent>(e).name = "PhysicsSphere_" + std::to_string(i);
                registry.GetComponent<TagComponent>(e).tag = "Physics";
                registry.AddComponent<TransformComponent>(e);
                registry.AddComponent<ModelComponent>(e);
                registry.AddComponent<RigidBodyComponent>(e);
                registry.AddComponent<SphereColliderComponent>(e);
                registry.AddComponent<MaterialOverrideComponent>(e);
                registry.AddComponent<PipelineOverrideComponent>(e);

                registry.GetComponent<TransformComponent>(e).translation = glm::vec3(RandFloat(-physicsSpread * 0.5f, physicsSpread * 0.5f), RandFloat(physicsMinHeight, physicsMaxHeight), RandFloat(-physicsSpread * 0.5f, physicsSpread * 0.5f));
                registry.GetComponent<ModelComponent>(e).modelIndex = sphereMeshId;
                registry.GetComponent<RigidBodyComponent>(e).motionType = PhysicsMotionType::Dynamic;

                registry.GetPool<MaterialOverrideComponent>()->SetCategory(e, StorageCategory::Static);
                registry.GetPool<PipelineOverrideComponent>()->SetCategory(e, StorageCategory::Static);
                registry.GetPool<TagComponent>()->SetCategory(e, StorageCategory::Static);
                registry.GetPool<TransformComponent>()->SetCategory(e, StorageCategory::Stream);
                registry.GetPool<ModelComponent>()->SetCategory(e, StorageCategory::Static);
                registry.GetPool<RigidBodyComponent>()->SetCategory(e, StorageCategory::Static);
                registry.GetPool<SphereColliderComponent>()->SetCategory(e, StorageCategory::Static);

                ApplyMaterial(e);
                hm->AttachChild(rootPhysics, e);
            }
        }

        { // Physics Capsules
            int count = physicsCfg.value("capsules", 0);
            uint32_t capsuleMeshId = modelManager->GetResourceIndex(MeshSourceNames::Capsule);

            for (int i = 0; i < count; i++) {
                EntityID e = scene.CreateEntity();
                registry.AddComponent<TagComponent>(e);
                registry.GetComponent<TagComponent>(e).name = "PhysicsCapsule_" + std::to_string(i);
                registry.GetComponent<TagComponent>(e).tag = "Physics";
                registry.AddComponent<TransformComponent>(e);
                registry.AddComponent<ModelComponent>(e);
                registry.AddComponent<RigidBodyComponent>(e);
                registry.AddComponent<CapsuleColliderComponent>(e);
                registry.AddComponent<MaterialOverrideComponent>(e);
                registry.AddComponent<PipelineOverrideComponent>(e);

                registry.GetComponent<TransformComponent>(e).translation = glm::vec3(RandFloat(-physicsSpread * 0.5f, physicsSpread * 0.5f), RandFloat(physicsMinHeight, physicsMaxHeight), RandFloat(-physicsSpread * 0.5f, physicsSpread * 0.5f));
                registry.GetComponent<TransformComponent>(e).rotation = glm::vec3(RandFloat(0.0f, 360.0f), RandFloat(0.0f, 360.0f), RandFloat(0.0f, 360.0f));
                registry.GetComponent<ModelComponent>(e).modelIndex = capsuleMeshId;
                registry.GetComponent<RigidBodyComponent>(e).motionType = PhysicsMotionType::Dynamic;

                registry.GetPool<MaterialOverrideComponent>()->SetCategory(e, StorageCategory::Static);
                registry.GetPool<PipelineOverrideComponent>()->SetCategory(e, StorageCategory::Static);
                registry.GetPool<TagComponent>()->SetCategory(e, StorageCategory::Static);
                registry.GetPool<TransformComponent>()->SetCategory(e, StorageCategory::Stream);
                registry.GetPool<ModelComponent>()->SetCategory(e, StorageCategory::Static);
                registry.GetPool<RigidBodyComponent>()->SetCategory(e, StorageCategory::Static);
                registry.GetPool<CapsuleColliderComponent>()->SetCategory(e, StorageCategory::Static);

                ApplyMaterial(e);
                hm->AttachChild(rootPhysics, e);
            }
        }

        const json lightsCfg = config.value("lights", json::object());
        float lightSpread = lightsCfg.value("spread", 400.0f);
        float lightMinHeight = lightsCfg.value("min_height", 0.0f);
        float lightMaxHeight = lightsCfg.value("max_height", 100.0f);

        { // Directional Lights
            const json dirCfg = lightsCfg.value("directional", json::object());
            int count = dirCfg.value("count", 1);
            int shadowCount = dirCfg.value("shadow_count", 0);
            float strength = dirCfg.value("strength", 5.0f);
            glm::vec3 rotation = ReadVec3(dirCfg, "rotation", glm::vec3(92.0f, 320.0f, 215.0f));

            for (int i = 0; i < count; ++i) {
                EntityID e = scene.CreateEntity();
                registry.AddComponent<TagComponent>(e);
                registry.GetComponent<TagComponent>(e).name = "DirectionalLight_" + std::to_string(i);
                registry.GetComponent<TagComponent>(e).tag = "Light";
                registry.AddComponent<TransformComponent>(e);
                registry.AddComponent<DirectionLightComponent>(e);

                registry.GetComponent<TransformComponent>(e).rotation = rotation;
                auto& light = registry.GetComponent<DirectionLightComponent>(e);
                light.color = glm::vec3(1.0f, 0.95f, 0.85f) * 0.55f;
                light.strength = strength;
                light.useShadow = i < shadowCount;

                registry.GetPool<TransformComponent>()->SetCategory(e, StorageCategory::Stream);
                registry.GetPool<DirectionLightComponent>()->SetCategory(e, StorageCategory::Stream);
                registry.GetPool<TagComponent>()->SetCategory(e, StorageCategory::Static);
                registry.GetPool<DirectionLightComponent>()->SetBit<SHADOW_TOGGLE_BIT>(e);
                registry.GetPool<TransformComponent>()->SetBit<TRANSFORM_POS_CHANGED, TRANSFORM_ROT_CHANGED, TRANSFORM_SCALE_CHANGED>(e);

                hm->AttachChild(rootLights, e);
            }
        }

        { // Point Lights
            const json pointCfg = lightsCfg.value("point", json::object());
            int count = pointCfg.value("count", 0);
            int shadowCount = pointCfg.value("shadow_count", 0);
            float strength = pointCfg.value("strength", 5.0f);
            float minRadius = pointCfg.value("min_radius", 5.0f);
            float maxRadius = pointCfg.value("max_radius", 55.0f);

            for (int i = 0; i < count; i++) {
                EntityID e = scene.CreateEntity();
                registry.AddComponent<TagComponent>(e);
                registry.GetComponent<TagComponent>(e).name = "PointLight_" + std::to_string(i);
                registry.GetComponent<TagComponent>(e).tag = "Light";
                registry.AddComponent<TransformComponent>(e);
                registry.AddComponent<PointLightComponent>(e);

                auto& transform = registry.GetComponent<TransformComponent>(e);
                transform.translation = glm::vec3(RandFloat(-lightSpread * 0.5f, lightSpread * 0.5f), RandFloat(lightMinHeight, lightMaxHeight), RandFloat(-lightSpread * 0.5f, lightSpread * 0.5f));

                auto& light = registry.GetComponent<PointLightComponent>(e);
                light.position = transform.translation;
                light.color = glm::vec3(RandFloat(0.0f, 1.0f), RandFloat(0.0f, 1.0f), RandFloat(0.0f, 1.0f));
                light.radius = RandFloat(minRadius, maxRadius);
                light.strength = strength;
                light.useShadow = i < shadowCount;

                registry.GetPool<TransformComponent>()->SetCategory(e, StorageCategory::Static);
                registry.GetPool<PointLightComponent>()->SetCategory(e, StorageCategory::Static);
                registry.GetPool<TagComponent>()->SetCategory(e, StorageCategory::Static);
                registry.GetPool<PointLightComponent>()->SetBit<SHADOW_TOGGLE_BIT>(e);
                registry.GetPool<TransformComponent>()->SetBit<TRANSFORM_POS_CHANGED, TRANSFORM_ROT_CHANGED, TRANSFORM_SCALE_CHANGED>(e);

                hm->AttachChild(rootLights, e);
            }
        }

        { // Spot Lights
            const json spotCfg = lightsCfg.value("spot", json::object());
            int count = spotCfg.value("count", 0);
            int shadowCount = spotCfg.value("shadow_count", 0);
            float strength = spotCfg.value("strength", 5.0f);
            float minRange = spotCfg.value("min_range", 25.0f);
            float maxRange = spotCfg.value("max_range", 75.0f);

            for (int i = 0; i < count; i++) {
                EntityID e = scene.CreateEntity();
                registry.AddComponent<TagComponent>(e);
                registry.GetComponent<TagComponent>(e).name = "SpotLight_" + std::to_string(i);
                registry.GetComponent<TagComponent>(e).tag = "Light";
                registry.AddComponent<TransformComponent>(e);
                registry.AddComponent<SpotLightComponent>(e);

                auto& transform = registry.GetComponent<TransformComponent>(e);
                transform.translation = glm::vec3(RandFloat(-lightSpread * 0.5f, lightSpread * 0.5f), RandFloat(lightMinHeight, lightMaxHeight), RandFloat(-lightSpread * 0.5f, lightSpread * 0.5f));
                transform.rotation = glm::vec3(RandFloat(-90.0f, -45.0f), RandFloat(0.0f, 360.0f), 0.0f);

                auto& light = registry.GetComponent<SpotLightComponent>(e);
                light.position = transform.translation;
                light.color = glm::vec3(RandFloat(0.0f, 1.0f), RandFloat(0.0f, 1.0f), RandFloat(0.0f, 1.0f));
                light.range = RandFloat(minRange, maxRange);
                light.innerAngle = RandFloat(15.0f, 25.0f);
                light.outerAngle = light.innerAngle + RandFloat(10.0f, 25.0f);
                light.strength = strength;
                light.useShadow = i < shadowCount;

                registry.GetPool<TransformComponent>()->SetCategory(e, StorageCategory::Static);
                registry.GetPool<SpotLightComponent>()->SetCategory(e, StorageCategory::Static);
                registry.GetPool<TagComponent>()->SetCategory(e, StorageCategory::Static);
                registry.GetPool<SpotLightComponent>()->SetBit<SHADOW_TOGGLE_BIT>(e);
                registry.GetPool<TransformComponent>()->SetBit<TRANSFORM_POS_CHANGED, TRANSFORM_ROT_CHANGED, TRANSFORM_SCALE_CHANGED>(e);

                hm->AttachChild(rootLights, e);
            }
        }

        return true;
    }
}
