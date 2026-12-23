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
#include <initializer_list>
#include <memory>
#include <span>
#include <type_traits>
#include <utility>

namespace Syn::UI
{
    template <typename Fn, typename Self, typename R, typename... Args>
    concept UiCallable = !std::is_same_v<std::remove_cvref_t<Fn>, Self> && std::is_invocable_r_v<R, Fn&, Args...>;

    // Non-owning, zero-allocation callable view for synchronous UI body/scope lambdas.
    template <typename Signature>
    class UiFn;

    template <typename R, typename... Args>
    class UiFn<R(Args...)> {
    public:
        constexpr UiFn() noexcept = default;
        constexpr UiFn(std::nullptr_t) noexcept {}

        template <typename Fn>
            requires UiCallable<Fn, UiFn<R(Args...)>, R, Args...>
        UiFn(Fn&& fn) noexcept;

        explicit constexpr operator bool() const noexcept { return _invoke != nullptr; }
        R operator()(Args... args) const;

    private:
        void* _obj = nullptr;
        R (*_invoke)(void*, Args...) = nullptr;
    };

    using UiAction = UiFn<void()>;

    // Zero-allocation read-only view extending std::span<const T> with inline brace-list support.
    template <typename T>
    class UiSpan : public std::span<const T> {
    public:
        using std::span<const T>::span;

        constexpr UiSpan() noexcept = default;
        constexpr UiSpan(std::span<const T> span) noexcept;
        constexpr UiSpan(std::initializer_list<T> list) noexcept;
    };

    // Creates a lightweight onChange callback that updates a field and marks a dirty flag.
    template <typename T>
    auto Bind(T& field, bool& changed);

    template <typename R, typename... Args>
    template <typename Fn>
        requires UiCallable<Fn, UiFn<R(Args...)>, R, Args...>
    UiFn<R(Args...)>::UiFn(Fn&& fn) noexcept
        : _obj(const_cast<void*>(static_cast<const void*>(std::addressof(fn))))
        , _invoke([](void* obj, Args... args) -> R {
            using RawFn = std::remove_reference_t<Fn>;
            return static_cast<R>((*static_cast<RawFn*>(obj))(std::forward<Args>(args)...));
        })
    {}

    template <typename R, typename... Args>
    R UiFn<R(Args...)>::operator()(Args... args) const {
        return _invoke(_obj, std::forward<Args>(args)...);
    }

    template <typename T>
    constexpr UiSpan<T>::UiSpan(std::span<const T> span) noexcept
        : std::span<const T>(span)
    {}

    template <typename T>
    constexpr UiSpan<T>::UiSpan(std::initializer_list<T> list) noexcept
        : std::span<const T>(list.begin(), list.size())
    {}

    template <typename T>
    auto Bind(T& field, bool& changed) {
        return [&field, &changed](T value) {
            field = std::move(value);
            changed = true;
        };
    }
}
