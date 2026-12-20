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

#include "MaterialPropertiesView.h"
#include "Editor/Manager/EditorIcons.h"
#include "Editor/Style/EditorTheme.h"
#include "Editor/Style/DrawPrimitives.h"
#include "Editor/Widgets/Controls.h"
#include "Editor/Widgets/PropertyGrid.h"
#include "Editor/Widgets/SurfaceWidgets.h"

#include <imgui.h>
#include <imgui_internal.h>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>
#include <format>

namespace Syn {
    namespace {
        std::string ToLowerStr(const std::string& s) {
            std::string out = s;
            std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) {
                return static_cast<char>(std::tolower(c));
            });
            return out;
        }

        void BeginStyledTooltip() {
            const auto& p = Syn::UI::GetTheme().palette;
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.0f, 8.0f));
            ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 7.0f);
            ImGui::PushStyleColor(ImGuiCol_PopupBg, p.bgPopup);
            ImGui::PushStyleColor(ImGuiCol_Border, p.borderControl);
        }

        void EndStyledTooltip() {
            ImGui::PopStyleColor(2);
            ImGui::PopStyleVar(2);
        }
    }

    void MaterialPropertiesView::Draw(MaterialPropertiesViewModel& vm) {
        const MaterialPropertiesState& state = vm.GetState();

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));
        const ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;

        if (ImGui::Begin(SYN_ICON_INFO_CIRCLE " Material Properties", nullptr, windowFlags)) {
            Syn::UI::CardExpandCommand expandCmd = Syn::UI::CardExpandCommand::None;
            RenderTopBar(expandCmd);

            if (!state.hasSelection) {
                const auto& p = Syn::UI::GetTheme().palette;
                const char* msg = "Select a material to inspect its properties.";
                const ImVec2 textSize = ImGui::CalcTextSize(msg);
                const ImVec2 avail = ImGui::GetContentRegionAvail();
                ImGui::SetCursorPos(ImVec2(
                    std::max(12.0f, (avail.x - textSize.x) * 0.5f),
                    std::max(24.0f, (avail.y - textSize.y) * 0.35f)
                ));
                ImGui::TextColored(p.textMuted, "%s", msg);
                ImGui::End();
                ImGui::PopStyleVar();
                return;
            }

            Material editedMat = state.materialData;
            bool isModified = false;

            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(4.0f, 4.0f));
            if (ImGui::BeginChild("##MaterialPropsCardsScroll", ImVec2(0.0f, 0.0f), ImGuiChildFlags_AlwaysUseWindowPadding)) {
                Syn::UI::ScopedCardExpandCommand expandScope(expandCmd);

                RenderSurfaceCard(state, editedMat, isModified);
                RenderTextureMapsCard(state, editedMat, isModified);
            }
            ImGui::EndChild();
            ImGui::PopStyleVar();

            if (isModified) {
                vm.Dispatch(UpdateMaterialPropertyIntent{ editedMat });
            }
        }

        ImGui::End();
        ImGui::PopStyleVar();
    }

    void MaterialPropertiesView::RenderTopBar(UI::CardExpandCommand& outExpandCmd) {
        const float barH = ImGui::GetFrameHeight();
        const ImVec2 btnSize(barH + 2.0f, barH);

        ImGui::BeginChild("##MaterialPropsTopBar", ImVec2(0.0f, barH), false,
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

        if (Syn::UI::IconButton("##ExpandAllMatProps", SYN_ICON_EXPAND_ALL, "Expand All", false, btnSize)) {
            outExpandCmd = Syn::UI::CardExpandCommand::ExpandAll;
        }
        ImGui::SameLine(0.0f, 3.0f);
        if (Syn::UI::IconButton("##CollapseAllMatProps", SYN_ICON_COLLAPSE_ALL, "Collapse All", false, btnSize)) {
            outExpandCmd = Syn::UI::CardExpandCommand::CollapseAll;
        }
        ImGui::SameLine(0.0f, 6.0f);
        Syn::UI::SearchInput("##SearchMatProps", "Search properties & maps...", _searchBuffer, sizeof(_searchBuffer));

        ImGui::EndChild();
        ImGui::Spacing();
    }

    void MaterialPropertiesView::RenderSurfaceCard(const MaterialPropertiesState& state, Material& editedMat, bool& isModified) {
        auto getCardState = [this](const char* name) -> bool& {
            std::string key(name);
            if (_cardStates.find(key) == _cardStates.end()) _cardStates[key] = true;
            return _cardStates[key];
        };

        const bool showIdentity =
            MatchesFilter("Identity") || MatchesFilter("Material") || MatchesFilter("Resource ID") ||
            MatchesFilter(state.materialName.c_str());

        const bool showBaseColor    = MatchesFilter("Base Color") || MatchesFilter("Base & Emissive");
        const bool showEmissiveCol  = MatchesFilter("Emissive Color") || MatchesFilter("Base & Emissive");
        const bool showEmissiveInt  = MatchesFilter("Emissive Intensity") || MatchesFilter("Base & Emissive");
        const bool showUvScale      = MatchesFilter("UV Scale") || MatchesFilter("Base & Emissive");
        const bool showBaseSection  = showBaseColor || showEmissiveCol || showEmissiveInt || showUvScale;

        const bool showMetalness    = MatchesFilter("Metalness") || MatchesFilter("Metallic & Roughness");
        const bool showRoughness    = MatchesFilter("Roughness") || MatchesFilter("Metallic & Roughness");
        const bool showAoStrength   = MatchesFilter("AO Strength") || MatchesFilter("Ambient Occlusion") || MatchesFilter("Metallic & Roughness");
        const bool showMetalSection = showMetalness || showRoughness || showAoStrength;

        const bool showClearcoat    = MatchesFilter("Clearcoat") || MatchesFilter("Clearcoat & Specular");
        const bool showCcRoughness  = MatchesFilter("CC Roughness") || MatchesFilter("Clearcoat Roughness") || MatchesFilter("Clearcoat & Specular");
        const bool showIor          = MatchesFilter("IOR") || MatchesFilter("Clearcoat & Specular");
        const bool showSpecFactor   = MatchesFilter("Specular Factor") || MatchesFilter("Clearcoat & Specular");
        const bool showSpecColor    = MatchesFilter("Specular Color") || MatchesFilter("Clearcoat & Specular");
        const bool showCoatSection  = showClearcoat || showCcRoughness || showIor || showSpecFactor || showSpecColor;

        const bool showDoubleSided  = MatchesFilter("Double Sided") || MatchesFilter("Rendering Flags");
        const bool showTransparent  = MatchesFilter("Transparent") || MatchesFilter("Rendering Flags");
        const bool showAlphaTested  = MatchesFilter("Alpha Tested") || MatchesFilter("Rendering Flags");
        const bool showFlagsSection = showDoubleSided || showTransparent || showAlphaTested;

        const bool anyVisible = showIdentity || showBaseSection || showMetalSection || showCoatSection || showFlagsSection;
        if (_searchBuffer[0] != '\0' && !anyVisible) {
            return;
        }

        constexpr const char* SurfaceCardTitle = "Surface & PBR";
        if (Syn::UI::BeginCard(SurfaceCardTitle, SYN_ICON_SLIDERS_H, getCardState(SurfaceCardTitle))) {
            if (Syn::UI::BeginPropertyGrid("MatSurfacePbrGrid")) {
                bool drewPreviousSection = false;

                if (showIdentity) {
                    Syn::UI::PropertySectionHeader("Identity");
                    Syn::UI::PropertyText("Material", state.materialName.c_str());
                    const std::string idStr = std::format("#{}", state.selectedMaterialId);
                    Syn::UI::PropertyText("Resource ID", idStr.c_str());
                    drewPreviousSection = true;
                }

                if (showBaseSection) {
                    if (drewPreviousSection) Syn::UI::PropertySeparator();
                    Syn::UI::PropertySectionHeader("Base & Emissive");
                    if (showBaseColor   && Syn::UI::PropertyColor4("Base Color", editedMat.color)) isModified = true;
                    if (showEmissiveCol && Syn::UI::PropertyColor3("Emissive Color", editedMat.emissiveColor)) isModified = true;
                    if (showEmissiveInt && Syn::UI::PropertySliderFloat("Emissive Intensity", editedMat.emissiveIntensity, 0.0f, 20.0f, "%.2f")) isModified = true;
                    if (showUvScale     && Syn::UI::PropertyDragFloat2("UV Scale", editedMat.uvScale, 0.05f, 0.01f, 100.0f, "%.2f")) isModified = true;
                    drewPreviousSection = true;
                }

                if (showMetalSection) {
                    if (drewPreviousSection) Syn::UI::PropertySeparator();
                    Syn::UI::PropertySectionHeader("Metallic & Roughness");
                    if (showMetalness  && Syn::UI::PropertySliderFloat("Metalness", editedMat.metalness, 0.0f, 1.0f, "%.2f")) isModified = true;
                    if (showRoughness  && Syn::UI::PropertySliderFloat("Roughness", editedMat.roughness, 0.0f, 1.0f, "%.2f")) isModified = true;
                    if (showAoStrength && Syn::UI::PropertySliderFloat("AO Strength", editedMat.aoStrength, 0.0f, 1.0f, "%.2f")) isModified = true;
                    drewPreviousSection = true;
                }

                if (showCoatSection) {
                    if (drewPreviousSection) Syn::UI::PropertySeparator();
                    Syn::UI::PropertySectionHeader("Clearcoat & Specular");
                    if (showClearcoat   && Syn::UI::PropertySliderFloat("Clearcoat", editedMat.clearcoatFactor, 0.0f, 1.0f, "%.2f")) isModified = true;
                    if (showCcRoughness && Syn::UI::PropertySliderFloat("CC Roughness", editedMat.clearcoatRoughness, 0.0f, 1.0f, "%.2f")) isModified = true;
                    if (showIor         && Syn::UI::PropertySliderFloat("IOR", editedMat.ior, 1.0f, 3.0f, "%.2f")) isModified = true;
                    if (showSpecFactor  && Syn::UI::PropertySliderFloat("Specular Factor", editedMat.specularFactor, 0.0f, 1.0f, "%.2f")) isModified = true;
                    if (showSpecColor   && Syn::UI::PropertyColor3("Specular Color", editedMat.specularColor)) isModified = true;
                    drewPreviousSection = true;
                }

                if (showFlagsSection) {
                    if (drewPreviousSection) Syn::UI::PropertySeparator();
                    Syn::UI::PropertySectionHeader("Rendering Flags");
                    if (showDoubleSided && Syn::UI::PropertyCheckbox("Double Sided", editedMat.doubleSided)) isModified = true;
                    if (showTransparent && Syn::UI::PropertyCheckbox("Transparent", editedMat.isTransparent)) isModified = true;
                    if (showAlphaTested && Syn::UI::PropertyCheckbox("Alpha Tested", editedMat.isAlphaTested)) isModified = true;
                }

                Syn::UI::EndPropertyGrid();
            }
        }
        Syn::UI::EndCard();
    }

    void MaterialPropertiesView::RenderTextureMapsCard(const MaterialPropertiesState& state, Material& editedMat, bool& isModified) {
        auto getCardState = [this](const char* name) -> bool& {
            std::string key(name);
            if (_cardStates.find(key) == _cardStates.end()) _cardStates[key] = true;
            return _cardStates[key];
        };

        struct ChannelBinding {
            const char* label;
            MaterialTextureSlot slot;
            uint32_t* texId;
            uint32_t* sampId;
        };

        ChannelBinding channels[] = {
            { "Albedo",              MaterialTextureSlot::Albedo,             &editedMat.albedoTexture,             &editedMat.albedoSampler },
            { "Normal",              MaterialTextureSlot::Normal,             &editedMat.normalTexture,             &editedMat.normalSampler },
            { "Metalness",           MaterialTextureSlot::Metalness,          &editedMat.metalnessTexture,          &editedMat.metalnessSampler },
            { "Roughness",           MaterialTextureSlot::Roughness,          &editedMat.roughnessTexture,          &editedMat.roughnessSampler },
            { "Metallic Roughness",  MaterialTextureSlot::MetallicRoughness,  &editedMat.metallicRoughnessTexture,  &editedMat.metallicRoughnessSampler },
            { "Emissive",            MaterialTextureSlot::Emissive,           &editedMat.emissiveTexture,           &editedMat.emissiveSampler },
            { "Ambient Occlusion",   MaterialTextureSlot::AmbientOcclusion,   &editedMat.ambientOcclusionTexture,   &editedMat.ambientOcclusionSampler },
            { "Opacity",             MaterialTextureSlot::Opacity,            &editedMat.opacityTexture,            &editedMat.opacitySampler },
            { "Clearcoat",           MaterialTextureSlot::Clearcoat,          &editedMat.clearcoatTexture,          &editedMat.clearcoatSampler },
            { "Clearcoat Roughness", MaterialTextureSlot::ClearcoatRoughness, &editedMat.clearcoatRoughnessTexture, &editedMat.clearcoatRoughnessSampler },
            { "Clearcoat Normal",    MaterialTextureSlot::ClearcoatNormal,    &editedMat.clearcoatNormalTexture,    &editedMat.clearcoatNormalSampler },
            { "Specular",            MaterialTextureSlot::Specular,           &editedMat.specularTexture,           &editedMat.specularSampler },
            { "Specular Color",      MaterialTextureSlot::SpecularColor,      &editedMat.specularColorTexture,      &editedMat.specularColorSampler }
        };

        std::vector<const ChannelBinding*> visibleChannels;
        visibleChannels.reserve(std::size(channels));
        for (const auto& ch : channels) {
            const auto& slotDisplay = state.GetSlot(ch.slot);
            if (MatchesFilter(ch.label) || MatchesFilter(slotDisplay.textureName.c_str())) {
                visibleChannels.push_back(&ch);
            }
        }

        if (_searchBuffer[0] != '\0' && visibleChannels.empty()) {
            return;
        }

        constexpr const char* TexturesCardTitle = "Texture Maps";
        if (Syn::UI::BeginCard(TexturesCardTitle, SYN_ICON_IMAGE, getCardState(TexturesCardTitle))) {
            for (size_t i = 0; i < visibleChannels.size(); ++i) {
                const ChannelBinding& ch = *visibleChannels[i];
                const bool drawSep = (i + 1 < visibleChannels.size());
                DrawTextureChannelBlock(
                    ch.label,
                    state.GetSlot(ch.slot),
                    *ch.texId,
                    state.availableTextures,
                    *ch.sampId,
                    state.availableSamplers,
                    isModified,
                    drawSep
                );
            }
        }
        Syn::UI::EndCard();
    }

    void MaterialPropertiesView::DrawTextureChannelBlock(
        const char* label,
        const TextureSlotDisplay& slotDisplay,
        uint32_t& currentTexId,
        const std::vector<TextureOption>& texOptions,
        uint32_t& currentSampId,
        const std::vector<SamplerOption>& sampOptions,
        bool& changed,
        bool drawBottomSeparator)
    {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;
        const bool hasTexture = (currentTexId != INVALID_TEXTURE_ID);
        const bool hasPreview = (hasTexture && slotDisplay.previewHandle != InvalidTextureHandle);

        ImGui::PushID(label);

        // 1. Channel header row (title on left, clear button on right if assigned)
        const float headerStartY = ImGui::GetCursorPosY();
        const float clearBtnSize = 20.0f;
        {
            Syn::UI::ScopedFont semiBold(theme.fonts.semiBold);
            ImGui::TextColored(hasTexture ? p.textPrimary : p.textSecondary, "%s", label);
        }

        if (hasTexture) {
            const float rightX = ImGui::GetWindowContentRegionMax().x - clearBtnSize;
            if (rightX > ImGui::GetCursorPosX() + 6.0f) {
                ImGui::SameLine();
                ImGui::SetCursorPosX(rightX);
                ImGui::SetCursorPosY(headerStartY - 1.0f);
                if (Syn::UI::IconButton("##ClearTex", SYN_ICON_TIMES, "Clear assigned texture", false, ImVec2(clearBtnSize, clearBtnSize))) {
                    currentTexId = INVALID_TEXTURE_ID;
                    changed = true;
                }
            }
        }

        ImGui::Spacing();

        // 2. Preview thumbnail on left + Texture/Sampler controls stacked cleanly on right
        const float comboH = ImGui::GetFrameHeight();
        const float comboGapY = ImGui::GetStyle().ItemSpacing.y;
        const float previewSize = comboH * 2.0f + comboGapY;
        constexpr float kPreviewGapX = 10.0f;
        constexpr float kPreviewRounding = 5.0f;

        const ImVec2 blockStart = ImGui::GetCursorScreenPos();
        const ImVec2 prevMin = blockStart;
        const ImVec2 prevMax(prevMin.x + previewSize, prevMin.y + previewSize);

        ImDrawList* dl = ImGui::GetWindowDrawList();
        ImGui::InvisibleButton("##TexPreviewHit", ImVec2(previewSize, previewSize));
        const bool previewHovered = ImGui::IsItemHovered();

        Syn::UI::DrawInsetWell(
            dl,
            prevMin,
            prevMax,
            Syn::UI::ToU32(p.bgInset),
            Syn::UI::ToU32(previewHovered ? p.borderControl : p.borderDark),
            kPreviewRounding
        );

        if (hasPreview) {
            const ImVec2 imgMin(prevMin.x + 1.0f, prevMin.y + 1.0f);
            const ImVec2 imgMax(prevMax.x - 1.0f, prevMax.y - 1.0f);
            dl->AddImageRounded(
                slotDisplay.previewHandle,
                imgMin,
                imgMax,
                ImVec2(0.0f, 0.0f),
                ImVec2(1.0f, 1.0f),
                IM_COL32_WHITE,
                std::max(1.0f, kPreviewRounding - 1.0f)
            );
        } else {
            // Subtle muted placeholder glyph when no texture is assigned
            const float glyphSize = std::clamp(previewSize * 0.36f, 16.0f, 26.0f);
            ImFont* iconFont = theme.fonts.regular ? theme.fonts.regular : ImGui::GetFont();
            {
                Syn::UI::ScopedFont scaled(iconFont, glyphSize);
                const ImVec2 rawSize = ImGui::CalcTextSize(SYN_ICON_IMAGE);
                ImVec2 pos(
                    prevMin.x + (previewSize - rawSize.x) * 0.5f,
                    prevMin.y + (previewSize - rawSize.y) * 0.5f
                );
                unsigned int cp = 0;
                const int bytes = ImTextCharFromUtf8(&cp, SYN_ICON_IMAGE, nullptr);
                if (bytes > 0 && SYN_ICON_IMAGE[bytes] == '\0' && cp != 0) {
                    if (ImFontBaked* baked = ImGui::GetFontBaked()) {
                        if (const ImFontGlyph* g = baked->FindGlyphNoFallback(static_cast<ImWchar>(cp))) {
                            pos.x = std::floor(prevMin.x + previewSize * 0.5f - (g->X0 + g->X1) * 0.5f);
                            pos.y = std::floor(prevMin.y + previewSize * 0.5f - (g->Y0 + g->Y1) * 0.5f);
                        }
                    }
                }
                dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), pos, Syn::UI::WithAlphaU32(p.textMuted, 0.55f), SYN_ICON_IMAGE);
            }
        }

        // Larger live texture preview on hover
        if (previewHovered) {
            BeginStyledTooltip();
            if (ImGui::BeginTooltip()) {
                {
                    Syn::UI::ScopedFont titleFont(theme.fonts.semiBold);
                    ImGui::TextColored(p.textPrimary, "%s", label);
                }
                {
                    Syn::UI::ScopedFont mono(theme.fonts.mono);
                    if (hasTexture) {
                        ImGui::TextColored(p.textSecondary, "%s (#%u)", slotDisplay.textureName.c_str(), currentTexId);
                    } else {
                        ImGui::TextColored(p.textMuted, "No texture assigned");
                    }
                }

                if (hasPreview) {
                    ImGui::Spacing();
                    constexpr float kLargePreview = 192.0f;
                    const ImVec2 lpMin = ImGui::GetCursorScreenPos();
                    const ImVec2 lpMax(lpMin.x + kLargePreview, lpMin.y + kLargePreview);
                    ImDrawList* tipDl = ImGui::GetWindowDrawList();
                    Syn::UI::DrawInsetWell(tipDl, lpMin, lpMax, Syn::UI::ToU32(p.bgInset), Syn::UI::ToU32(p.borderDark), 5.0f);
                    tipDl->AddImageRounded(
                        slotDisplay.previewHandle,
                        ImVec2(lpMin.x + 1.0f, lpMin.y + 1.0f),
                        ImVec2(lpMax.x - 1.0f, lpMax.y - 1.0f),
                        ImVec2(0.0f, 0.0f),
                        ImVec2(1.0f, 1.0f),
                        IM_COL32_WHITE,
                        4.0f
                    );
                    ImGui::Dummy(ImVec2(kLargePreview, kLargePreview));
                }

                ImGui::EndTooltip();
            }
            EndStyledTooltip();
        }

        // Right column: Texture + Sampler dropdowns aligned cleanly beside preview
        ImGui::SameLine(0.0f, kPreviewGapX);
        ImGui::BeginGroup();

        constexpr float kFieldLabelW = 58.0f;
        const float comboAvailW = std::max(60.0f, ImGui::GetContentRegionAvail().x - kFieldLabelW - 6.0f);

        // Row 1: Texture selector (with inline search inside popup)
        {
            const float rowStartY = ImGui::GetCursorPosY();
            ImGui::AlignTextToFramePadding();
            ImGui::TextColored(p.textMuted, "Texture");
            ImGui::SameLine(0.0f, 0.0f);
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0f, kFieldLabelW - ImGui::CalcTextSize("Texture").x) + 6.0f);
            ImGui::SetCursorPosY(rowStartY);
            ImGui::SetNextItemWidth(comboAvailW);

            if (ImGui::BeginCombo("##TexCombo", slotDisplay.textureName.c_str(), ImGuiComboFlags_HeightLarge)) {
                if (ImGui::IsWindowAppearing()) {
                    _comboFilterBuffer[0] = '\0';
                }

                if (texOptions.size() > 8) {
                    Syn::UI::SearchInput("##TexComboSearch", "Filter textures...", _comboFilterBuffer, sizeof(_comboFilterBuffer));
                    ImGui::Spacing();
                    ImGui::Separator();
                    ImGui::Spacing();
                }

                const std::string filterLow = ToLowerStr(_comboFilterBuffer);

                if (filterLow.empty() || std::string("none").find(filterLow) != std::string::npos) {
                    const bool isNone = (currentTexId == INVALID_TEXTURE_ID);
                    if (ImGui::Selectable("None", isNone)) {
                        if (currentTexId != INVALID_TEXTURE_ID) {
                            currentTexId = INVALID_TEXTURE_ID;
                            changed = true;
                        }
                    }
                    if (isNone) ImGui::SetItemDefaultFocus();
                }

                for (const auto& opt : texOptions) {
                    if (!filterLow.empty() && ToLowerStr(opt.name).find(filterLow) == std::string::npos) {
                        continue;
                    }
                    const bool isSelected = (currentTexId == opt.id);
                    ImGui::PushID(static_cast<int>(opt.id));
                    if (ImGui::Selectable(opt.name.c_str(), isSelected)) {
                        if (currentTexId != opt.id) {
                            currentTexId = opt.id;
                            changed = true;
                        }
                    }
                    if (isSelected) ImGui::SetItemDefaultFocus();
                    ImGui::PopID();
                }

                ImGui::EndCombo();
            }
        }

        // Row 2: Sampler selector
        {
            const float rowStartY = ImGui::GetCursorPosY();
            ImGui::AlignTextToFramePadding();
            ImGui::TextColored(p.textMuted, "Sampler");
            ImGui::SameLine(0.0f, 0.0f);
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0f, kFieldLabelW - ImGui::CalcTextSize("Sampler").x) + 6.0f);
            ImGui::SetCursorPosY(rowStartY);
            ImGui::SetNextItemWidth(comboAvailW);

            if (ImGui::BeginCombo("##SampCombo", slotDisplay.samplerName.c_str())) {
                const bool isDefault = (currentSampId == INVALID_SAMPLER_ID || currentSampId == INVALID_SAMPLER_INDEX);
                if (ImGui::Selectable("Default", isDefault)) {
                    if (currentSampId != INVALID_SAMPLER_ID) {
                        currentSampId = INVALID_SAMPLER_ID;
                        changed = true;
                    }
                }
                if (isDefault) ImGui::SetItemDefaultFocus();

                for (const auto& opt : sampOptions) {
                    const bool isSelected = (currentSampId == opt.id);
                    ImGui::PushID(static_cast<int>(opt.id));
                    if (ImGui::Selectable(opt.name.c_str(), isSelected)) {
                        if (currentSampId != opt.id) {
                            currentSampId = opt.id;
                            changed = true;
                        }
                    }
                    if (isSelected) ImGui::SetItemDefaultFocus();
                    ImGui::PopID();
                }

                ImGui::EndCombo();
            }
        }

        ImGui::EndGroup();

        // 3. Subtle etched divider between channels
        if (drawBottomSeparator) {
            ImGui::Spacing();
            const ImVec2 sepPos = ImGui::GetCursorScreenPos();
            const float sepW = ImGui::GetContentRegionAvail().x;
            Syn::UI::DrawEtchedSeparator(ImGui::GetWindowDrawList(), sepPos.x, sepPos.x + sepW, sepPos.y + 3.0f);
            ImGui::Dummy(ImVec2(0.0f, 8.0f));
        }

        ImGui::PopID();
    }

    bool MaterialPropertiesView::MatchesFilter(const char* text) const {
        if (_searchBuffer[0] == '\0') return true;
        if (!text || text[0] == '\0') return false;
        return ToLowerStr(text).find(ToLowerStr(_searchBuffer)) != std::string::npos;
    }
}
