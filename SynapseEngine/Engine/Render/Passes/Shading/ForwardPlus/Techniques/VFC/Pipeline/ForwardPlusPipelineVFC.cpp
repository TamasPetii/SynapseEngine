#include "ForwardPlusPipelineVFC.h"
#include "Engine/Scene/Scene.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/VFC/Passes/ClusterSetupPassVFC.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/ClusterLightCullingPipeline.h"

namespace Syn {
    ForwardPlusPipelineVFC::ForwardPlusPipelineVFC()
        : RenderPipeline("ForwardPlusPipelineVFC", PassGroupNames::UndefinedPasses)
    {
        AddPass(std::make_unique<ClusterSetupPassVFC>());
        AddPass(std::make_unique<ClusterLightCullingPipeline>());
    }

    bool ForwardPlusPipelineVFC::ShouldExecute(const RenderContext& context) const {
        return context.scene->GetSettings()->lighting.forwardPlusTechnique == ForwardPlusTechnique::VFC;
    }
}