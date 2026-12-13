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

#include "ClusterLightCullingPipeline.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/ClusterPointLightSingleCollabPass.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/ClusterPointLightSingleNativePass.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/ClusterSpotLightSingleCollabPass.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/ClusterSpotLightSingleNativePass.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/ClusterLightWriteSyncPass.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/DoubleCulling/Pipeline/ClusterDoubleCullingCollabPipeline.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/DoubleCulling/Pipeline/ClusterDoubleCullingNativePipeline.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/RadixSort/Pipeline/ClusterRadixSortPipeline.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/Bitmatrix/Pipeline/ClusterBitmatrixPipeline.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/LinkedList/Pipeline/ClusterLinkedListPipeline.h"

namespace Syn {
    ClusterLightCullingPipeline::ClusterLightCullingPipeline()
        : RenderPipeline("ClusterLightCullingPipeline", PassGroupNames::UndefinedPasses)
    {
        // Scalable paths (dispatched when visibleLights > MAX_FAST_PATH_LIGHTS)
        AddPass(std::make_unique<ClusterDoubleCullingCollabPipeline>());
        AddPass(std::make_unique<ClusterDoubleCullingNativePipeline>());
        AddPass(std::make_unique<ClusterRadixSortPipeline>());
        AddPass(std::make_unique<ClusterBitmatrixPipeline>());
        AddPass(std::make_unique<ClusterLinkedListPipeline>());

        // Shared Single Fast Path (dispatched when 0 < visibleLights <= MAX_FAST_PATH_LIGHTS)
        AddPass(std::make_unique<ClusterPointLightSingleCollabPass>());
        AddPass(std::make_unique<ClusterPointLightSingleNativePass>());
        AddPass(std::make_unique<ClusterSpotLightSingleCollabPass>());
        AddPass(std::make_unique<ClusterSpotLightSingleNativePass>());

        AddPass(std::make_unique<ClusterLightWriteSyncPass>());
    }
}
