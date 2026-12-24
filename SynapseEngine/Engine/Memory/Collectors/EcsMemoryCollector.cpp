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

#include "EcsMemoryCollector.h"
#include "Engine/Memory/MemoryNames.h"
#include "Engine/Memory/MemoryUtils.h"
#include "Engine/ServiceLocator.h"
#include "Engine/Scene/SceneManager.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Registry/Insiders/RegistryInsider.h"
#include "Engine/Registry/Type/TypeManager.h"

#include <format>

namespace Syn
{
    void EcsMemoryCollector::Collect(MemorySnapshot& outSnapshot) const
    {
        auto* sceneMgr = ServiceLocator::Get<SceneManager>();
        if (!sceneMgr) return;

        Scene* scene = sceneMgr->GetActiveScene();
        if (!scene) return;

        auto& summary = outSnapshot.summary;

        // 1. Registry & Component Pools (read externally via RegistryInsider + pure IPool getters)
        if (const Registry* registry = scene->GetRegistry()) {
            const auto key = RegistryInsider::GetKey();
            const auto& activeEntities = RegistryInsider::GetActiveEntities(*registry, key);
            const auto& freeEntities   = RegistryInsider::GetFreeEntities(*registry, key);
            const auto& pools          = RegistryInsider::GetPools(*registry, key);

            const auto& poolTypeIds = pools.GetDenseEntities();
            summary.activeEntityCount = static_cast<uint32_t>(activeEntities.Size());
            summary.activeComponentPoolCount = static_cast<uint32_t>(poolTypeIds.size());

            // 1A. Component Pools (Dense Storage + Sparse Mapping breakdown)
            MemoryBreakdownSubGroup poolSub{};
            poolSub.name = MemorySubGroupNames::ComponentPools;

            for (EntityID poolKey : poolTypeIds) {
                const TypeID typeId = static_cast<TypeID>(poolKey);
                const IPool* pool = pools.Get(poolKey);
                if (!pool) continue;

                const size_t count = pool->Size();
                const size_t cap = pool->Capacity();
                const size_t elemSize = pool->ElementSize();
                const size_t mapCap = pool->MappingCapacity();

                // SegmentedStorage holds: _data (T), _entities (EntityID), _flags (uint32_t), _dirtyStaticList (EntityID)
                const uint64_t denseBytes = static_cast<uint64_t>(cap) * (elemSize + sizeof(EntityID) * 2 + sizeof(uint32_t));
                const uint64_t sparseBytes = static_cast<uint64_t>(mapCap) * sizeof(DenseIndex);
                const uint64_t totalBytes = denseBytes + sparseBytes;

                MemoryBreakdownEntry e{};
                e.name = TypeManager::Get().GetTypeName(typeId);
                e.category = "ECSPool";
                e.bytes = totalBytes;
                e.auxBytes = sparseBytes;
                e.count = static_cast<uint32_t>(count);
                e.detail = std::format("{} entities | {} B/elem | Dense {:.1f} KB | Sparse {:.1f} KB",
                    count,
                    elemSize,
                    static_cast<double>(denseBytes) / 1024.0,
                    static_cast<double>(sparseBytes) / 1024.0);
                poolSub.entries.push_back(std::move(e));
            }

            // 1B. Entity Storage & Registry Overhead
            MemoryBreakdownSubGroup coreSub{};
            coreSub.name = MemorySubGroupNames::EntityStorageOverhead;

            const uint64_t activeEntityBytes =
                static_cast<uint64_t>(activeEntities.Capacity()) * sizeof(EntityID) +
                static_cast<uint64_t>(activeEntities.MappingCapacity()) * sizeof(DenseIndex);
            if (activeEntityBytes > 0) {
                coreSub.entries.push_back({
                    "Active Entities SparseSet",
                    "ECSCore",
                    std::format("{} active entities", activeEntities.Size()),
                    activeEntityBytes,
                    static_cast<uint64_t>(activeEntities.MappingCapacity()) * sizeof(DenseIndex),
                    static_cast<uint32_t>(activeEntities.Size())
                });
            }

            const uint64_t freeEntityBytes = static_cast<uint64_t>(freeEntities.capacity()) * sizeof(EntityID);
            if (freeEntityBytes > 0) {
                coreSub.entries.push_back({
                    "Free Entity Queue",
                    "ECSCore",
                    std::format("{} recycled IDs", freeEntities.size()),
                    freeEntityBytes,
                    0,
                    static_cast<uint32_t>(freeEntities.size())
                });
            }

            const uint64_t poolDirBytes =
                static_cast<uint64_t>(pools.Capacity()) * (pools.ElementSize() + sizeof(EntityID)) +
                static_cast<uint64_t>(pools.MappingCapacity()) * sizeof(DenseIndex);
            if (poolDirBytes > 0) {
                coreSub.entries.push_back({
                    "Pool Directory",
                    "ECSCore",
                    std::format("{} registered component pools", poolTypeIds.size()),
                    poolDirBytes,
                    0,
                    static_cast<uint32_t>(poolTypeIds.size())
                });
            }

            MemoryUtils::FinalizeSubGroup(poolSub);
            MemoryUtils::FinalizeSubGroup(coreSub);
            summary.trackedCpuEcsBytes += poolSub.totalBytes + coreSub.totalBytes;

            MemoryUtils::AppendSubGroup(outSnapshot.cpuGroups, MemoryGroupNames::EcsRegistry, std::move(poolSub));
            MemoryUtils::AppendSubGroup(outSnapshot.cpuGroups, MemoryGroupNames::EcsRegistry, std::move(coreSub));
        }

        // 2. Scene Hierarchy (read externally via HierarchyManager::GetLevels())
        if (const HierarchyManager* hierMgr = scene->GetHierarchyManager()) {
            const auto levels = hierMgr->GetLevels();
            uint64_t totalSlots = 0;
            for (const auto& lvl : levels) {
                totalSlots += lvl.capacity;
            }
            const uint64_t hierBytes =
                totalSlots * sizeof(EntityID) +
                static_cast<uint64_t>(levels.size()) * sizeof(HierarchyLevelData);

            if (hierBytes > 0) {
                MemoryBreakdownSubGroup syncSub{};
                syncSub.name = MemorySubGroupNames::HierarchyAndSync;
                syncSub.entries.push_back({
                    "Hierarchy Levels",
                    "Hierarchy",
                    std::format("{} tree levels | {} slots", levels.size(), totalSlots),
                    hierBytes,
                    0,
                    static_cast<uint32_t>(levels.size())
                });
                MemoryUtils::FinalizeSubGroup(syncSub);
                summary.trackedCpuSceneBytes += syncSub.totalBytes;
                MemoryUtils::AppendSubGroup(outSnapshot.cpuGroups, MemoryGroupNames::SceneCpuData, std::move(syncSub));
            }
        }
    }
}
