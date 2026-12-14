#include "ForwardPlusPipelineDBAC.h"
#include "Engine/Scene/Scene.h"

#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/DBAC/Passes/TileSetupPassDBAC.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/DBAC/Passes/ClusterSetupPassDBAC.h"
#include "Engine/Render/Passes/Shading/ForwardPlus/Techniques/Common/ClusterLightCullingPipeline.h"

namespace Syn 
{
    ForwardPlusPipelineDBAC::ForwardPlusPipelineDBAC()
        : RenderPipeline("ForwardPlusPipelineDBAC", PassGroupNames::UndefinedPasses)
    {
        AddPass(std::make_unique<TileSetupPassDBAC>());
        AddPass(std::make_unique<ClusterSetupPassDBAC>());
        AddPass(std::make_unique<ClusterLightCullingPipeline>(ClusterPassDomain::Opaque));
        AddPass(std::make_unique<ClusterLightCullingPipeline>(ClusterPassDomain::Transparent));
    }

    bool ForwardPlusPipelineDBAC::ShouldExecute(const RenderContext& context) const {
        return context.scene->GetSettings()->lighting.forwardPlusTechnique == ForwardPlusTechnique::DBAC;
    }
}