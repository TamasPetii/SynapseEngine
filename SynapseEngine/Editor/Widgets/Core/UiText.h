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
#include "Editor/Localization/LanguageManager.h"
#include "Editor/Localization/TextKey.h"
#include <format>
#include <string>
#include <string_view>

namespace Syn::UI
{
    struct UiText {
        TextKey key{};
        std::string owned{};
        bool isRaw = false;

        UiText() = default;
        UiText(TextKey k) noexcept : key(k), isRaw(false) {}

        bool IsEmpty() const noexcept;
        std::string_view Resolve() const;
        std::string_view StableId() const noexcept;
        std::string ToImGuiLabel(std::string_view explicitId = {}) const;
    };

    UiText Raw(const char* text);
    UiText Raw(std::string_view text);
    UiText Raw(std::string&& text);

    template <typename... Args>
    UiText Fmt(TextKey key, Args&&... args);

    template <typename... Args>
    UiText Fmt(TextKey key, Args&&... args) {
        UiText t;
        t.key = key;
        t.isRaw = true;
        t.owned = std::vformat(LanguageManager::Instance().Get(key), std::make_format_args(args...));
        return t;
    }
}
