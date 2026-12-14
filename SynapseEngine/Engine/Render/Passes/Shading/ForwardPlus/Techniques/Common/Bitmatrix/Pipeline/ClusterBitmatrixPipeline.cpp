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

#include "ClusterBitmatrixPipeline.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/ClusterPointLightPrefixSumPass.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/ClusterSpotLightPrefixSumPass.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/Bitmatrix/Passes/ClusterBitmatrixDispatchSetupPass.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/Bitmatrix/Passes/ClusterPointLightBitmatrixCullCollabPass.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/Bitmatrix/Passes/ClusterPointLightBitmatrixCullNativePass.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/Bitmatrix/Passes/ClusterPointLightBitmatrixCompactPass.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/Bitmatrix/Passes/ClusterSpotLightBitmatrixCullCollabPass.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/Bitmatrix/Passes/ClusterSpotLightBitmatrixCullNativePass.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/Bitmatrix/Passes/ClusterSpotLightBitmatrixCompactPass.h"

namespace Syn {
    ClusterBitmatrixPipeline::ClusterBitmatrixPipeline(ClusterPassDomain domain)
        : RenderPipeline(
            domain == ClusterPassDomain::Transparent ? "ClusterBitmatrixPipeline_Transparent" : "ClusterBitmatrixPipeline",
            PassGroupNames::UndefinedPasses)
    {
        AddPass(std::make_unique<ClusterBitmatrixDispatchSetupPass>(domain));

        AddPass(std::make_unique<ClusterPointLightBitmatrixCullCollabPass>(domain));
        AddPass(std::make_unique<ClusterPointLightBitmatrixCullNativePass>(domain));
        AddPass(std::make_unique<ClusterPointLightPrefixSumPass>(domain));
        AddPass(std::make_unique<ClusterPointLightBitmatrixCompactPass>(domain));

        AddPass(std::make_unique<ClusterSpotLightBitmatrixCullCollabPass>(domain));
        AddPass(std::make_unique<ClusterSpotLightBitmatrixCullNativePass>(domain));
        AddPass(std::make_unique<ClusterSpotLightPrefixSumPass>(domain));
        AddPass(std::make_unique<ClusterSpotLightBitmatrixCompactPass>(domain));
    }

    bool ClusterBitmatrixPipeline::ShouldExecute(const RenderContext& context) const {
        return context.scene->GetSettings()->lighting.clusterLightCullingAlgorithm == ClusterLightCullingAlgorithm::Bitmatrix;
    }
}
