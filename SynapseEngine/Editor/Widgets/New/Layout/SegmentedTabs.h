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
#include "Editor/Widgets/New/Controls/Button.h"
#include "Editor/Widgets/New/Core/UiCallback.h"
#include "Editor/Widgets/New/Core/UiContext.h"
#include "Editor/Widgets/New/Core/UiText.h"
#include "Editor/Widgets/New/Core/UiTypes.h"
#include <imgui.h>
#include <string_view>

namespace Syn::UI
{
    template <typename T>
    struct SegmentedTabOption {
        T value{};
        UiText label{};
        const char* icon = Icon::None;
        bool disabled = false;
    };

    template <typename T>
    struct SegmentedTabsProps {
        std::string_view id{};
        T value{};
        float height = 32.0f;
        UiSpan<SegmentedTabOption<T>> options{};
        UiFn<void(T)> onChange{};
    };

    class SegmentedTabsBase {
    protected:
        static float ComputeTabWidth(size_t count);
    };

    template <typename T>
    class SegmentedTabsWidget : private SegmentedTabsBase {
    public:
        static bool operator()(const SegmentedTabsProps<T>& props);
    };

    template <typename T>
    inline constexpr SegmentedTabsWidget<T> SegmentedTabs{};

    template <typename T>
    bool SegmentedTabsWidget<T>::operator()(const SegmentedTabsProps<T>& props) {
        if (GetContext().Search().IsDryRun() || props.options.empty()) return false;

        const float tabW = ComputeTabWidth(props.options.size());
        bool changed = false;
        T nextVal = props.value;

        if (!props.id.empty()) ImGui::PushID(props.id.data(), props.id.data() + props.id.size());
        else ImGui::PushID("##SegTabs");

        for (size_t i = 0; i < props.options.size(); ++i) {
            if (i > 0) ImGui::SameLine();

            const auto& opt = props.options[i];
            const bool active = (opt.value == props.value);

            ImGui::PushID(static_cast<int>(i));
            const auto res = ToggleButton({
                .label    = opt.label,
                .icon     = opt.icon,
                .active   = active,
                .disabled = opt.disabled,
                .width    = tabW,
                .height   = props.height,
            });
            ImGui::PopID();

            if (res.clicked && !active) {
                nextVal = opt.value;
                changed = true;
            }
        }

        ImGui::PopID();

        if (changed && props.onChange) props.onChange(nextVal);
        return changed;
    }
}
