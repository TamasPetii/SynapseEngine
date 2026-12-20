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

#include "Controls.h"
#include "Editor/Manager/EditorIcons.h"
#include "Editor/Style/EditorTheme.h"
#include "Editor/Style/DrawPrimitives.h"
#include <imgui_internal.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace Syn::UI {

    std::string EllipsizeText(std::string_view text, float maxWidth) {
        if (text.empty() || maxWidth <= 0.0f) return {};

        const float fullWidth = ImGui::CalcTextSize(text.data(), text.data() + text.size()).x;
        if (fullWidth <= maxWidth) {
            return std::string(text);
        }

        constexpr std::string_view kEllipsis = "...";
        const float ellipsisW = ImGui::CalcTextSize(kEllipsis.data(), kEllipsis.data() + kEllipsis.size()).x;
        if (ellipsisW >= maxWidth) {
            return std::string(kEllipsis);
        }

        const float targetW = maxWidth - ellipsisW;
        size_t lo = 0;
        size_t hi = text.size();
        while (lo < hi) {
            const size_t mid = lo + (hi - lo + 1) / 2;
            const float w = ImGui::CalcTextSize(text.data(), text.data() + mid).x;
            if (w <= targetW) {
                lo = mid;
            } else {
                hi = mid - 1;
            }
        }

        // Avoid splitting a multi-byte UTF-8 sequence mid-codepoint
        while (lo > 0 && (static_cast<unsigned char>(text[lo]) & 0xC0u) == 0x80u) {
            --lo;
        }

        std::string result;
        result.reserve(lo + kEllipsis.size());
        result.append(text.substr(0, lo));
        result.append(kEllipsis);
        return result;
    }

    namespace {
        void DrawFillSliderChrome(const ImVec2& min,
                                  const ImVec2& max,
                                  float fraction,
                                  bool hovered,
                                  bool active,
                                  const char* text)
        {
            const auto& theme = GetTheme();
            const auto& p = theme.palette;
            const float rounding = theme.metrics.controlRounding;
            const float width = max.x - min.x;
            const float height = max.y - min.y;
            if (width <= 2.0f || height <= 2.0f) return;

            ImDrawList* dl = ImGui::GetWindowDrawList();

            const ImU32 trackBg = hovered ? ToU32(p.bgInsetHover) : ToU32(p.bgInset);
            const ImU32 trackBorder = active ? ToU32(p.accentBorder) : (hovered ? ToU32(p.borderControl) : ToU32(p.borderDark));
            DrawInsetWell(dl, min, max, trackBg, trackBorder, rounding);

            const float innerPad = 1.0f;
            const float fillWidth = (width - innerPad * 2.0f) * std::clamp(fraction, 0.0f, 1.0f);

            if (fillWidth > 1.5f) {
                const ImVec2 fillMin(min.x + innerPad, min.y + innerPad);
                const ImVec2 fillMax(min.x + innerPad + fillWidth, max.y - innerPad);
                const ImVec4 fillTop = active ? WithAlpha(p.accentHover, 0.65f) : (hovered ? WithAlpha(p.accentHover, 0.52f) : WithAlpha(p.accent, 0.44f));
                const ImVec4 fillBot = active ? WithAlpha(p.accentActive, 0.56f) : (hovered ? WithAlpha(p.accentActive, 0.44f) : WithAlpha(p.accentActive, 0.35f));

                const ImDrawFlags fillFlags = (fraction > 0.98f) ? ImDrawFlags_RoundCornersAll : ImDrawFlags_RoundCornersLeft;
                DrawVerticalGradientRounded(dl, fillMin, fillMax, ToU32(fillTop), ToU32(fillBot), std::max(0.0f, rounding - 1.0f), fillFlags);

                // Crisp right-edge thumb indicator
                const float handleX = std::clamp(fillMax.x - 2.0f, fillMin.x + 1.0f, max.x - 3.5f);
                dl->AddRectFilled(
                    ImVec2(handleX, fillMin.y + 2.0f),
                    ImVec2(handleX + 2.5f, fillMax.y - 2.0f),
                    ToU32(active ? p.textPrimary : p.accentHover),
                    1.0f
                );
            }

            if (text && text[0] != '\0') {
                const ImVec2 textSize = ImGui::CalcTextSize(text);
                const ImVec2 textPos(
                    min.x + (width - textSize.x) * 0.5f,
                    min.y + (height - textSize.y) * 0.5f
                );
                dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), textPos, ToU32(p.textPrimary), text);
            }
        }
    }

    bool Checkbox(const char* label, bool* value) {
        if (!value) return false;

        const auto& theme = GetTheme();
        const auto& p = theme.palette;

        const char* labelEnd = ImGui::FindRenderedTextEnd(label);
        const bool hasVisibleLabel = (label != labelEnd);
        const ImVec2 labelSize = hasVisibleLabel ? ImGui::CalcTextSize(label, labelEnd) : ImVec2(0.0f, 0.0f);

        const float frameH = ImGui::GetFrameHeight();
        const float boxSize = std::min(19.0f, frameH - 3.0f);
        const float textGap = hasVisibleLabel ? ImGui::GetStyle().ItemInnerSpacing.x + 2.0f : 0.0f;
        const ImVec2 totalSize(boxSize + textGap + labelSize.x, frameH);

        const ImVec2 startPos = ImGui::GetCursorScreenPos();
        const bool pressed = ImGui::InvisibleButton(label, totalSize);
        if (pressed) {
            *value = !(*value);
        }

        const bool hovered = ImGui::IsItemHovered();
        const bool active = ImGui::IsItemActive();

        const float boxY = startPos.y + (frameH - boxSize) * 0.5f;
        const ImVec2 boxMin(startPos.x, boxY);
        const ImVec2 boxMax(startPos.x + boxSize, boxY + boxSize);
        const float rounding = 4.0f;

        ImDrawList* dl = ImGui::GetWindowDrawList();

        if (*value) {
            const ImVec4 topCol = active ? p.accentActive : (hovered ? p.accentHover : p.accent);
            const ImVec4 botCol = p.accentActive;
            DrawBeveledPanel(
                dl,
                boxMin,
                boxMax,
                ToU32(topCol),
                ToU32(botCol),
                ToU32(hovered ? p.accentBorder : p.borderDark),
                rounding,
                ImDrawFlags_RoundCornersAll,
                true
            );

            const ImVec2 pts[3] = {
                ImVec2(boxMin.x + boxSize * 0.22f, boxMin.y + boxSize * 0.52f),
                ImVec2(boxMin.x + boxSize * 0.43f, boxMin.y + boxSize * 0.73f),
                ImVec2(boxMin.x + boxSize * 0.78f, boxMin.y + boxSize * 0.29f)
            };
            dl->AddPolyline(pts, 3, IM_COL32(248, 250, 255, 255), ImDrawFlags_None, 2.1f);
        } else {
            const ImU32 bgCol = hovered ? ToU32(p.bgInsetHover) : ToU32(p.bgInset);
            const ImU32 borderCol = hovered ? ToU32(p.borderControl) : ToU32(p.borderDark);
            DrawInsetWell(dl, boxMin, boxMax, bgCol, borderCol, rounding);
        }

        if (hasVisibleLabel) {
            const ImVec2 textPos(
                boxMax.x + textGap,
                startPos.y + (frameH - labelSize.y) * 0.5f
            );
            dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), textPos, ToU32(hovered ? p.textPrimary : p.textSecondary), label, labelEnd);
        }

        return pressed;
    }

    bool ToggleSwitch(const char* label, bool* value) {
        if (!value) return false;

        const auto& p = GetTheme().palette;
        const char* labelEnd = ImGui::FindRenderedTextEnd(label);
        const bool hasVisibleLabel = (label != labelEnd);
        const ImVec2 labelSize = hasVisibleLabel ? ImGui::CalcTextSize(label, labelEnd) : ImVec2(0.0f, 0.0f);

        const float frameH = ImGui::GetFrameHeight();
        const float trackH = std::min(19.0f, frameH - 3.0f);
        const float trackW = trackH * 1.85f;
        const float textGap = hasVisibleLabel ? ImGui::GetStyle().ItemInnerSpacing.x + 4.0f : 0.0f;
        const ImVec2 totalSize(trackW + textGap + labelSize.x, frameH);

        const ImVec2 startPos = ImGui::GetCursorScreenPos();
        const bool pressed = ImGui::InvisibleButton(label, totalSize);
        if (pressed) {
            *value = !(*value);
        }

        const bool hovered = ImGui::IsItemHovered();
        const float trackY = startPos.y + (frameH - trackH) * 0.5f;
        const ImVec2 trackMin(startPos.x, trackY);
        const ImVec2 trackMax(startPos.x + trackW, trackY + trackH);
        const float radius = trackH * 0.5f;

        ImDrawList* dl = ImGui::GetWindowDrawList();

        if (*value) {
            DrawBeveledPanel(
                dl,
                trackMin,
                trackMax,
                ToU32(hovered ? p.accentHover : p.accent),
                ToU32(p.accentActive),
                ToU32(hovered ? p.accentBorder : p.borderDark),
                radius,
                ImDrawFlags_RoundCornersAll,
                true
            );
        } else {
            DrawInsetWell(
                dl,
                trackMin,
                trackMax,
                ToU32(hovered ? p.bgInsetHover : p.bgInset),
                ToU32(hovered ? p.borderControl : p.borderDark),
                radius
            );
        }

        const float knobR = radius - 2.5f;
        const float knobX = *value ? (trackMax.x - radius) : (trackMin.x + radius);
        const float knobY = trackMin.y + radius;

        dl->AddCircleFilled(ImVec2(knobX, knobY + 1.0f), knobR, IM_COL32(0, 0, 0, 90), 16);
        dl->AddCircleFilled(ImVec2(knobX, knobY), knobR, ToU32(*value ? p.textPrimary : p.textSecondary), 16);

        if (hasVisibleLabel) {
            const ImVec2 textPos(
                trackMax.x + textGap,
                startPos.y + (frameH - labelSize.y) * 0.5f
            );
            dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), textPos, ToU32(hovered ? p.textPrimary : p.textSecondary), label, labelEnd);
        }

        return pressed;
    }

    bool SliderFloat(const char* label, float* value, float vMin, float vMax, const char* format) {
        if (!value) return false;

        const ImGuiID id = ImGui::GetID(label);
        if (ImGui::TempInputIsActive(id)) {
            return ImGui::SliderFloat(label, value, vMin, vMax, format);
        }

        ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_SliderGrab, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_SliderGrabActive, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0, 0, 0, 0));

        const bool changed = ImGui::SliderFloat(label, value, vMin, vMax, format);

        ImGui::PopStyleColor(7);

        const float range = vMax - vMin;
        const float fraction = (range > 0.0f) ? ((*value - vMin) / range) : 0.0f;

        char buf[64];
        std::snprintf(buf, sizeof(buf), format ? format : "%.3f", *value);
        DrawFillSliderChrome(ImGui::GetItemRectMin(), ImGui::GetItemRectMax(), fraction, ImGui::IsItemHovered(), ImGui::IsItemActive(), buf);

        return changed;
    }

    bool SliderInt(const char* label, int* value, int vMin, int vMax, const char* format) {
        if (!value) return false;

        const ImGuiID id = ImGui::GetID(label);
        if (ImGui::TempInputIsActive(id)) {
            return ImGui::SliderInt(label, value, vMin, vMax, format);
        }

        ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_SliderGrab, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_SliderGrabActive, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0, 0, 0, 0));

        const bool changed = ImGui::SliderInt(label, value, vMin, vMax, format);

        ImGui::PopStyleColor(7);

        const float range = static_cast<float>(vMax - vMin);
        const float fraction = (range > 0.0f) ? (static_cast<float>(*value - vMin) / range) : 0.0f;

        char buf[64];
        std::snprintf(buf, sizeof(buf), format ? format : "%d", *value);
        DrawFillSliderChrome(ImGui::GetItemRectMin(), ImGui::GetItemRectMax(), fraction, ImGui::IsItemHovered(), ImGui::IsItemActive(), buf);

        return changed;
    }

    bool BeveledButton(const char* label, const ImVec2& sizeArg, bool primary) {
        const auto& theme = GetTheme();
        const auto& p = theme.palette;
        const auto& m = theme.metrics;

        ScopedFont font(primary ? theme.fonts.semiBold : theme.fonts.medium);

        const char* labelEnd = ImGui::FindRenderedTextEnd(label);
        const ImVec2 textSize = ImGui::CalcTextSize(label, labelEnd);
        const ImGuiStyle& style = ImGui::GetStyle();

        ImVec2 size = sizeArg;
        if (size.x <= 0.0f) size.x = textSize.x + style.FramePadding.x * 2.6f;
        if (size.y <= 0.0f) size.y = std::max(ImGui::GetFrameHeight(), textSize.y + style.FramePadding.y * 2.0f);

        const ImVec2 min = ImGui::GetCursorScreenPos();
        const ImVec2 max(min.x + size.x, min.y + size.y);

        const bool clicked = ImGui::InvisibleButton(label, size);
        const bool hovered = ImGui::IsItemHovered();
        const bool active = ImGui::IsItemActive();

        ImDrawList* dl = ImGui::GetWindowDrawList();

        if (!active) {
            DrawSoftShadow(dl, min, max, m.controlRounding, 2.0f, 1.5f, 0.70f);
        }

        ImVec4 topCol, botCol, borderCol;
        if (primary) {
            topCol = active ? p.accentActive : (hovered ? p.accentHover : p.accent);
            botCol = p.accentActive;
            borderCol = hovered ? p.accentBorder : p.borderDark;
        } else {
            topCol = active ? p.bgControlActive : (hovered ? p.bgHeaderHoverTop : p.bgHeaderTop);
            botCol = active ? p.bgInset : (hovered ? p.bgHeaderHoverBot : p.bgHeaderBot);
            borderCol = hovered ? p.borderControl : p.borderDark;
        }

        DrawBeveledPanel(
            dl,
            min,
            max,
            ToU32(topCol),
            ToU32(botCol),
            ToU32(borderCol),
            m.controlRounding,
            ImDrawFlags_RoundCornersAll,
            !active
        );

        const float innerMaxW = std::max(0.0f, size.x - style.FramePadding.x * 2.0f);
        std::string ellipsized;
        const char* drawBegin = label;
        const char* drawEnd = labelEnd;
        ImVec2 drawTextSize = textSize;

        if (sizeArg.x > 0.0f && textSize.x > innerMaxW && innerMaxW > 4.0f) {
            ellipsized = EllipsizeText(std::string_view(label, static_cast<size_t>(labelEnd - label)), innerMaxW);
            drawBegin = ellipsized.c_str();
            drawEnd = ellipsized.c_str() + ellipsized.size();
            drawTextSize = ImGui::CalcTextSize(drawBegin, drawEnd);
        }

        const ImVec2 textPos(
            min.x + (size.x - drawTextSize.x) * 0.5f,
            min.y + (size.y - drawTextSize.y) * 0.5f + (active ? 0.5f : 0.0f)
        );
        dl->PushClipRect(ImVec2(min.x + 2.0f, min.y + 1.0f), ImVec2(max.x - 2.0f, max.y - 1.0f), true);
        dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), textPos, ToU32(p.textPrimary), drawBegin, drawEnd);
        dl->PopClipRect();

        return clicked;
    }

    bool IconButton(const char* id,
                    const char* icon,
                    const char* tooltip,
                    bool active,
                    const ImVec2& sizeArg,
                    const ImVec4* customIconColor)
    {
        const auto& theme = GetTheme();
        const auto& p = theme.palette;
        const float frameH = ImGui::GetFrameHeight();

        ImVec2 size = sizeArg;
        if (size.x <= 0.0f) size.x = frameH;
        if (size.y <= 0.0f) size.y = frameH;

        const ImVec2 min = ImGui::GetCursorScreenPos();
        const ImVec2 max(min.x + size.x, min.y + size.y);

        const bool clicked = ImGui::InvisibleButton(id, size);
        const bool hovered = ImGui::IsItemHovered();
        const bool held = ImGui::IsItemActive();

        ImDrawList* dl = ImGui::GetWindowDrawList();
        const float rounding = theme.metrics.controlRounding;

        if (active) {
            DrawBeveledPanel(
                dl,
                min,
                max,
                ToU32(hovered ? p.accentHover : p.accent),
                ToU32(p.accentActive),
                ToU32(p.borderDark),
                rounding,
                ImDrawFlags_RoundCornersAll,
                true
            );
        } else if (held || hovered) {
            dl->AddRectFilled(
                min,
                max,
                ToU32(held ? p.bgControlActive : p.bgControlHover),
                rounding
            );
            dl->AddRect(min, max, ToU32(p.borderSubtle), rounding, 0, 1.0f);
        }

        ImVec4 iconCol = customIconColor
            ? *customIconColor
            : (active ? p.textPrimary : (hovered ? p.textPrimary : p.textSecondary));

        const ImVec2 iconSize = ImGui::CalcTextSize(icon);
        ImVec2 iconPos(
            min.x + (size.x - iconSize.x) * 0.5f,
            min.y + (size.y - iconSize.y) * 0.5f
        );

        // Center single-glyph icons by their true visible ink bounds (X0..X1, Y0..Y1),
        // eliminating GlyphMinAdvanceX right-padding and GlyphOffset bias.
        if (icon && icon[0] != '\0') {
            unsigned int codepoint = 0;
            const int bytes = ImTextCharFromUtf8(&codepoint, icon, nullptr);
            if (bytes > 0 && icon[bytes] == '\0' && codepoint != 0) {
                if (ImFontBaked* baked = ImGui::GetFontBaked()) {
                    if (const ImFontGlyph* glyph = baked->FindGlyphNoFallback(static_cast<ImWchar>(codepoint))) {
                        const float glyphCenterX = (glyph->X0 + glyph->X1) * 0.5f;
                        const float glyphCenterY = (glyph->Y0 + glyph->Y1) * 0.5f;
                        iconPos.x = std::floor(min.x + size.x * 0.5f - glyphCenterX);
                        iconPos.y = std::floor(min.y + size.y * 0.5f - glyphCenterY);
                    }
                }
            }
        }

        dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), iconPos, ToU32(iconCol), icon);

        if (tooltip && hovered) {
            ImGui::SetTooltip("%s", tooltip);
        }

        return clicked;
    }

    bool SearchInput(const char* id, const char* hint, char* buffer, size_t bufferSize, float width) {
        const auto& theme = GetTheme();
        const auto& p = theme.palette;
        const float frameH = ImGui::GetFrameHeight();
        const float availW = (width > 0.0f) ? width : ImGui::GetContentRegionAvail().x;
        const float totalW = std::max(60.0f, availW);

        const ImVec2 min = ImGui::GetCursorScreenPos();
        const ImVec2 max(min.x + totalW, min.y + frameH);
        const float rounding = theme.metrics.controlRounding;

        const bool hasText = (buffer && buffer[0] != '\0');
        const float iconSlotW = 28.0f;
        const float clearSlotW = hasText ? 24.0f : 6.0f;

        ImDrawList* dl = ImGui::GetWindowDrawList();
        ImGui::PushID(id);

        // Draw recessed outer shell first
        DrawInsetWell(dl, min, max, ToU32(p.bgInset), ToU32(p.borderDark), rounding);

        // Embedded search icon
        const ImVec2 searchIconSize = ImGui::CalcTextSize(SYN_ICON_SEARCH);
        dl->AddText(
            ImGui::GetFont(),
            ImGui::GetFontSize(),
            ImVec2(min.x + (iconSlotW - searchIconSize.x) * 0.5f + 2.0f, min.y + (frameH - searchIconSize.y) * 0.5f),
            ToU32(p.textMuted),
            SYN_ICON_SEARCH
        );

        // Borderless inner InputTextWithHint
        ImGui::SetCursorScreenPos(ImVec2(min.x + iconSlotW, min.y));
        ImGui::SetNextItemWidth(std::max(20.0f, totalW - iconSlotW - clearSlotW));
        ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0, 0, 0, 0));

        bool changed = ImGui::InputTextWithHint("##Input", hint, buffer, bufferSize);
        const bool inputActive = ImGui::IsItemActive();
        const bool inputHovered = ImGui::IsItemHovered();

        ImGui::PopStyleColor(4);

        // Highlight border on hover/focus
        if (inputActive) {
            dl->AddRect(min, max, ToU32(p.accentBorder), rounding, 0, 1.0f);
        } else if (inputHovered) {
            dl->AddRect(min, max, ToU32(p.borderControl), rounding, 0, 1.0f);
        }

        // Quick-clear button when text is non-empty
        if (hasText) {
            const ImVec2 clearMin(max.x - clearSlotW, min.y);
            ImGui::SetCursorScreenPos(clearMin);
            if (ImGui::InvisibleButton("##ClearSearch", ImVec2(clearSlotW, frameH))) {
                buffer[0] = '\0';
                changed = true;
            }
            const bool clearHovered = ImGui::IsItemHovered();
            const char* cross = "x";
            const ImVec2 crossSize = ImGui::CalcTextSize(cross);
            dl->AddText(
                ImGui::GetFont(),
                ImGui::GetFontSize(),
                ImVec2(clearMin.x + (clearSlotW - crossSize.x) * 0.5f, clearMin.y + (frameH - crossSize.y) * 0.5f - 1.0f),
                ToU32(clearHovered ? p.textPrimary : p.textMuted),
                cross
            );
        }

        // Advance cursor cleanly to bottom of the search box
        ImGui::SetCursorScreenPos(min);
        ImGui::Dummy(ImVec2(totalW, frameH));

        ImGui::PopID();
        return changed;
    }

    void ProgressBar(float fraction, const ImVec2& sizeArg, const ImVec4* fillColor, const char* overlay) {
        const auto& theme = GetTheme();
        const auto& p = theme.palette;

        const float availW = ImGui::GetContentRegionAvail().x;
        const float w = (sizeArg.x < 0.0f) ? std::max(1.0f, availW) : sizeArg.x;
        const float h = (sizeArg.y > 0.0f) ? sizeArg.y : 16.0f;

        const ImVec2 min = ImGui::GetCursorScreenPos();
        const ImVec2 max(min.x + w, min.y + h);
        ImGui::Dummy(ImVec2(w, h));

        ImDrawList* dl = ImGui::GetWindowDrawList();
        const float rounding = std::min(theme.metrics.controlRounding, h * 0.5f);

        DrawInsetWell(dl, min, max, ToU32(p.bgInset), ToU32(p.borderDark), rounding);

        const float clamped = std::clamp(fraction, 0.0f, 1.0f);
        const float innerW = (w - 2.0f) * clamped;
        if (innerW > 1.5f) {
            const ImVec4 base = fillColor ? *fillColor : p.accent;
            const ImVec4 top(std::min(1.0f, base.x * 1.15f), std::min(1.0f, base.y * 1.15f), std::min(1.0f, base.z * 1.15f), base.w);
            const ImVec4 bot(base.x * 0.80f, base.y * 0.80f, base.z * 0.80f, base.w);
            DrawVerticalGradientRounded(
                dl,
                ImVec2(min.x + 1.0f, min.y + 1.0f),
                ImVec2(min.x + 1.0f + innerW, max.y - 1.0f),
                ToU32(top),
                ToU32(bot),
                std::max(0.0f, rounding - 1.0f),
                ImDrawFlags_RoundCornersAll
            );
        }

        if (overlay && overlay[0] != '\0') {
            const ImVec2 textSize = ImGui::CalcTextSize(overlay);
            const ImVec2 textPos(
                min.x + (w - textSize.x) * 0.5f,
                min.y + (h - textSize.y) * 0.5f
            );
            dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), textPos, ToU32(p.textPrimary), overlay);
        }
    }

}
