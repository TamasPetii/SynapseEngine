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
#include "Engine/Component/Core/Component.h"
#include "Engine/Mesh/Data/StaticMesh.h"

namespace Syn
{
	struct SYN_API ModelComponent : public Component
	{
		ModelComponent();

		bool castShadow;
		bool receiveShadow;
		uint32_t modelIndex;
		uint32_t materialOffset = UINT32_MAX;
		uint32_t pipelineOffset = UINT32_MAX;
	};

	struct SYN_API ModelComponentGPU
	{
		ModelComponentGPU(uint32_t entityIndex, const ModelComponent& component);

		uint32_t entityIndex;
		uint32_t modelIndex;
		uint32_t flags;
		uint32_t materialOffset;
		uint32_t pipelineOffset;
	};

	struct SYN_API VisibleModelData {
		uint32_t entityId;
		uint32_t modelIndex;
		uint32_t meshStartOffset;
		uint32_t padding;
	};
	static_assert(sizeof(VisibleModelData) == 16, "VisibleModelData must be 16 bytes");
}



