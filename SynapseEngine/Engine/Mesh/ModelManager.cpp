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

#include "ModelManager.h"
#include "Engine/ServiceLocator.h"
#include "Engine/Vk/Context.h"
#include "Engine/Vk/Core/Device.h"
#include "Engine/Vk/Rendering/GpuUploader.h"
#include "Engine/Vk/Buffer/BufferFactory.h"
#include "Engine/Logger/SynLog.h"
#include "Engine/Utils/WindowedBuffer.h"
#include "Engine/Vk/Buffer/Buffer.h"
#include "Engine/Material/MaterialNames.h"
#include "Engine/Render/ComputeGroupSize.h"
#include <cmath>
#include <limits>

namespace Syn {
    ModelManager::ModelManager(uint32_t framesInFlight,
        std::shared_ptr<StaticMeshBuilder> builder,
        std::unique_ptr<IGpuModelUploader> uploader,
        ModelManagerCallbacks callbacks
    )
        : AddressResourceManager<StaticMesh, GpuModelAddresses>(framesInFlight, 1024, 256, 512),
        _builder(builder),
        _uploader(std::move(uploader)),
        _callbacks(std::move(callbacks))
    {}

    uint32_t ModelManager::LoadModelAsync(const std::string& filePath) {
        return InternalLoadAsync(filePath, [this, filePath]() {
            return _builder->BuildFromFile(filePath);
            });
    }

    uint32_t ModelManager::LoadModelFromSourceAsync(const std::string& name, MeshSourceFactory factory) {
        return InternalLoadAsync(name, [this, factory]() {
            if (auto source = factory()) {
                return _builder->BuildFromSource(*source);
            }
            return std::shared_ptr<StaticMesh>(nullptr);
            });
    }

    uint32_t ModelManager::LoadModelFromStaticMeshAsync(const std::string& name, StaticMeshFactory factory) {
        return InternalLoadAsync(name, [factory]() {
            return factory();
            });
    }

    uint32_t ModelManager::LoadModelSync(const std::string& filePath) {
        return InternalLoadSync(filePath, [this, filePath]() {
            return _builder->BuildFromFile(filePath);
            });
    }

    uint32_t ModelManager::LoadModelFromSourceSync(const std::string& name, MeshSourceFactory factory) {
        return InternalLoadSync(name, [this, factory]() {
            if (auto source = factory()) {
                return _builder->BuildFromSource(*source);
            }
            return std::shared_ptr<StaticMesh>(nullptr);
            });
    }

    uint32_t ModelManager::LoadModelFromStaticMeshSync(const std::string& name, StaticMeshFactory factory) {
        return InternalLoadSync(name, [factory]() {
            return factory();
            });
    }

    void ModelManager::StartGpuUpload(EntryType& entry) {
        if (_callbacks.materialLoad && entry.resource && entry.resource->transientGpuData)
        {
            std::filesystem::path modelDir = std::filesystem::path(entry.path).parent_path();
            auto& transientGpu = *(entry.resource->transientGpuData);

            std::vector<uint32_t> loadedMaterialIds;
            loadedMaterialIds.reserve(transientGpu.materials.size());

            for (auto& matInfo : transientGpu.materials) 
            {
                matInfo.ForEachTexture([&](TexturePayload& payload) {
                    if (!payload.path.empty() && !payload.IsEmbedded() && payload.path[0] != '*') {
                        payload.path = (modelDir / payload.path).lexically_normal().string();
                    }
                    });


                std::string uniqueMatName = (matInfo.name == MaterialNames::EngineDefault)
                    ? matInfo.name
                    : entry.path + "_" + matInfo.name;

                uint32_t matId = _callbacks.materialLoad(uniqueMatName, matInfo);

                loadedMaterialIds.push_back(matId);
            }

            size_t totalDescriptors = transientGpu.indexedData.meshDescriptors.size();
            size_t meshCount = totalDescriptors / 4;

            entry.resource->cpuData.meshMaterialIndices.clear();
            entry.resource->cpuData.meshMaterialIndices.reserve(meshCount);

            for (size_t i = 0; i < meshCount; ++i) {
                uint32_t localMatIndex = transientGpu.indexedData.meshDescriptors[i * 4].materialIndex;

                if (localMatIndex >= loadedMaterialIds.size()) {
                    localMatIndex = 0;
                }

                uint32_t globalMatId = loadedMaterialIds[localMatIndex];
                entry.resource->cpuData.meshMaterialIndices.push_back(globalMatId);
                transientGpu.meshMaterialIndices.push_back(globalMatId);
            }
        }

        uint32_t entryId = _pathToId.at(entry.path);
        std::shared_ptr<StaticMesh> res = entry.resource;

        Vk::GpuUploadRequest request{
            .uploadCallback = [this, entryId, res](VkCommandBuffer cmd,  Vk::GpuUploader* gpuUploader)
            {
                auto uploadResult = _uploader->Upload(*(res->transientGpuData), cmd, gpuUploader);

                std::lock_guard lock(_mutex);
                auto& safeEntry = _entries[entryId];
                safeEntry.resource->hardwareBuffers = std::move(uploadResult.hardwareBuffers);
                safeEntry.stagingBuffer = std::move(uploadResult.stagingBuffer);
            },
            .onFinished = [this, entryId]() {
                std::lock_guard lock(_mutex);
                auto& safeEntry = _entries[entryId];

                FinalizeResource(safeEntry);
                safeEntry.stagingBuffer.reset();

                SetResourceState(entryId, ResourceState::Ready);
                MarkDirty(entryId);

                Info("Model loaded, hardware buffers ready and transient RAM freed: {}", safeEntry.path);
            },
            .queueType = Vk::GpuQueueType::Transfer
        };

        SubmitGpuRequest(entry, std::move(request));
    }

