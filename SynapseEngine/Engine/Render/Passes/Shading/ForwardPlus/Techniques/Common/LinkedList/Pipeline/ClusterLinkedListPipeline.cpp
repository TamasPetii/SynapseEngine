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

#include "ClusterLinkedListPipeline.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/LinkedList/Passes/ClusterLinkedListDispatchSetupPass.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/LinkedList/Passes/ClusterPointLightLinkedListBuildCollabPass.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/LinkedList/Passes/ClusterPointLightLinkedListBuildNativePass.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/LinkedList/Passes/ClusterPointLightLinkedListCompactPass.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/LinkedList/Passes/ClusterSpotLightLinkedListBuildCollabPass.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/LinkedList/Passes/ClusterSpotLightLinkedListBuildNativePass.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/LinkedList/Passes/ClusterSpotLightLinkedListCompactPass.h"

namespace Syn {
    ClusterLinkedListPipeline::ClusterLinkedListPipeline(ClusterPassDomain domain)
        : RenderPipeline(
            domain == ClusterPassDomain::Transparent ? "ClusterLinkedListPipeline_Transparent" : "ClusterLinkedListPipeline",
            PassGroupNames::UndefinedPasses)
    {
        AddPass(std::make_unique<ClusterLinkedListDispatchSetupPass>(domain));

        AddPass(std::make_unique<ClusterPointLightLinkedListBuildCollabPass>(domain));
        AddPass(std::make_unique<ClusterPointLightLinkedListBuildNativePass>(domain));
        AddPass(std::make_unique<ClusterPointLightLinkedListCompactPass>(domain));

        AddPass(std::make_unique<ClusterSpotLightLinkedListBuildCollabPass>(domain));
        AddPass(std::make_unique<ClusterSpotLightLinkedListBuildNativePass>(domain));
        AddPass(std::make_unique<ClusterSpotLightLinkedListCompactPass>(domain));
    }

    bool ClusterLinkedListPipeline::ShouldExecute(const RenderContext& context) const {
        return context.scene->GetSettings()->lighting.clusterLightCullingAlgorithm == ClusterLightCullingAlgorithm::LinkedList;
    }
}
