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

#include "CameraComponent.h"
#include <glm/gtc/matrix_transform.hpp>
#include <cstring>

namespace Syn
{
	CameraComponent::CameraComponent()
		: speed{ 50.f }
		, sensitivity{ 0.3f }
		, width{ 1920 }
		, height{ 1080 }
		, fov{ 60.f }
		, nearPlane{ 0.01f }
		, farPlane{ 1000.f }
		, distance{ 5.f }
		, position{ 0.f, 0.f, 0.f }
		, target{ 0.f, 0.f, -1.f }
		, up{ 0.f, 1.f, 0.f }
		, useOrbit(false)
		, isOrthographic{ false }
		, orthoSize{ 100.f }
	{
		direction = glm::normalize(target - position);
		right = glm::normalize(glm::cross(direction, up));
		yaw = glm::degrees(atan2f(direction.z, direction.x));
		pitch = glm::degrees(asinf(direction.y));

		view = glm::mat4(1.f);
		viewInv = glm::mat4(1.f);
		proj = glm::mat4(1.f);
		projInv = glm::mat4(1.f);
		viewProj = glm::mat4(1.f);
		viewProjInv = glm::mat4(1.f);
	}

	CameraComponentGPU::CameraComponentGPU(const CameraComponent& component, bool enableReverseZ) :
		view(component.view),
		viewInv(component.viewInv),
		proj(component.proj),
		projInv(component.projInv),
		viewProj(component.viewProj),
		viewProjInv(component.viewProjInv),
		eye(component.position, 0.f),
		params(component.nearPlane, component.farPlane, component.fov, component.width / component.height)
	{
		if (enableReverseZ)
		{
			if (component.isOrthographic)
			{
				float aspectRatio = component.width / component.height;
				float halfH = component.orthoSize * 0.5f;
				float halfW = halfH * aspectRatio;
				// Finite Reverse-Z ortho: near -> 1.0, far -> 0.0
				this->projVulkan = glm::ortho(-halfW, halfW, -halfH, halfH, component.farPlane, -component.farPlane);
			}
			else
			{
				// Finite Reverse-Z perspective (GLM_FORCE_DEPTH_ZERO_TO_ONE): swap near & far -> near=1.0, far=0.0
				this->projVulkan = glm::perspective(glm::radians(component.fov), component.width / component.height, component.farPlane, component.nearPlane);
			}
		}
		else
		{
			this->projVulkan = component.proj;
		}

		this->projVulkan[1][1] *= -1;

		this->projVulkanInv = glm::inverse(this->projVulkan);
		this->viewProjVulkan = this->projVulkan * this->view;
		this->viewProjVulkanInv = glm::inverse(this->viewProjVulkan);
		memcpy(frustum, component.frustum.planes, 6 * sizeof(glm::vec4));
	}
}


