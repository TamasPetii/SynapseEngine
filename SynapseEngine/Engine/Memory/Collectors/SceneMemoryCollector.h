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
#include "Engine/Memory/IMemoryCollector.h"

namespace Syn
{
    class RenderTargetManager;

    class SYN_API SceneMemoryCollector : public IMemoryCollector
    {
    public:
        explicit SceneMemoryCollector(const RenderTargetManager* renderTargetManager);
        void Collect(MemorySnapshot& outSnapshot) const override;

    private:
        void CollectRenderTargets(MemorySnapshot& outSnapshot) const;
        void CollectComponentBuffers(MemorySnapshot& outSnapshot, class Scene* scene) const;
        void CollectSceneDrawData(MemorySnapshot& outSnapshot, class Scene* scene) const;

    private:
        const RenderTargetManager* _renderTargetManager = nullptr;
    };
}
