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

#include "EditorTheme.h"
#include <IconsFontAwesome5.h>
#include <filesystem>
#include <vector>

namespace Syn::UI {

    namespace {
        std::string FindFirstExistingFont(const std::vector<std::string>& candidates) {
            std::error_code ec;
            for (const auto& path : candidates) {
                if (!path.empty() && std::filesystem::exists(path, ec) && std::filesystem::is_regular_file(path, ec)) {
                    return path;
                }
            }
            return {};
        }

        void MergeFontAwesome(ImGuiIO& io, const std::string& iconFontPath, float iconSize) {
            std::error_code ec;
            if (iconFontPath.empty() || !std::filesystem::exists(iconFontPath, ec)) {
                return;
            }

            static const ImWchar iconRanges[] = { ICON_MIN_FA, ICON_MAX_16_FA, 0 };
            ImFontConfig cfg;
            cfg.MergeMode = true;
            cfg.PixelSnapH = true;
            cfg.GlyphMinAdvanceX = iconSize * 0.95f;
            cfg.GlyphOffset = ImVec2(0.0f, 1.0f);

            io.Fonts->AddFontFromFileTTF(iconFontPath.c_str(), iconSize, &cfg, iconRanges);
        }

        ImFont* LoadFontWithIcons(ImGuiIO& io, const std::string& path, float size, const std::string& iconFontPath, float iconSize) {
            ImFontConfig cfg;
            cfg.OversampleH = 2;
            cfg.OversampleV = 2;
            cfg.PixelSnapH = true;

            ImFont* font = nullptr;
            if (!path.empty()) {
                font = io.Fonts->AddFontFromFileTTF(path.c_str(), size, &cfg);
            }
            if (!font) {
                ImFontConfig defaultCfg;
                defaultCfg.SizePixels = size;
                font = io.Fonts->AddFontDefault(&defaultCfg);
            }

            MergeFontAwesome(io, iconFontPath, iconSize);
            return font;
        }
    }

    EditorTheme& GetTheme() {
        static EditorTheme s_theme;
        return s_theme;
    }

    void LoadEditorFonts(ImGuiIO& io, const std::string& fontDirectory, const std::string& iconFontPath) {
        auto& fonts = GetTheme().fonts;
        const std::filesystem::path dir(fontDirectory);

        // Cross-platform project fonts first (supports both official Inter & Google Fonts static filenames)
        const std::string regularPath = FindFirstExistingFont({
            (dir / "Inter-Regular.ttf").string(),
            (dir / "Inter_18pt-Regular.ttf").string(),
            (dir / "Inter_24pt-Regular.ttf").string(),
            (dir / "Inter-Medium.ttf").string(),
            (dir / "Inter_18pt-Medium.ttf").string(),
            (dir / "Roboto-Regular.ttf").string(),
            "C:/Windows/Fonts/segoeui.ttf",
            "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
        });

        const std::string mediumPath = FindFirstExistingFont({
            (dir / "Inter-Medium.ttf").string(),
            (dir / "Inter_18pt-Medium.ttf").string(),
            (dir / "Inter_24pt-Medium.ttf").string(),
            regularPath
        });

        const std::string semiBoldPath = FindFirstExistingFont({
            (dir / "Inter-SemiBold.ttf").string(),
            (dir / "Inter_18pt-SemiBold.ttf").string(),
            (dir / "Inter_24pt-SemiBold.ttf").string(),
            (dir / "Inter-Bold.ttf").string(),
            (dir / "Inter_18pt-Bold.ttf").string(),
            (dir / "Roboto-Medium.ttf").string(),
            "C:/Windows/Fonts/seguisb.ttf",
            "C:/Windows/Fonts/segoeuib.ttf",
            "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
            regularPath
        });

        const std::string monoPath = FindFirstExistingFont({
            (dir / "JetBrainsMono-Regular.ttf").string(),
            (dir / "JetBrainsMono-Medium.ttf").string(),
            (dir / "CascadiaMono.ttf").string(),
            "C:/Windows/Fonts/consola.ttf",
            "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
            regularPath
        });

        const float uiIconSize = fonts.baseSize - 2.0f;
        const float monoIconSize = fonts.monoSize - 1.5f;

        fonts.regular  = LoadFontWithIcons(io, regularPath, fonts.baseSize, iconFontPath, uiIconSize);
        fonts.medium   = LoadFontWithIcons(io, mediumPath, fonts.baseSize, iconFontPath, uiIconSize);
        fonts.semiBold = LoadFontWithIcons(io, semiBoldPath, fonts.baseSize, iconFontPath, uiIconSize);
        fonts.mono     = LoadFontWithIcons(io, monoPath, fonts.monoSize, iconFontPath, monoIconSize);

        io.FontDefault = fonts.regular;
    }

