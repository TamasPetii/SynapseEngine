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

#ifndef SYN_INCLUDES_COMMON_VISIBILITY_GLSL
#define SYN_INCLUDES_COMMON_VISIBILITY_GLSL

// SPLIT VISIBILITY BUFFER LAYOUT (12 bytes/pixel total, 100% Vulkan mandatory color-attachment formats)
//
// 1) EntityIndex (VK_FORMAT_R32_UINT, 4 B/px):
//    R: Entity ID (full 32-bit EntityID; 0xFFFFFFFF = empty/sky)
//
// 2) Visibility (VK_FORMAT_R32G32_UINT, 8 B/px = 64-bit hardware color-attachment equivalent of R64_UINT):
//    R (Word 0): Draw Descriptor Index (index into globalIndirectCommandDescriptorBufferAddr; 0xFFFFFFFF = empty)
//    G (Word 1): Primitive Payload
//      Mesh Shader (desc.isMeshletPipeline != 0):
//        [Bits 7-31: Local Meshlet Index (25 bits = 33.5M meshlets/submesh) | Bits 0-6: Local Triangle (7 bits)]
//      Traditional (desc.isMeshletPipeline == 0):
//        [Bits 0-31: Local Triangle Index (32 bits = gl_PrimitiveID)]

#define VIS_PIPELINE_TRADITIONAL  0u
#define VIS_PIPELINE_MESH_SHADER  1u

// Mesh Shader Payload Layout (7 + 25 = 32 bits)
#define VIS_BIT_COUNT_MS_TRIANGLE     7u
#define VIS_BIT_COUNT_MS_MESHLET      25u
#define VIS_SHIFT_MS_TRIANGLE         0u
#define VIS_SHIFT_MS_MESHLET          7u
#define VIS_MASK_MS_TRIANGLE          0x7Fu
#define VIS_MASK_MS_MESHLET           0x1FFFFFFu

// Partial payload prepared in Mesh / Vertex stage so Fragment stage finalizes branchlessly:
//   Mesh Shader: (localMeshletId << 7) | uint(gl_PrimitiveID)
//   Traditional: 0u                    | uint(gl_PrimitiveID)
#define PACK_VIS_MS_PARTIAL(localMeshletId) \
    (((localMeshletId) & VIS_MASK_MS_MESHLET) << VIS_SHIFT_MS_MESHLET)

#define PACK_VIS_TRAD_PARTIAL() (0u)

#define FINALIZE_VIS_PAYLOAD(partial, primId) \
    ((partial) | uint(primId))

#define UNPACK_VIS_MS_TRIANGLE(payload)      (((payload) >> VIS_SHIFT_MS_TRIANGLE) & VIS_MASK_MS_TRIANGLE)
#define UNPACK_VIS_MS_LOCAL_MESHLET(payload) (((payload) >> VIS_SHIFT_MS_MESHLET)  & VIS_MASK_MS_MESHLET)
#define UNPACK_VIS_TRAD_TRIANGLE(payload)    (payload)

#endif
