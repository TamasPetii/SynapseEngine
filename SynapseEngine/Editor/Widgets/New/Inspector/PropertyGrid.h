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
#include "Editor/Widgets/New/Controls/Color.h"
#include "Editor/Widgets/New/Controls/Numeric.h"
#include "Editor/Widgets/New/Controls/Select.h"
#include "Editor/Widgets/New/Controls/Text.h"
#include "Editor/Widgets/New/Controls/Toggle.h"
#include "Editor/Widgets/New/Core/UiCallback.h"
#include "Editor/Widgets/New/Core/UiText.h"
#include "Editor/Widgets/New/Core/UiTypes.h"
#include <glm/glm.hpp>
#include <string>
#include <string_view>

namespace Syn::UI
{
    struct PropertyGridProps {
        std::string_view id{};
        bool* changed = nullptr;
    };

    struct PropertyCardProps {
        UiText title{};
        std::string_view id{};
        const char* icon = Icon::None;
        bool defaultOpen = true;
        bool collapsible = true;
        bool* open = nullptr;
        bool filterBySearch = true;
        bool* changed = nullptr;
    };

    struct PropertyReadOnlyProps {
        UiText label{};
        UiText value{};
        TextTone tone = TextTone::Primary;
        bool mono = false;
        bool copyable = false;
        UiText tooltip{};
        UiAction onHover{};
    };

    struct PropertyToggleProps {
        UiText label{};
        std::string_view id{};
        bool value = false;
        bool* bind = nullptr;
        bool disabled = false;
        UiText tooltip{};
        UiFn<void(bool)> onChange{};
    };

    struct PropertySliderFloatProps {
        UiText label{};
        std::string_view id{};
        float value = 0.0f;
        float* bind = nullptr;
        float min = 0.0f;
        float max = 1.0f;
        const char* format = "%.3f";
        bool disabled = false;
        UiText tooltip{};
        UiFn<void(float)> onChange{};
        UiAction onActivated{};
        UiFn<void(float)> onDeactivated{};
    };

    struct PropertySliderIntProps {
        UiText label{};
        std::string_view id{};
        int value = 0;
        int* bind = nullptr;
        int min = 0;
        int max = 100;
        const char* format = "%d";
        bool disabled = false;
        UiText tooltip{};
        UiFn<void(int)> onChange{};
        UiAction onActivated{};
        UiFn<void(int)> onDeactivated{};
    };

    struct PropertyDragFloatProps {
        UiText label{};
        std::string_view id{};
        float value = 0.0f;
        float* bind = nullptr;
        float speed = 0.1f;
        float min = 0.0f;
        float max = 0.0f;
        const char* format = "%.3f";
        bool disabled = false;
        UiText tooltip{};
        UiFn<void(float)> onChange{};
        UiAction onActivated{};
        UiFn<void(float)> onDeactivated{};
    };

    struct PropertyDragIntProps {
        UiText label{};
        std::string_view id{};
        int value = 0;
        int* bind = nullptr;
        float speed = 1.0f;
        int min = 0;
        int max = 0;
        const char* format = "%d";
        bool disabled = false;
        UiText tooltip{};
        UiFn<void(int)> onChange{};
        UiAction onActivated{};
        UiFn<void(int)> onDeactivated{};
    };

    struct PropertyDragVec2Props {
        UiText label{};
        std::string_view id{};
        glm::vec2 value{ 0.0f };
        glm::vec2* bind = nullptr;
        float speed = 0.1f;
        float min = 0.0f;
        float max = 0.0f;
        const char* format = "%.3f";
        bool disabled = false;
        UiText tooltip{};
        UiFn<void(glm::vec2)> onChange{};
        UiAction onActivated{};
        UiFn<void(glm::vec2)> onDeactivated{};
    };

    struct PropertyDragVec3Props {
        UiText label{};
        std::string_view id{};
        glm::vec3 value{ 0.0f };
        glm::vec3* bind = nullptr;
        float speed = 0.1f;
        float min = 0.0f;
        float max = 0.0f;
        const char* format = "%.3f";
        bool disabled = false;
        UiText tooltip{};
        UiFn<void(glm::vec3)> onChange{};
        UiAction onActivated{};
        UiFn<void(glm::vec3)> onDeactivated{};
    };

    struct PropertyDragVec4Props {
        UiText label{};
        std::string_view id{};
        glm::vec4 value{ 0.0f };
        glm::vec4* bind = nullptr;
        float speed = 0.1f;
        float min = 0.0f;
        float max = 0.0f;
        const char* format = "%.3f";
        bool disabled = false;
        UiText tooltip{};
        UiFn<void(glm::vec4)> onChange{};
        UiAction onActivated{};
        UiFn<void(glm::vec4)> onDeactivated{};
    };

    struct PropertyVec3Props {
        UiText label{};
        std::string_view id{};
        glm::vec3 value{ 0.0f };
        glm::vec3* bind = nullptr;
        float resetValue = 0.0f;
        float speed = 0.1f;
        const char* format = "%.3f";
        bool disabled = false;
        UiFn<void(glm::vec3)> onChange{};
        UiAction onActivated{};
        UiFn<void(glm::vec3)> onDeactivated{};
    };

