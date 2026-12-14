#include "ForwardPlusPipelineDBC.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/DBC/Passes/ClusterSetupPassDBC.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/ClusterLightCullingPipeline.h"

namespace Syn {
    ForwardPlusPipelineDBC::ForwardPlusPipelineDBC()
        : RenderPipeline("ForwardPlusPipelineDBC", PassGroupNames::UndefinedPasses)
    {
        AddPass(std::make_unique<ClusterSetupPassDBC>());
        AddPass(std::make_unique<ClusterLightCullingPipeline>(ClusterPassDomain::Opaque));
        AddPass(std::make_unique<ClusterLightCullingPipeline>(ClusterPassDomain::Transparent));
    }

    bool ForwardPlusPipelineDBC::ShouldExecute(const RenderContext& context) const {
        return context.scene->GetSettings()->lighting.forwardPlusTechnique == ForwardPlusTechnique::DBC;
    }
}