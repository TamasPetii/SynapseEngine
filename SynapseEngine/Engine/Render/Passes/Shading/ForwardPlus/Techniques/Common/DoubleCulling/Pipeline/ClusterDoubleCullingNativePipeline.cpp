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

#include "ClusterDoubleCullingNativePipeline.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/DoubleCulling/Passes/ClusterDoubleCullingDispatchSetupPass.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/DoubleCulling/Passes/ClusterPointLightCountNativePass.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/DoubleCulling/Passes/ClusterPointLightPrefixSumResetPass.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/DoubleCulling/Passes/ClusterPointLightWriteNativePass.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/DoubleCulling/Passes/ClusterSpotLightCountNativePass.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/DoubleCulling/Passes/ClusterSpotLightPrefixSumResetPass.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/DoubleCulling/Passes/ClusterSpotLightWriteNativePass.h"

namespace Syn {
    ClusterDoubleCullingNativePipeline::ClusterDoubleCullingNativePipeline(ClusterPassDomain domain)
        : RenderPipeline(
            domain == ClusterPassDomain::Transparent ? "ClusterDoubleCullingNativePipeline_Transparent" : "ClusterDoubleCullingNativePipeline",
            PassGroupNames::UndefinedPasses)
    {
        AddPass(std::make_unique<ClusterDoubleCullingDispatchSetupPass>(domain));

        AddPass(std::make_unique<ClusterPointLightCountNativePass>(domain));
        AddPass(std::make_unique<ClusterPointLightPrefixSumResetPass>(domain));
        AddPass(std::make_unique<ClusterPointLightWriteNativePass>(domain));

        AddPass(std::make_unique<ClusterSpotLightCountNativePass>(domain));
        AddPass(std::make_unique<ClusterSpotLightPrefixSumResetPass>(domain));
        AddPass(std::make_unique<ClusterSpotLightWriteNativePass>(domain));
    }

    bool ClusterDoubleCullingNativePipeline::ShouldExecute(const RenderContext& context) const {
        const auto& lighting = context.scene->GetSettings()->lighting;
        return lighting.clusterLightCullingAlgorithm == ClusterLightCullingAlgorithm::DoubleCulling
            && lighting.clusterLightDispatchMode == ClusterLightDispatchMode::Native;
    }
}
