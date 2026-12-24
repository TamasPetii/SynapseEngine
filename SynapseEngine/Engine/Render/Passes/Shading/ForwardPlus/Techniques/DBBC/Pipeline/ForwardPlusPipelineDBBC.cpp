#include "ForwardPlusPipelineDBBC.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/DBBC/Passes/ClusterSetupPassDBBC.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/ClusterLightCullingPipeline.h"

namespace Syn {
    ForwardPlusPipelineDBBC::ForwardPlusPipelineDBBC()
        : RenderPipeline("ForwardPlusPipelineDBBC", PassGroupNames::UndefinedPasses)
    {
        AddPass(std::make_unique<ClusterSetupPassDBBC>());
        AddPass(std::make_unique<ClusterLightCullingPipeline>(ClusterPassDomain::Opaque));
        AddPass(std::make_unique<ClusterLightCullingPipeline>(ClusterPassDomain::Transparent));
    }

    bool ForwardPlusPipelineDBBC::ShouldExecute(const RenderContext& context) const {
        return context.scene->GetSettings()->lighting.forwardPlusTechnique == ForwardPlusTechnique::DBBC;
    }
}