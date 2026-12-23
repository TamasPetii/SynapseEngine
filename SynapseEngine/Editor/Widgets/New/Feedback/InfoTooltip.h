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
#include "Editor/Widgets/New/Core/UiCallback.h"
#include "Editor/Widgets/New/Core/UiText.h"
#include "Editor/Widgets/New/Core/UiTypes.h"

namespace Syn::UI
{
    struct InfoTooltipProps {
        UiText title{};
        UiText subtitle{};
        TextTone titleTone = TextTone::Primary;
        ImVec2 minSize = ImVec2(0.0f, 0.0f);
        ImVec2 maxSize = ImVec2(0.0f, 0.0f);
    };

    struct TooltipRowProps {
        UiText label{};
        UiText value{};
        bool highlight = false;
        bool mono = true;
        int indent = 0;
        TextTone valueTone = TextTone::Secondary;
    };

    struct TooltipPairRowProps {
        UiText leftLabel{};
        UiText leftValue{};
        UiText rightLabel{};
        UiText rightValue{};
    };

    class TooltipTable {
    public:
        void Row(const TooltipRowProps& props);
        void PairRow(const TooltipPairRowProps& props);
    };

    class TooltipScope {
    public:
        void Section(UiFn<void(TooltipTable&)> tableBody);
        void FourColumnSection(UiFn<void(TooltipTable&)> tableBody);
        void Text(const UiText& text, TextTone tone = TextTone::Secondary);
        void MonoBlock(const UiText& text, float wrapWidth = 510.0f);
        void Footer(const UiText& text);

    private:
        void RenderSectionTable(int columns, UiFn<void(TooltipTable&)> tableBody);

        int _sectionIndex = 0;
    };

    class InfoTooltipWidget {
    public:
        static void operator()(const InfoTooltipProps& props, UiFn<void(TooltipScope&)> body);

    private:
        static bool Begin(const InfoTooltipProps& props);
        static void End(bool opened);
    };

    inline constexpr InfoTooltipWidget InfoTooltip{};
}
