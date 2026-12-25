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

namespace Syn
{
    enum SYN_API ToneMappingAlgorithm
    {
        ACES,
        AgX,
        PbrNeutral,
        Reinhard,
        Exponential
    };

    enum SYN_API AmbientOcclusionAlgorithm
    {
        SSAO,
        HBAO
    };

    struct SYN_API PostProcessSettings
    {
        PostProcessSettings();

        // Tone Mapping Parameters
        bool enableToneMapping;
        ToneMappingAlgorithm toneMappingAlgorithm;
        float exposure;
        float gamma;

        // Bloom Parameters
        bool enableBloom;
        float bloomThreshold;
        float bloomKnee;
        int bloomMaxMipLevels;
        float bloomScatter;
        float bloomFilterRadius;
        float bloomStrength;

        // Ambient Occlusion Parameters (Shared)
        bool enableSsao;
        bool enableSsaoLight;
        AmbientOcclusionAlgorithm aoAlgorithm;
        float aoRadius;
        float aoIntensity;
        float depthSharpness;

        // SSAO Parameters
        float maxOcclusionDistance;
        float bias;
        int sampleCount;

        // HBAO Parameters
        int hbaoDirections;
        int hbaoSteps;
        float hbaoBias;
        float hbaoMaxRadiusPixels;
    };
}