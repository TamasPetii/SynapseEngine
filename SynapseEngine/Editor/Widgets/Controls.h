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
#include <imgui.h>
#include <cstddef>
#include <string>
#include <string_view>

namespace Syn::UI {

    // Truncates text with "..." so it fits cleanly inside maxWidth pixels for the active font.
    std::string EllipsizeText(std::string_view text, float maxWidth);

    // Qt-style recessed checkbox with beveled active fill and anti-aliased checkmark.
    bool Checkbox(const char* label, bool* value);

    // Sleek pill toggle switch with subtle elevated thumb.
    bool ToggleSwitch(const char* label, bool* value);

    // Modern Qt/Blender-style recessed fill slider for floats (preserves native Ctrl+Click text input).
    bool SliderFloat(const char* label, float* value, float vMin, float vMax, const char* format = "%.3f");

    // Modern Qt/Blender-style recessed fill slider for ints (preserves native Ctrl+Click text input).
    bool SliderInt(const char* label, int* value, int vMin, int vMax, const char* format = "%d");

    // Qt-style beveled push button (subtle gradient + 1px top highlight + crisp border).
    bool BeveledButton(const char* label, const ImVec2& size = ImVec2(0.0f, 0.0f), bool primary = false);

    // Clean toolbar icon button with soft rounded hover pill and optional active accent tint.
    bool IconButton(const char* id,
                    const char* icon,
                    const char* tooltip = nullptr,
                    bool active = false,
                    const ImVec2& size = ImVec2(0.0f, 0.0f),
                    const ImVec4* customIconColor = nullptr);

    // Unified recessed search bar with embedded search icon and quick-clear button.
    bool SearchInput(const char* id, const char* hint, char* buffer, size_t bufferSize, float width = -1.0f);

    // Sleek recessed track + rounded beveled gradient progress bar.
    void ProgressBar(float fraction,
                     const ImVec2& size = ImVec2(-1.0f, 16.0f),
                     const ImVec4* fillColor = nullptr,
                     const char* overlay = nullptr);

}
