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

#ifndef SYN_INCLUDES_PUSH_CONSTANTS_TONE_MAPPING_PC_GLSL
#define SYN_INCLUDES_PUSH_CONSTANTS_TONE_MAPPING_PC_GLSL

#include "../SharedGpuTypes.glsl"

struct ToneMappingPC {
    uint algorithm; // 0=ACES, 1=AgX, 2=PbrNeutral, 3=Reinhard, 4=Exponential
    float exposure;
    float gamma;
};

#endif
