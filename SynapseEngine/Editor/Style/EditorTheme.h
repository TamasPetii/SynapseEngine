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
#include <string>

namespace Syn::UI {

    struct ThemePalette {
        // Deep obsidian / dark graphite elevation ramp (Qt Dark Fusion inspired)
        ImVec4 bgDeepest        = ImVec4(0.031f, 0.035f, 0.043f, 1.00f); // #08090B - Dockspace gutter, menu bar, titlebar
        ImVec4 bgInset          = ImVec4(0.041f, 0.045f, 0.056f, 1.00f); // #0A0B0E - Recessed inputs, tables, trees, logs
        ImVec4 bgWindow         = ImVec4(0.051f, 0.055f, 0.068f, 1.00f); // #0D0E11 - Docked window background
        ImVec4 bgSurface        = ImVec4(0.069f, 0.075f, 0.092f, 1.00f); // #121317 - Uniform elevated card surface
        ImVec4 bgSurfaceHover   = ImVec4(0.098f, 0.108f, 0.133f, 1.00f); // #191B22 - Hovered card / item
        ImVec4 bgHeaderTop      = ImVec4(0.114f, 0.125f, 0.153f, 1.00f); // #1D2027 - Beveled header / button top
        ImVec4 bgHeaderBot      = ImVec4(0.086f, 0.094f, 0.116f, 1.00f); // #16181E - Beveled header / button bottom
        ImVec4 bgHeaderHoverTop = ImVec4(0.149f, 0.165f, 0.200f, 1.00f); // #262A33 - Hovered header top
        ImVec4 bgHeaderHoverBot = ImVec4(0.118f, 0.129f, 0.157f, 1.00f); // #1E2128 - Hovered header bottom
        ImVec4 bgControl        = ImVec4(0.114f, 0.125f, 0.153f, 1.00f); // #1D2027 - Buttons, combos
        ImVec4 bgControlHover   = ImVec4(0.153f, 0.169f, 0.204f, 1.00f); // #272B34 - Hovered buttons, combos
        ImVec4 bgControlActive  = ImVec4(0.086f, 0.094f, 0.118f, 1.00f); // #16181E - Pressed buttons
        ImVec4 bgPopup          = ImVec4(0.078f, 0.086f, 0.106f, 0.98f); // #14161B - Popups & menus
        ImVec4 bgFloating       = ImVec4(0.059f, 0.067f, 0.082f, 0.92f); // #0F1115 - Viewport floating toolbars
        ImVec4 bgTableRowAlt    = ImVec4(1.000f, 1.000f, 1.000f, 0.018f);

        // Depth, lighting, and borders
        ImVec4 borderDark       = ImVec4(0.016f, 0.018f, 0.024f, 0.95f); // Deep crisp outer Qt shadow border
        ImVec4 borderControl    = ImVec4(0.240f, 0.260f, 0.310f, 0.58f); // Control frame hover / active outline
        ImVec4 borderSubtle     = ImVec4(1.000f, 1.000f, 1.000f, 0.075f); // Rim highlight on dark surfaces
        ImVec4 highlightTop     = ImVec4(1.000f, 1.000f, 1.000f, 0.080f); // 1px Qt top bevel specular
        ImVec4 innerShadowTop   = ImVec4(0.000f, 0.000f, 0.000f, 0.450f); // Recessed well top shadow
        ImVec4 separatorDark    = ImVec4(0.016f, 0.018f, 0.024f, 0.95f); // Etched separator top
        ImVec4 separatorLight   = ImVec4(1.000f, 1.000f, 1.000f, 0.045f); // Etched separator bottom

        // Typography
        ImVec4 textPrimary      = ImVec4(0.905f, 0.918f, 0.940f, 1.00f);
        ImVec4 textSecondary    = ImVec4(0.640f, 0.670f, 0.725f, 1.00f);
        ImVec4 textMuted        = ImVec4(0.435f, 0.465f, 0.520f, 1.00f);

