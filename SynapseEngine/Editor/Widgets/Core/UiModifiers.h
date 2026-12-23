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
#include "UiCallback.h"
#include "UiContext.h"
#include "UiText.h"
#include "UiTypes.h"
#include <cstddef>
#include <cstdint>
#include <imgui.h>
#include <string_view>

namespace Syn::UI
{
    void Space(float pixels = -1.0f);
    void Divider();
    void SameLine(float spacing = -1.0f);
    void FillWidth();
    void Group(UiAction body);
    void Bullet(TextTone tone = TextTone::Primary);
    void TextWrap(float maxWidthEm, UiAction body);
    void Tooltip(UiAction body);
    void SectionHeader(const UiText& title);
    void OpenPopup(std::string_view id);
    void CopyToClipboard(std::string_view text, std::string_view feedbackId = {});
    void ShowItemTooltip(const UiText& tooltip);

    void Disabled(bool disabled, UiAction body);
    void WithExpandCommand(ExpandCommand cmd, UiAction body);
    void WithSearchFilter(const UiSearchFilter& filter, UiAction body);
    void PushId(std::string_view id, UiAction body);
    void PushId(int id, UiAction body);
    void PushId(uint64_t id, UiAction body);
    void OnHover(UiAction tooltipBody);
    void OnEmptySpaceClick(UiAction onClick);
    void OnWindowShortcut(ImGuiKey key, UiAction onPress);
    void ClippedList(int itemCount, float itemHeight, float rowSpacing, UiFn<void(int)> drawRow);
    void ScrollChild(std::string_view id, ImVec2 size, UiAction body);
    void DragDropSource(std::string_view type, const void* payload, size_t size, UiAction previewBody = {});
    void AcceptDragDropPayload(std::string_view type, UiFn<void(const void*, size_t)> onDrop);
    void DragDropTarget(std::string_view type, UiFn<void(const void*, size_t)> onDrop);
    float RemainingWidth(float reserveRight = 0.0f, float minWidth = 0.0f);
    float RemainingHeight(float bottomMargin = 12.0f, float minHeight = 80.0f);
    float FrameHeight();
}
