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

#include "TransparentVisibilityPipeline.h"
#include "Engine/Render/Passes/Shading/Visibility/TransparentVisibilityTransitionPass.h"
#include "Engine/Render/Passes/Shading/Visibility/MeshletTransparentVisibilityPass.h"
#include "Engine/Render/Passes/Shading/Visibility/TraditionalTransparentVisibilityPass.h"

namespace Syn {
    TransparentVisibilityPipeline::TransparentVisibilityPipeline()
        : RenderPipeline("TransparentVisibilityPhase", PassGroupNames::UndefinedPasses)
    {
        AddPass(std::make_unique<TransparentVisibilityTransitionPass>());
        AddPass(std::make_unique<MeshletTransparentVisibilityPass>(MaterialRenderType::Transparent1Sided));
        AddPass(std::make_unique<MeshletTransparentVisibilityPass>(MaterialRenderType::Transparent2Sided));
        AddPass(std::make_unique<TraditionalTransparentVisibilityPass>(MaterialRenderType::Transparent1Sided));
        AddPass(std::make_unique<TraditionalTransparentVisibilityPass>(MaterialRenderType::Transparent2Sided));
        AddPass(std::make_unique<MeshletTransparentVisibilityPass>(MaterialRenderType::AlphaTestedTransparent1Sided));
        AddPass(std::make_unique<MeshletTransparentVisibilityPass>(MaterialRenderType::AlphaTestedTransparent2Sided));
        AddPass(std::make_unique<TraditionalTransparentVisibilityPass>(MaterialRenderType::AlphaTestedTransparent1Sided));
        AddPass(std::make_unique<TraditionalTransparentVisibilityPass>(MaterialRenderType::AlphaTestedTransparent2Sided));
    }

    bool TransparentVisibilityPipeline::ShouldExecute(const RenderContext& context) const {
        return context.scene->GetSettings()->debug.enableTransparentPicking;
    }
}
