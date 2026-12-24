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
        // Warm charcoal / dark umber-graphite elevation ramp (zero cold blue cast)
        ImVec4 bgDeepest        = ImVec4(0.036f, 0.035f, 0.033f, 1.00f); // #090908 - Dockspace gutter, titlebar bottom
        ImVec4 bgInset          = ImVec4(0.051f, 0.048f, 0.044f, 1.00f); // #0D0C0B - Recessed inputs, tables, trees, logs
        ImVec4 bgInsetHover     = ImVec4(0.086f, 0.080f, 0.073f, 1.00f); // #161412 - Hovered recessed inputs / tracks
        ImVec4 bgInsetActive    = ImVec4(0.114f, 0.105f, 0.095f, 1.00f); // #1D1A18 - Active recessed inputs
        ImVec4 bgWindow         = ImVec4(0.067f, 0.063f, 0.057f, 1.00f); // #11100E - Docked window background
        ImVec4 bgSurface        = ImVec4(0.090f, 0.084f, 0.076f, 1.00f); // #171513 - Uniform elevated card surface
        ImVec4 bgSurfaceHover   = ImVec4(0.125f, 0.116f, 0.106f, 1.00f); // #201E1B - Hovered card / item
        ImVec4 bgHeaderTop      = ImVec4(0.138f, 0.127f, 0.115f, 1.00f); // #23201D - Beveled header / button top
        ImVec4 bgHeaderBot      = ImVec4(0.106f, 0.098f, 0.089f, 1.00f); // #1B1916 - Beveled header / button bottom
        ImVec4 bgHeaderHoverTop = ImVec4(0.176f, 0.162f, 0.146f, 1.00f); // #2D2925 - Hovered header top
        ImVec4 bgHeaderHoverBot = ImVec4(0.138f, 0.127f, 0.115f, 1.00f); // #23201D - Hovered header bottom
        ImVec4 bgControl        = ImVec4(0.134f, 0.123f, 0.111f, 1.00f); // #221F1C - Buttons, combos
        ImVec4 bgControlHover   = ImVec4(0.180f, 0.166f, 0.150f, 1.00f); // #2E2A26 - Hovered buttons, combos
        ImVec4 bgControlActive  = ImVec4(0.098f, 0.090f, 0.082f, 1.00f); // #191715 - Pressed buttons
        ImVec4 bgPopup          = ImVec4(0.086f, 0.080f, 0.073f, 0.98f); // #161412 - Popups & menus
        ImVec4 bgFloating       = ImVec4(0.075f, 0.069f, 0.063f, 0.93f); // #131110 - Viewport floating toolbars
        ImVec4 bgTableRowAlt    = ImVec4(1.000f, 0.975f, 0.945f, 0.018f);

        // Depth, lighting, and borders
        ImVec4 borderDark       = ImVec4(0.020f, 0.018f, 0.016f, 0.95f); // Deep crisp outer shadow border
        ImVec4 borderControl    = ImVec4(0.320f, 0.298f, 0.275f, 0.56f); // Warm stone control hover / active outline
        ImVec4 borderSubtle     = ImVec4(1.000f, 0.965f, 0.925f, 0.075f); // Subtle warm rim highlight on dark surfaces
        ImVec4 highlightTop     = ImVec4(1.000f, 0.970f, 0.930f, 0.075f); // 1px top bevel specular
        ImVec4 innerShadowTop   = ImVec4(0.000f, 0.000f, 0.000f, 0.450f); // Recessed well top shadow
        ImVec4 separatorDark    = ImVec4(0.020f, 0.018f, 0.016f, 0.95f); // Etched separator top
        ImVec4 separatorLight   = ImVec4(1.000f, 0.965f, 0.925f, 0.045f); // Etched separator bottom

        // Typography (warm off-white / warm ash greys)
        ImVec4 textPrimary      = ImVec4(0.925f, 0.916f, 0.902f, 1.00f);
        ImVec4 textSecondary    = ImVec4(0.680f, 0.662f, 0.638f, 1.00f);
        ImVec4 textMuted        = ImVec4(0.465f, 0.448f, 0.428f, 1.00f);

        // Accent (crisp restrained studio blue, used strictly on active highlights)
        ImVec4 accent           = ImVec4(0.310f, 0.520f, 0.855f, 1.00f);
        ImVec4 accentHover      = ImVec4(0.385f, 0.585f, 0.910f, 1.00f);
        ImVec4 accentActive     = ImVec4(0.245f, 0.445f, 0.765f, 1.00f);
        ImVec4 accentSoft       = ImVec4(0.310f, 0.520f, 0.855f, 0.19f);
        ImVec4 accentBorder     = ImVec4(0.395f, 0.600f, 0.915f, 0.82f);
        ImVec4 accentText       = ImVec4(0.580f, 0.740f, 0.955f, 1.00f);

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
