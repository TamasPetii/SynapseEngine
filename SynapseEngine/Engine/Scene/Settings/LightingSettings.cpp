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

#include "LightingSettings.h"
#include "Engine/Render/ComputeGroupSize.h"

namespace Syn
{
    LightingSettings::LightingSettings()
        : renderResolution(RenderResolutionPreset::Viewport)
        , viewportDisplayMode(ViewportDisplayMode::AspectFit)
        , pipelineType(PipelineType::ForwardPlus)
        , forwardPlusOpaqueShadingMode(ForwardPlusOpaqueShadingMode::DepthEquals)
        , forwardPlusTechnique(ForwardPlusTechnique::DHBAC)
        , clusterLightCullingAlgorithm(ClusterLightCullingAlgorithm::Bitmatrix)
        , clusterLightDispatchMode(ClusterLightDispatchMode::Collaborative)
        , clusterLightCullingShape(ClusterLightCullingShape::Volume)
        , clusterCollaborativeThreadCount(ClusterCollaborativeThreadCount::Threads64)
        , clusterSlicingMode(ClusterSlicingMode::Linear)
        , tileSize(ComputeGroupSize::Image32D)
        , maxSlicesPerTile(32)
        , dhbacHizSampleMip(0)
        , msaaSamples(1)
        , ambientStrength(0.05f)
        , emissiveStrength(1.00f)
        , enableReverseZ(false)
        , enableEmissiveAo(true)
        , enablePointLights(true)
        , enableSpotLights(true)
        , enableDirectionalLights(true)
        , enableForwardPlusOpaqueClustering(true)
        , enableForwardPlusTransparentClustering(true)
    {}
}