    void ApplyImGuiTheme() {
        const auto& theme = GetTheme();
        const auto& p = theme.palette;
        const auto& m = theme.metrics;

        ImGuiStyle& style = ImGui::GetStyle();
        ImVec4* colors = style.Colors;

        // Metrics & Geometry (Deep Qt Dark Fusion: crisp dark borders, readable spacing, soft rounding)
        style.WindowPadding             = ImVec2(9.0f, 9.0f);
        style.FramePadding              = ImVec2(8.0f, 5.0f);
        style.CellPadding               = ImVec2(6.0f, 4.0f);
        style.ItemSpacing               = ImVec2(8.0f, 6.0f);
        style.ItemInnerSpacing          = ImVec2(6.0f, 4.0f);
        style.TouchExtraPadding         = ImVec2(0.0f, 0.0f);
        style.IndentSpacing             = 16.0f;
        style.ScrollbarSize             = 12.0f;
        style.GrabMinSize               = 10.0f;

        style.WindowBorderSize          = 1.0f;
        style.ChildBorderSize           = 1.0f;
        style.PopupBorderSize           = 1.0f;
        style.FrameBorderSize           = 1.0f;
        style.TabBorderSize             = 0.0f;
        style.TabBarBorderSize          = 1.0f;
        style.TabBarOverlineSize        = 2.0f;
        style.DockingSeparatorSize      = 3.0f;
        style.SeparatorTextBorderSize   = 1.0f;
        style.SeparatorTextPadding      = ImVec2(12.0f, 4.0f);

        style.WindowRounding            = 4.0f;
        style.ChildRounding             = m.cardRounding;
        style.FrameRounding             = m.controlRounding;
        style.PopupRounding             = 8.0f;
        style.ScrollbarRounding         = 8.0f;
        style.GrabRounding              = 3.0f;
        style.TabRounding               = 4.0f;
        style.LogSliderDeadzone         = 4.0f;

        style.WindowMenuButtonPosition  = ImGuiDir_Right;
        style.ColorButtonPosition       = ImGuiDir_Right;
        style.ButtonTextAlign           = ImVec2(0.5f, 0.5f);
        style.SelectableTextAlign       = ImVec2(0.0f, 0.5f);

        style.TreeLinesFlags            = ImGuiTreeNodeFlags_DrawLinesToNodes;
        style.TreeLinesSize             = 1.0f;
        style.TreeLinesRounding         = 3.0f;

        // Text
        colors[ImGuiCol_Text]                       = p.textPrimary;
        colors[ImGuiCol_TextDisabled]               = p.textMuted;
        colors[ImGuiCol_TextSelectedBg]             = WithAlpha(p.accent, 0.35f);

        // Backgrounds
        colors[ImGuiCol_WindowBg]                   = p.bgWindow;
        colors[ImGuiCol_ChildBg]                    = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
        colors[ImGuiCol_PopupBg]                    = p.bgPopup;
        colors[ImGuiCol_MenuBarBg]                  = p.bgDeepest;

        // Borders (crisp subtle rim for popups, dropdowns, combos, and dock menus)
        colors[ImGuiCol_Border]                     = ImVec4(0.185f, 0.200f, 0.240f, 0.72f);
        colors[ImGuiCol_BorderShadow]               = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);

        // Recessed Inputs & Frames
        colors[ImGuiCol_FrameBg]                    = p.bgInset;
        colors[ImGuiCol_FrameBgHovered]             = ImVec4(0.075f, 0.082f, 0.100f, 1.00f);
        colors[ImGuiCol_FrameBgActive]              = ImVec4(0.098f, 0.110f, 0.135f, 1.00f);

        // Title Bars
        colors[ImGuiCol_TitleBg]                    = p.bgDeepest;
        colors[ImGuiCol_TitleBgActive]              = p.bgDeepest;
        colors[ImGuiCol_TitleBgCollapsed]           = p.bgDeepest;