    void ModelManager::FinalizeResource(EntryType& entry)
    {
        uint32_t index = _pathToId.at(entry.path);
        if (_callbacks.previewAllocate) _callbacks.previewAllocate(index);
        entry.resource->transientGpuData.reset();
        entry.resource->transientCpuData.reset();
    }

    void ModelManager::FlushDirtyResources()
    {
        ProcessDirtyReadyEntries([this](uint32_t index, const EntryType& entry) {

            GpuModelAddresses addresses{};
            const auto& hw = entry.resource->hardwareBuffers;
            const auto& cpuData = entry.resource->cpuData;

            addresses.vertexPositions = hw.vertexPositions->GetDeviceAddress();
            addresses.vertexAttributes = hw.vertexAttributes->GetDeviceAddress();
            addresses.indices = hw.indices->GetDeviceAddress();
            addresses.meshMaterialIndices = hw.meshMaterialIndices->GetDeviceAddress();
            addresses.meshDescriptors = hw.meshDescriptors->GetDeviceAddress();
            addresses.meshColliders = hw.meshColliders->GetDeviceAddress();
            addresses.lodDescriptors = hw.lodDescriptors->GetDeviceAddress();
            addresses.meshletVertexIndices = hw.meshletVertexIndices->GetDeviceAddress();
            addresses.meshletTriangleIndices = hw.meshletTriangleIndices->GetDeviceAddress();
            addresses.meshletDescriptors = hw.meshletDescriptors->GetDeviceAddress();
            addresses.meshletDrawDescriptors = hw.meshletDrawDescriptors->GetDeviceAddress();
            addresses.meshletColliders = hw.meshletColliders->GetDeviceAddress();
            addresses.nodeTransforms = hw.nodeTransforms->GetDeviceAddress();

            addresses.globalCollider = cpuData.globalCollider;
            addresses.vertexCount = cpuData.globalVertexCount;
            addresses.indexCount = cpuData.globalIndexCount;
            addresses.meshCount = cpuData.globalMeshCount;
            addresses.averageLodIndexCount = cpuData.globalAverageLodIndexCount;
            addresses.isReady = 1;

            WriteAddress(index, addresses);

            if (_callbacks.previewMarkDirty) _callbacks.previewMarkDirty(index);
            });
    }

    std::vector<uint32_t> ModelManager::GetModelsUsingMaterials(uint32_t materialId) const {
        std::lock_guard lock(_mutex);
        std::vector<uint32_t> result;

        for (uint32_t i = 0; i < _entries.size(); ++i) {
            if (_entries[i].state == ResourceState::Ready && _entries[i].resource) {
                const auto& model = *_entries[i].resource;

                for (auto meshMaterialIndex : model.cpuData.meshMaterialIndices)
                {
                    if (meshMaterialIndex == materialId)
                    {
                        result.push_back(i);
                        break;
                    }
                }
            }
        }

        return result;
    }

    void ModelManager::NotifyMaterialReady(uint32_t materialId) {
        std::lock_guard lock(_pendingMaterialMutex);
        _pendingMaterials.insert(materialId);
    }

    void ModelManager::ProcessPendingNotifications() {
        std::unordered_set<uint32_t> materialsToProcess;

        {
            std::lock_guard lock(_pendingMaterialMutex);
            materialsToProcess.swap(_pendingMaterials);
        }

        if (materialsToProcess.empty()) return;

        for (uint32_t materialId : materialsToProcess) {
            for (uint32_t modelId : GetModelsUsingMaterials(materialId)) {
                if (_callbacks.previewMarkDirty)
                    _callbacks.previewMarkDirty(modelId);
            }
        }
    }

