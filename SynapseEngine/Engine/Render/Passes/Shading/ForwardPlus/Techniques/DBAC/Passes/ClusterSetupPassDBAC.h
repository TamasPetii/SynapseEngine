#pragma once
#include "Engine/Render/Passes/ComputePass.h"
#include <array>

namespace Syn {
    class SYN_API ClusterSetupPassDBAC : public ComputePass {
    public:
        void Initialize() override;
        std::string GetName() const override { return "ClusterSetupPassDBAC"; }
        std::string GetGroup() const override { return PassGroupNames::ForwardPlusClusterPasses; }
    protected:
        void PrepareFrame(const RenderContext& context) override;
        void PushConstants(const RenderContext& context) override;
        void Dispatch(const RenderContext& context) override;
    private:
        std::array<uint32_t, 2> _shaderProgramIds{ UINT32_MAX, UINT32_MAX };
        std::array<Vk::ShaderProgram*, 2> _shaderPrograms{ nullptr, nullptr };
    };
}