        // Scrollbars (sleek obsidian track)
        colors[ImGuiCol_ScrollbarBg]                = ImVec4(0.035f, 0.038f, 0.046f, 0.65f);
        colors[ImGuiCol_ScrollbarGrab]              = ImVec4(0.200f, 0.218f, 0.258f, 0.85f);
        colors[ImGuiCol_ScrollbarGrabHovered]       = ImVec4(0.275f, 0.300f, 0.350f, 0.95f);
        colors[ImGuiCol_ScrollbarGrabActive]        = p.accent;

        // Interactive Controls
        colors[ImGuiCol_CheckMark]                  = p.accentHover;
        colors[ImGuiCol_SliderGrab]                 = p.accent;
        colors[ImGuiCol_SliderGrabActive]           = p.accentHover;

        colors[ImGuiCol_Button]                     = p.bgControl;
        colors[ImGuiCol_ButtonHovered]              = p.bgControlHover;
        colors[ImGuiCol_ButtonActive]               = p.bgControlActive;

        // Headers / Selectables / TreeNodes
        colors[ImGuiCol_Header]                     = p.accentSoft;
        colors[ImGuiCol_HeaderHovered]              = WithAlpha(p.accent, 0.30f);
        colors[ImGuiCol_HeaderActive]               = WithAlpha(p.accent, 0.44f);

        // Separators & Tree Lines
        colors[ImGuiCol_Separator]                  = p.borderDark;
        colors[ImGuiCol_SeparatorHovered]           = p.accent;
        colors[ImGuiCol_SeparatorActive]            = p.accentHover;
        colors[ImGuiCol_TreeLines]                  = ImVec4(0.235f, 0.258f, 0.305f, 0.55f);

        // Resize Grips
        colors[ImGuiCol_ResizeGrip]                 = WithAlpha(p.textMuted, 0.22f);
        colors[ImGuiCol_ResizeGripHovered]          = WithAlpha(p.accent, 0.70f);
        colors[ImGuiCol_ResizeGripActive]           = p.accentHover;

        // Tabs (deep dark tab strip, active tab blends cleanly into window background)
        colors[ImGuiCol_Tab]                        = ImVec4(0.045f, 0.049f, 0.060f, 1.00f);
        colors[ImGuiCol_TabHovered]                 = ImVec4(0.115f, 0.125f, 0.152f, 1.00f);
        colors[ImGuiCol_TabSelected]                = p.bgWindow;
        colors[ImGuiCol_TabSelectedOverline]        = p.accent;
        colors[ImGuiCol_TabDimmed]                  = ImVec4(0.040f, 0.044f, 0.054f, 1.00f);
        colors[ImGuiCol_TabDimmedSelected]          = p.bgWindow;
        colors[ImGuiCol_TabDimmedSelectedOverline]  = ImVec4(0.215f, 0.235f, 0.280f, 0.65f);

        // Docking
        colors[ImGuiCol_DockingPreview]             = WithAlpha(p.accent, 0.50f);
        colors[ImGuiCol_DockingEmptyBg]             = p.bgDeepest;

        // Tables
        colors[ImGuiCol_TableHeaderBg]              = p.bgHeaderBot;
        colors[ImGuiCol_TableBorderStrong]          = p.borderDark;
        colors[ImGuiCol_TableBorderLight]           = ImVec4(0.155f, 0.170f, 0.200f, 0.42f);
        colors[ImGuiCol_TableRowBg]                 = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
        colors[ImGuiCol_TableRowBgAlt]              = p.bgTableRowAlt;

        // Plots
        colors[ImGuiCol_PlotLines]                  = p.accentHover;
        colors[ImGuiCol_PlotLinesHovered]           = p.warning;
        colors[ImGuiCol_PlotHistogram]              = p.accent;
        colors[ImGuiCol_PlotHistogramHovered]       = p.accentHover;

        // Navigation & Modals
        colors[ImGuiCol_NavHighlight]               = p.accent;
        colors[ImGuiCol_NavWindowingHighlight]      = WithAlpha(p.accentHover, 0.70f);
        colors[ImGuiCol_NavWindowingDimBg]          = ImVec4(0.02f, 0.022f, 0.028f, 0.55f);
        colors[ImGuiCol_ModalWindowDimBg]           = ImVec4(0.02f, 0.022f, 0.028f, 0.65f);
        colors[ImGuiCol_DragDropTarget]             = p.accentHover;
    }

}
