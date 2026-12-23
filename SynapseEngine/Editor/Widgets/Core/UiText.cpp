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

#include "UiText.h"
#include <utility>

namespace Syn::UI
{
    bool UiText::IsEmpty() const noexcept {
        return isRaw ? owned.empty() : key.IsEmpty();
    }

    std::string_view UiText::Resolve() const {
        if (isRaw) return owned;
        return LanguageManager::Instance().Get(key);
    }

    std::string_view UiText::StableId() const noexcept {
        return !key.IsEmpty() ? key.id : std::string_view(owned);
    }

    std::string UiText::ToImGuiLabel(std::string_view explicitId) const {
        const std::string_view text = Resolve();
        const std::string_view id = !explicitId.empty() ? explicitId : StableId();

        std::string result;
        result.reserve(text.size() + 3 + id.size());
        result.append(text);

        if (!id.empty()) {
            result.append("###");
            result.append(id);
        }

        return result;
    }

    UiText Raw(const char* text) {
        return Raw(text ? std::string_view(text) : std::string_view{});
    }

    UiText Raw(std::string_view text) {
        UiText t;
        t.owned.assign(text);
        t.isRaw = true;
        return t;
    }

    UiText Raw(std::string&& text) {
        UiText t;
        t.owned = std::move(text);
        t.isRaw = true;
        return t;
    }
}
