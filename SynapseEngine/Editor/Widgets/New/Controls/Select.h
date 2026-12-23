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
#include "Editor/Localization/Generated/Keys.h"
#include "Editor/Widgets/New/Core/UiCallback.h"
#include "Editor/Widgets/New/Core/UiContext.h"
#include "Editor/Widgets/New/Core/UiText.h"
#include "Editor/Widgets/New/Core/UiTypes.h"
#include <cmath>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

namespace Syn::UI
{
    template <typename T>
    struct SelectOption {
        T value{};
        UiText label{};
        const char* icon = Icon::None;
    };

    template <typename T>
    struct SelectProps {
        std::string_view id{};
        T value{};
        T* bind = nullptr;
        UiSpan<SelectOption<T>> options{};
        float width = 0.0f;
        bool disabled = false;
        UiText tooltip{};
        UiFn<void(T)> onChange{};
    };

    template <typename TId>
    struct SelectPairProps {
        std::string_view id{};
        TId value{};
        TId* bind = nullptr;
        std::span<const std::pair<TId, std::string>> items{};
        bool includeNoneEntry = false;
        TId noneValue{};
        UiText noneLabel = keys.common.none;
        float width = 0.0f;
        bool disabled = false;
        UiText tooltip{};
        UiFn<void(TId)> onChange{};
    };

    class SelectWidgetBase {
    protected:
        static bool BeginCombo(std::string_view id, const char* previewIcon, std::string_view previewLabel, float width, bool disabled, bool& outPushedDisabled);
        static bool DrawItem(const char* icon, std::string_view label, bool isSelected);
        static void DrawClippedItems(size_t count, UiFn<void(size_t)> drawIndex);
        static void EndCombo(bool opened, bool pushedDisabled, const UiText& tooltip, WidgetResult& outRes);
    };

    template <typename T>
    class SelectWidget : private SelectWidgetBase {
    public:
        static WidgetResult operator()(const SelectProps<T>& props);

    private:
        static bool ValuesEqual(const T& a, const T& b);
    };

    template <typename TId>
    class SelectPairWidget : private SelectWidgetBase {
    public:
        static WidgetResult operator()(const SelectPairProps<TId>& props);
    };

    template <typename T>
    inline constexpr SelectWidget<T> Select{};

    template <typename TId>
    inline constexpr SelectPairWidget<TId> SelectPair{};

    template <typename T>
    WidgetResult SelectWidget<T>::operator()(const SelectProps<T>& props) {
        WidgetResult res{};
        if (GetContext().Search().IsDryRun()) return res;

        const T currentVal = props.bind ? *props.bind : props.value;

        const char* previewIcon = Icon::None;
        std::string_view previewLabel{};
        for (const auto& opt : props.options) {
            if (ValuesEqual(opt.value, currentVal)) {
                previewIcon = opt.icon;
                previewLabel = opt.label.Resolve();
                break;
            }
        }
        if (previewLabel.empty() && !props.options.empty()) {
            previewIcon = props.options.front().icon;
            previewLabel = props.options.front().label.Resolve();
        }

        bool pushedDisabled = false;
        const bool opened = BeginCombo(props.id, previewIcon, previewLabel, props.width, props.disabled, pushedDisabled);

        T selectedVal = currentVal;
        if (opened) {
            for (const auto& opt : props.options) {
                const bool isSelected = ValuesEqual(opt.value, currentVal);
                if (DrawItem(opt.icon, opt.label.Resolve(), isSelected) && !isSelected) {
                    selectedVal = opt.value;
                    res.changed = true;
                    res.clicked = true;
                }
            }
        }

        EndCombo(opened, pushedDisabled, props.tooltip, res);

        if (res.changed) {
            if (props.bind) *props.bind = selectedVal;
            if (props.onChange) props.onChange(selectedVal);
        }

        return res;
    }

    template <typename T>
    bool SelectWidget<T>::ValuesEqual(const T& a, const T& b) {
        if constexpr (std::is_floating_point_v<T>)
            return std::abs(a - b) < static_cast<T>(1e-4);
        else
            return a == b;
    }

    template <typename TId>
    WidgetResult SelectPairWidget<TId>::operator()(const SelectPairProps<TId>& props) {
        WidgetResult res{};
        if (GetContext().Search().IsDryRun()) return res;

        const TId currentVal = props.bind ? *props.bind : props.value;
        const std::string_view noneText = props.noneLabel.Resolve();

        std::string_view previewLabel = noneText;
        if (!props.includeNoneEntry || currentVal != props.noneValue) {
            for (const auto& item : props.items) {
                if (item.first == currentVal) {
                    previewLabel = item.second;
                    break;
                }
            }
        }

        bool pushedDisabled = false;
        const bool opened = BeginCombo(props.id, Icon::None, previewLabel, props.width, props.disabled, pushedDisabled);

        TId selectedVal = currentVal;
        if (opened) {
            if (props.includeNoneEntry) {
                const bool isNoneSelected = (currentVal == props.noneValue);
                if (DrawItem(Icon::None, noneText, isNoneSelected) && !isNoneSelected) {
                    selectedVal = props.noneValue;
                    res.changed = true;
                    res.clicked = true;
                }
            }

            DrawClippedItems(props.items.size(), [&](size_t idx) {
                const auto& item = props.items[idx];
                const bool isSelected = (currentVal == item.first);
                if (DrawItem(Icon::None, item.second, isSelected) && !isSelected) {
                    selectedVal = item.first;
                    res.changed = true;
                    res.clicked = true;
                }
            });
        }

        EndCombo(opened, pushedDisabled, props.tooltip, res);

        if (res.changed) {
            if (props.bind) *props.bind = selectedVal;
            if (props.onChange) props.onChange(selectedVal);
        }

        return res;
    }
}
