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

#include "PostProcessSettings.h"

namespace Syn
{
    PostProcessSettings::PostProcessSettings()
        : enableToneMapping(true)
        , toneMappingAlgorithm(ToneMappingAlgorithm::ACES)
        , exposure(1.0f)
        , gamma(2.2f)
        , enableBloom(true)
        , bloomThreshold(1.25f)
        , bloomKnee(0.5f)
        , bloomMaxMipLevels(6)
        , bloomScatter(0.75f)
        , bloomFilterRadius(1.25f)
        , bloomStrength(0.35f)
        , enableSsao(false)
        , enableSsaoLight(false)
        , aoAlgorithm(AmbientOcclusionAlgorithm::SSAO)
        , aoRadius(0.95f)
        , aoIntensity(2.5f)
        , depthSharpness(2.0f)
        , maxOcclusionDistance(10.0f)
        , bias(0.05f)
        , sampleCount(32)
        , hbaoDirections(8)
        , hbaoSteps(4)
        , hbaoBias(0.15f)
        , hbaoMaxRadiusPixels(96.0f)
    {}
}