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

#include "ClusterDoubleCullingCollabPipeline.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/ClusterPointLightPrefixSumPass.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/ClusterSpotLightPrefixSumPass.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/DoubleCulling/Passes/ClusterDoubleCullingCollabDispatchSetupPass.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/DoubleCulling/Passes/ClusterPointLightCountCollabPass.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/DoubleCulling/Passes/ClusterPointLightWriteCollabPass.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/DoubleCulling/Passes/ClusterSpotLightCountCollabPass.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/DoubleCulling/Passes/ClusterSpotLightWriteCollabPass.h"

namespace Syn {
    ClusterDoubleCullingCollabPipeline::ClusterDoubleCullingCollabPipeline(ClusterPassDomain domain)
        : RenderPipeline(
            domain == ClusterPassDomain::Transparent ? "ClusterDoubleCullingCollabPipeline_Transparent" : "ClusterDoubleCullingCollabPipeline",
            PassGroupNames::UndefinedPasses)
    {
        AddPass(std::make_unique<ClusterDoubleCullingCollabDispatchSetupPass>(domain));

        AddPass(std::make_unique<ClusterPointLightCountCollabPass>(domain));
        AddPass(std::make_unique<ClusterPointLightPrefixSumPass>(domain));
        AddPass(std::make_unique<ClusterPointLightWriteCollabPass>(domain));

        AddPass(std::make_unique<ClusterSpotLightCountCollabPass>(domain));
        AddPass(std::make_unique<ClusterSpotLightPrefixSumPass>(domain));
        AddPass(std::make_unique<ClusterSpotLightWriteCollabPass>(domain));
    }

    bool ClusterDoubleCullingCollabPipeline::ShouldExecute(const RenderContext& context) const {
        const auto& lighting = context.scene->GetSettings()->lighting;
        return lighting.clusterLightCullingAlgorithm == ClusterLightCullingAlgorithm::DoubleCulling
            && lighting.clusterLightDispatchMode == ClusterLightDispatchMode::Collaborative;
    }
}
