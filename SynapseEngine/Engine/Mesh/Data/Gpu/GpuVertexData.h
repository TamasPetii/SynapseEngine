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
#include <glm/glm.hpp>
#include <vector>

namespace Syn
{
	struct SYN_API GpuVertexPosition
	{
		glm::vec3 position;
		uint32_t padding = UINT32_MAX;
	};

	struct SYN_API GpuVertexAttributes {
		glm::vec3 normal;
		float uv_x;
		glm::vec3 tangent;
		float uv_y;
	};

	struct SYN_API GpuVertexData
	{
		std::vector<GpuVertexPosition> vertexPositions;
		std::vector<GpuVertexAttributes> vertexAttributes;
	};
}
