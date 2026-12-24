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

#pragma once
#include "Engine/SynApi.h"
#include "Engine/Render/Passes/ComputePass.h"
#include <array>

namespace Syn {
    class SYN_API GeometryHizLinearPreparePass : public ComputePass {
    public:
        std::string GetName() const override { return "GeometryHizLinearPreparePass"; }
        std::string GetGroup() const override { return PassGroupNames::HizPasses; }
        void Initialize() override;
    protected:
		bool ShouldExecute(const RenderContext& context) const override;
        void PrepareFrame(const RenderContext& context) override;
        void BindDescriptors(const RenderContext& context) override;
        void PushConstants(const RenderContext& context) override;
        void Dispatch(const RenderContext& context) override;
    private:
        std::array<uint32_t, 2> _shaderProgramIds{ UINT32_MAX, UINT32_MAX };
        std::array<Vk::ShaderProgram*, 2> _shaderPrograms{ nullptr, nullptr };
        bool _useOpaqueOnly = false;
    };
}