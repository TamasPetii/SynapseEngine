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

#include "BillboardPipeline.h"
#include "Engine/Render/Passes/Billboard/Passes/BillboardTransitionPass.h"
#include "Engine/Render/Passes/Billboard/Passes/CameraBillboardPass.h"
#include "Engine/Render/Passes/Billboard/Passes/DirectionLightBillboardPass.h"
#include "Engine/Render/Passes/Billboard/Passes/PointLightBillboardPass.h"
#include "Engine/Render/Passes/Billboard/Passes/SpotLightBillboardPass.h"
#include "Engine/Render/Passes/Billboard/Passes/AudioListenerBillboardPass.h"
#include "Engine/Render/Passes/Billboard/Passes/AudioSourceBillboardPass.h"

namespace Syn {
    BillboardPipeline::BillboardPipeline()
        : RenderPipeline("BillboardPipeline", PassGroupNames::UndefinedPasses)
    {
        AddPass(std::make_unique<BillboardTransitionPass>());

        // 1. Color passes (OpaqueDepth -> visible through transparent surfaces)
        AddPass(std::make_unique<CameraBillboardPass>(BillboardPassMode::Color));
        AddPass(std::make_unique<DirectionLightBillboardPass>(BillboardPassMode::Color));
        AddPass(std::make_unique<PointLightBillboardPass>(BillboardPassMode::Color));
        AddPass(std::make_unique<SpotLightBillboardPass>(BillboardPassMode::Color));
        AddPass(std::make_unique<AudioSourceBillboardPass>(BillboardPassMode::Color));
        AddPass(std::make_unique<AudioListenerBillboardPass>(BillboardPassMode::Color));

        // 2. Entity picking passes (TransparentDepth when enableTransparentPicking, else OpaqueDepth EQUAL)
        AddPass(std::make_unique<CameraBillboardPass>(BillboardPassMode::Entity));
        AddPass(std::make_unique<DirectionLightBillboardPass>(BillboardPassMode::Entity));
        AddPass(std::make_unique<PointLightBillboardPass>(BillboardPassMode::Entity));
        AddPass(std::make_unique<SpotLightBillboardPass>(BillboardPassMode::Entity));
        AddPass(std::make_unique<AudioSourceBillboardPass>(BillboardPassMode::Entity));
        AddPass(std::make_unique<AudioListenerBillboardPass>(BillboardPassMode::Entity));
    }

    bool BillboardPipeline::ShouldExecute(const RenderContext& context) const {
        return true;
    }
}