    bool ModelManager::UpdateNodeTransforms(uint32_t modelId, const std::vector<glm::mat4>& globalTransforms) {
        std::shared_ptr<StaticMesh> resource;
        VkBuffer dstHandle = VK_NULL_HANDLE;
        VkDeviceSize byteSize = 0;
        std::vector<GpuNodeTransform> gpuTransforms;

        {
            std::lock_guard lock(_mutex);
            if (modelId >= _entries.size()) return false;

            auto& entry = _entries[modelId];
            if (entry.state != ResourceState::Ready || !entry.resource) return false;
            if (!entry.resource->hardwareBuffers.nodeTransforms) return false;
            if (globalTransforms.size() != entry.resource->cpuData.nodeTransforms.size()) return false;
            if (globalTransforms.empty()) return false;

            resource = entry.resource;
            resource->cpuData.nodeTransforms = globalTransforms;

            gpuTransforms.resize(globalTransforms.size());
            for (size_t i = 0; i < globalTransforms.size(); ++i) {
                const glm::mat4& m = globalTransforms[i];
                gpuTransforms[i].transform = m;
                const float det = glm::determinant(glm::mat3(m));
                gpuTransforms[i].transformIT = (std::abs(det) > 1e-8f)
                    ? glm::transpose(glm::inverse(m))
                    : glm::mat4(1.0f);
            }

            // Recompute tight global collider from updated node transforms so culling stays accurate
            const auto& meshColliders = resource->cpuData.meshColliders;
            const auto& meshNodeIndices = resource->cpuData.meshNodeIndices;
            if (!meshColliders.empty() && meshColliders.size() == meshNodeIndices.size()) {
                glm::vec3 globalMin(std::numeric_limits<float>::max());
                glm::vec3 globalMax(std::numeric_limits<float>::lowest());
                bool anyValid = false;

                for (size_t m = 0; m < meshColliders.size(); ++m) {
                    const uint32_t nIdx = meshNodeIndices[m];
                    if (nIdx >= globalTransforms.size()) continue;
                    const glm::mat4& xf = globalTransforms[nIdx];
                    const glm::vec3& bMin = meshColliders[m].aabbMin;
                    const glm::vec3& bMax = meshColliders[m].aabbMax;

                    for (int c = 0; c < 8; ++c) {
                        const glm::vec3 corner(
                            (c & 1) ? bMax.x : bMin.x,
                            (c & 2) ? bMax.y : bMin.y,
                            (c & 4) ? bMax.z : bMin.z
                        );
                        const glm::vec3 worldCorner = glm::vec3(xf * glm::vec4(corner, 1.0f));
                        globalMin = glm::min(globalMin, worldCorner);
                        globalMax = glm::max(globalMax, worldCorner);
                    }
                    anyValid = true;
                }

                if (anyValid) {
                    resource->cpuData.globalCollider.aabbMin = globalMin;
                    resource->cpuData.globalCollider.aabbMax = globalMax;
                    resource->cpuData.globalCollider.center = (globalMin + globalMax) * 0.5f;
                    resource->cpuData.globalCollider.radius = glm::length(globalMax - globalMin) * 0.5f;
                }
            }

            dstHandle = resource->hardwareBuffers.nodeTransforms->Handle();
            byteSize = static_cast<VkDeviceSize>(gpuTransforms.size() * sizeof(GpuNodeTransform));
        }

        auto* gpuUploader = ServiceLocator::Get<Vk::GpuUploader>();
        if (!gpuUploader || dstHandle == VK_NULL_HANDLE || byteSize == 0) return false;

        std::shared_ptr<Vk::Buffer> staging = Vk::BufferFactory::CreateStaging(byteSize);
        staging->Write(gpuTransforms.data(), byteSize, 0);

        Vk::GpuUploadRequest request{
            .uploadCallback = [staging, dstHandle, byteSize](VkCommandBuffer cmd, Vk::GpuUploader*) {
                Vk::BufferBarrierInfo preBarrier{};
                preBarrier.buffer = dstHandle;
                preBarrier.size = byteSize;
                preBarrier.srcStage = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
                preBarrier.srcAccess = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT;
                preBarrier.dstStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
                preBarrier.dstAccess = VK_ACCESS_2_TRANSFER_WRITE_BIT;
                Vk::BufferUtils::InsertBarrier(cmd, preBarrier);

                Vk::BufferCopyInfo copyInfo{};
                copyInfo.srcBuffer = staging->Handle();
                copyInfo.dstBuffer = dstHandle;
                copyInfo.size = byteSize;
                copyInfo.srcOffset = 0;
                copyInfo.dstOffset = 0;
                Vk::BufferUtils::CopyBuffer(cmd, copyInfo);

                Vk::BufferBarrierInfo postBarrier{};
                postBarrier.buffer = dstHandle;
                postBarrier.size = byteSize;
                postBarrier.srcStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
                postBarrier.srcAccess = VK_ACCESS_2_TRANSFER_WRITE_BIT;
                postBarrier.dstStage = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
                postBarrier.dstAccess = VK_ACCESS_2_SHADER_READ_BIT | VK_ACCESS_2_MEMORY_READ_BIT;
                Vk::BufferUtils::InsertBarrier(cmd, postBarrier);
            },
            .onFinished = [this, modelId, staging, resource]() mutable {
                staging.reset();
                MarkDirty(modelId);
            },
            .queueType = Vk::GpuQueueType::Graphics
        };

        gpuUploader->Enqueue(std::move(request));
        return true;
    }
}