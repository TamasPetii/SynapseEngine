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

namespace Syn {
    enum class SYN_API SsaoBlurAxis {
        Horizontal,
        Vertical
    };

    class SYN_API SsaoBlurPass : public ComputePass {
    public:
        explicit SsaoBlurPass(SsaoBlurAxis axis) : _axis(axis) {}

        std::string GetName() const override {
            return _axis == SsaoBlurAxis::Horizontal ? "SsaoBlurPass_H" : "SsaoBlurPass_V";
        }
        std::string GetGroup() const override { return PassGroupNames::SsaoPasses; }

        void Initialize() override;
    protected:
        bool ShouldExecute(const RenderContext& context) const override;
        void PrepareFrame(const RenderContext& context) override;
        void PushConstants(const RenderContext& context) override;
        void BindDescriptors(const RenderContext& context) override;
        void Dispatch(const RenderContext& context) override;
    private:
        SsaoBlurAxis _axis;
    };
}
