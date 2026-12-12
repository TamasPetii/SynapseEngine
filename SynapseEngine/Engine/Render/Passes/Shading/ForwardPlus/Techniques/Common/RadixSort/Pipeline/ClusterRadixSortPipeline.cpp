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

#include "ClusterRadixSortPipeline.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/RadixSort/Passes/ClusterRadixDispatchSetupPass.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/RadixSort/Passes/ClusterPointLightEmitPairsCollabPass.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/RadixSort/Passes/ClusterPointLightEmitPairsNativePass.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/RadixSort/Passes/ClusterPointLightRadixFinalizeSetupPass.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/RadixSort/Passes/ClusterPointLightRadixSortPass.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/RadixSort/Passes/ClusterPointLightRadixFinalizePass.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/RadixSort/Passes/ClusterSpotLightEmitPairsCollabPass.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/RadixSort/Passes/ClusterSpotLightEmitPairsNativePass.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/RadixSort/Passes/ClusterSpotLightRadixFinalizeSetupPass.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/RadixSort/Passes/ClusterSpotLightRadixSortPass.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/RadixSort/Passes/ClusterSpotLightRadixFinalizePass.h"

namespace Syn {
    ClusterRadixSortPipeline::ClusterRadixSortPipeline()
        : RenderPipeline("ClusterRadixSortPipeline", PassGroupNames::UndefinedPasses)
    {
        AddPass(std::make_unique<ClusterRadixDispatchSetupPass>());

        AddPass(std::make_unique<ClusterPointLightEmitPairsCollabPass>());
        AddPass(std::make_unique<ClusterPointLightEmitPairsNativePass>());
        AddPass(std::make_unique<ClusterPointLightRadixFinalizeSetupPass>());
        AddPass(std::make_unique<ClusterPointLightRadixSortPass>());
        AddPass(std::make_unique<ClusterPointLightRadixFinalizePass>());

        AddPass(std::make_unique<ClusterSpotLightEmitPairsCollabPass>());
        AddPass(std::make_unique<ClusterSpotLightEmitPairsNativePass>());
        AddPass(std::make_unique<ClusterSpotLightRadixFinalizeSetupPass>());
        AddPass(std::make_unique<ClusterSpotLightRadixSortPass>());
        AddPass(std::make_unique<ClusterSpotLightRadixFinalizePass>());
    }

    bool ClusterRadixSortPipeline::ShouldExecute(const RenderContext& context) const {
        return context.scene->GetSettings()->lighting.clusterLightCullingAlgorithm == ClusterLightCullingAlgorithm::RadixSort;
    }
}
