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
#include "Engine/Scene/Scene.h"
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
    ClusterLightCullingPipeline::ClusterLightCullingPipeline(ClusterPassDomain domain)
        : RenderPipeline(
            domain == ClusterPassDomain::Transparent ? "ClusterLightCullingPipeline_Transparent" : "ClusterLightCullingPipeline",
            PassGroupNames::UndefinedPasses)
        , _domain(domain)
    {
        // Scalable paths (dispatched when visibleLights > MAX_FAST_PATH_LIGHTS or fast path exceeds buffer)
        AddPass(std::make_unique<ClusterDoubleCullingCollabPipeline>(domain));
        AddPass(std::make_unique<ClusterDoubleCullingNativePipeline>(domain));
        AddPass(std::make_unique<ClusterRadixSortPipeline>(domain));
        AddPass(std::make_unique<ClusterBitmatrixPipeline>(domain));
        AddPass(std::make_unique<ClusterLinkedListPipeline>(domain));

        // Shared Single Fast Path (dispatched when 0 < visibleLights <= MAX_FAST_PATH_LIGHTS and fits in buffer)
        AddPass(std::make_unique<ClusterPointLightSingleCollabPass>(domain));
        AddPass(std::make_unique<ClusterPointLightSingleNativePass>(domain));
        AddPass(std::make_unique<ClusterSpotLightSingleCollabPass>(domain));
        AddPass(std::make_unique<ClusterSpotLightSingleNativePass>(domain));

        AddPass(std::make_unique<ClusterLightWriteSyncPass>(domain));
    }

    bool ClusterLightCullingPipeline::ShouldExecute(const RenderContext& context) const {
        const auto& lighting = context.scene->GetSettings()->lighting;
        if (!ForwardPlusDrawGroup::UsesSeparatedTransparentClusters(lighting.forwardPlusTechnique)) {
            return lighting.enableForwardPlusOpaqueClustering || lighting.enableForwardPlusTransparentClustering;
        }
        return (_domain == ClusterPassDomain::Transparent)
            ? lighting.enableForwardPlusTransparentClustering
            : lighting.enableForwardPlusOpaqueClustering;
    }
}
