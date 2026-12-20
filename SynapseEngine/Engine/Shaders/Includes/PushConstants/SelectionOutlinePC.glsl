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

#ifndef SYN_INCLUDES_PUSH_CONSTANTS_SELECTION_OUTLINE_PC_GLSL
#define SYN_INCLUDES_PUSH_CONSTANTS_SELECTION_OUTLINE_PC_GLSL

#include "../SharedGpuTypes.glsl"

struct SelectionOutlinePC {
    vec4 outlinePrimaryColor;
    vec4 outlineSecondaryColor;
    uint64_t frameGlobalContextBufferAddr;
    uint enableSelectedOutline;
    uint enableSelectedHierarchyOutline;
    float outlineThickness;
    uint selectedEntityId;
    uint selectedMeshIndex; // 0xFFFFFFFF = Entity selection mode; otherwise Mesh selection mode
};

#endif