        // Accent (refined studio steel-blue)
        ImVec4 accent           = ImVec4(0.275f, 0.505f, 0.825f, 1.00f);
        ImVec4 accentHover      = ImVec4(0.340f, 0.575f, 0.895f, 1.00f);
        ImVec4 accentActive     = ImVec4(0.215f, 0.430f, 0.735f, 1.00f);
        ImVec4 accentSoft       = ImVec4(0.275f, 0.505f, 0.825f, 0.22f);
        ImVec4 accentBorder     = ImVec4(0.365f, 0.595f, 0.905f, 0.85f);
        ImVec4 accentText       = ImVec4(0.550f, 0.725f, 0.950f, 1.00f);

        // Muted studio axis tones (X / Y / Z)
        ImVec4 axisX            = ImVec4(0.745f, 0.270f, 0.295f, 1.00f);
        ImVec4 axisXHover       = ImVec4(0.840f, 0.345f, 0.365f, 1.00f);
        ImVec4 axisY            = ImVec4(0.295f, 0.610f, 0.330f, 1.00f);
        ImVec4 axisYHover       = ImVec4(0.370f, 0.705f, 0.405f, 1.00f);
        ImVec4 axisZ            = ImVec4(0.275f, 0.495f, 0.770f, 1.00f);
        ImVec4 axisZHover       = ImVec4(0.350f, 0.580f, 0.860f, 1.00f);

        // Semantic status colors (Logs, Profiler, Simulation)
        ImVec4 success          = ImVec4(0.345f, 0.730f, 0.440f, 1.00f);
        ImVec4 warning          = ImVec4(0.875f, 0.680f, 0.265f, 1.00f);
        ImVec4 error            = ImVec4(0.865f, 0.335f, 0.340f, 1.00f);
        ImVec4 critical         = ImVec4(0.940f, 0.240f, 0.270f, 1.00f);
    };

    struct ThemeMetrics {
        float cardRounding      = 6.0f;
        float controlRounding   = 4.0f;
        float insetRounding     = 5.0f;
        float floatingRounding  = 7.0f;
        float popupRounding     = 6.0f;
        float cardHeaderHeight  = 34.0f;
        float shadowSpread      = 5.0f;
        float shadowOffsetY     = 2.5f;
        ImVec2 cardPadding      = ImVec2(11.0f, 10.0f);
        ImVec2 menuBarPadding   = ImVec2(10.0f, 8.0f);
    };

    struct EditorFonts {
        ImFont* regular         = nullptr;
        ImFont* medium          = nullptr;
        ImFont* semiBold        = nullptr;
        ImFont* mono            = nullptr;
        float baseSize          = 17.0f;
        float monoSize          = 15.5f;
    };

    struct EditorTheme {
        ThemePalette palette;
        ThemeMetrics metrics;
        EditorFonts fonts;
    };

    EditorTheme& GetTheme();

    void ApplyImGuiTheme();
    void LoadEditorFonts(ImGuiIO& io, const std::string& fontDirectory, const std::string& iconFontPath);

    inline ImU32 ToU32(const ImVec4& col) {
        return ImGui::ColorConvertFloat4ToU32(col);
    }

    inline ImVec4 WithAlpha(const ImVec4& col, float alpha) {
        return ImVec4(col.x, col.y, col.z, alpha);
    }

    inline ImU32 WithAlphaU32(const ImVec4& col, float alpha) {
        return ImGui::ColorConvertFloat4ToU32(ImVec4(col.x, col.y, col.z, alpha));
    }

    class ScopedFont {
    public:
        explicit ScopedFont(ImFont* font, float size = 0.0f) : _pushed(font != nullptr) {
            if (_pushed) {
                ImGui::PushFont(font, size);
            }
        }
        ~ScopedFont() {
            if (_pushed) {
                ImGui::PopFont();
            }
        }
        ScopedFont(const ScopedFont&) = delete;
        ScopedFont& operator=(const ScopedFont&) = delete;
    private:
        bool _pushed = false;
    };

}