    struct PropertyColor3Props {
        UiText label{};
        std::string_view id{};
        glm::vec3 value{ 1.0f };
        glm::vec3* bind = nullptr;
        ImGuiColorEditFlags flags = ImGuiColorEditFlags_None;
        bool disabled = false;
        UiText tooltip{};
        UiFn<void(glm::vec3)> onChange{};
        UiAction onActivated{};
        UiFn<void(glm::vec3)> onDeactivated{};
    };

    struct PropertyColor4Props {
        UiText label{};
        std::string_view id{};
        glm::vec4 value{ 1.0f };
        glm::vec4* bind = nullptr;
        ImGuiColorEditFlags flags = ImGuiColorEditFlags_None;
        bool disabled = false;
        UiText tooltip{};
        UiFn<void(glm::vec4)> onChange{};
        UiAction onActivated{};
        UiFn<void(glm::vec4)> onDeactivated{};
    };

    struct PropertyInputTextProps {
        UiText label{};
        std::string_view id{};
        std::string_view value{};
        std::string* bind = nullptr;
        UiText placeholder{};
        bool readOnly = false;
        bool disabled = false;
        UiFn<void(std::string)> onChange{};
        UiFn<void(std::string)> onSubmit{};
    };

    template <typename T>
    struct PropertySelectProps {
        UiText label{};
        std::string_view id{};
        T value{};
        T* bind = nullptr;
        UiSpan<SelectOption<T>> options{};
        bool disabled = false;
        UiText tooltip{};
        UiFn<void(T)> onChange{};
    };

    template <typename TId>
    struct PropertySelectPairProps {
        UiText label{};
        std::string_view id{};
        TId value{};
        TId* bind = nullptr;
        std::span<const std::pair<TId, std::string>> items{};
        bool includeNoneEntry = false;
        TId noneValue{};
        UiText noneLabel = keys.common.none;
        bool disabled = false;
        UiText tooltip{};
        UiFn<void(TId)> onChange{};
    };

    class PropertyScope {
    public:
        explicit PropertyScope(bool* changed = nullptr) noexcept : _changed(changed) {}

        void Separator();
        void SectionHeader(const UiText& title);
        void Section(const UiText& title, UiAction body);
        void Indent(UiAction body);
        void Disabled(bool disabled, UiAction body);
        void Custom(const UiText& label, UiAction controlBody);

        WidgetResult Mark(WidgetResult res);

        void ReadOnly(const PropertyReadOnlyProps& props);
        WidgetResult Checkbox(const PropertyToggleProps& props);
        WidgetResult ToggleSwitch(const PropertyToggleProps& props);
        WidgetResult SliderFloat(const PropertySliderFloatProps& props);
        WidgetResult SliderInt(const PropertySliderIntProps& props);
        WidgetResult DragFloat(const PropertyDragFloatProps& props);
        WidgetResult DragInt(const PropertyDragIntProps& props);
        WidgetResult DragVec2(const PropertyDragVec2Props& props);
        WidgetResult DragVec3(const PropertyDragVec3Props& props);
        WidgetResult DragVec4(const PropertyDragVec4Props& props);
        WidgetResult Vec3(const PropertyVec3Props& props);
        WidgetResult Color3(const PropertyColor3Props& props);
        WidgetResult Color4(const PropertyColor4Props& props);
        WidgetResult InputText(const PropertyInputTextProps& props);

        template <typename T>
        WidgetResult Select(const PropertySelectProps<T>& props);

        template <typename TId>
        WidgetResult SelectPair(const PropertySelectPairProps<TId>& props);

    private:
        bool BeginRow(const UiText& label, std::string_view extraSearchText = {});

        bool* _changed = nullptr;
    };

    class PropertyGridWidget {
    public:
        static void operator()(UiFn<void(PropertyScope&)> body);
        static void operator()(const PropertyGridProps& props, UiFn<void(PropertyScope&)> body);

    private:
        static bool Begin(const PropertyGridProps& props);
        static void End();
    };

    class PropertyCardWidget {
    public:
        static bool operator()(const PropertyCardProps& props, UiFn<void(PropertyScope&)> body);
    };

    inline constexpr PropertyGridWidget PropertyGrid{};
    inline constexpr PropertyCardWidget PropertyCard{};

    template <typename T>
    WidgetResult PropertyScope::Select(const PropertySelectProps<T>& props) {
        if (!BeginRow(props.label)) return {};

        return Mark(Syn::UI::Select<T>({
            .id       = !props.id.empty() ? props.id : props.label.StableId(),
            .value    = props.value,
            .bind     = props.bind,
            .options  = props.options,
            .disabled = props.disabled,
            .tooltip  = props.tooltip,
            .onChange = props.onChange,
        }));
    }

    template <typename TId>
    WidgetResult PropertyScope::SelectPair(const PropertySelectPairProps<TId>& props) {
        if (!BeginRow(props.label)) return {};

        return Mark(Syn::UI::SelectPair<TId>({
            .id               = !props.id.empty() ? props.id : props.label.StableId(),
            .value            = props.value,
            .bind             = props.bind,
            .items            = props.items,
            .includeNoneEntry = props.includeNoneEntry,
            .noneValue        = props.noneValue,
            .noneLabel        = props.noneLabel,
            .disabled         = props.disabled,
            .tooltip          = props.tooltip,
            .onChange         = props.onChange,
        }));
    }
}
