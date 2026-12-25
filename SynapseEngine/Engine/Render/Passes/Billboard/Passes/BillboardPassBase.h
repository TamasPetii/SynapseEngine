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
#include "Engine/Render/Passes/GraphicsPass.h"
#include <string>

namespace Syn {
    enum class SYN_API BillboardPassMode {
        Color,
        Entity
    };

    class SYN_API BillboardPassBase : public GraphicsPass {
    public:
        explicit BillboardPassBase(BillboardPassMode mode) : _mode(mode) {}
        std::string GetGroup() const override { return PassGroupNames::BillboardPasses; }
    protected:
        void InitializeBillboard(const std::string& baseProgramName, const std::string& iconRelPath);
        void PrepareBillboardFrame(const RenderContext& context);
        void BindDescriptors(const RenderContext& context) override;
        std::string MakePassName(const char* baseName) const;

        BillboardPassMode _mode;
        uint32_t _iconTexture = UINT32_MAX;
    };
}
