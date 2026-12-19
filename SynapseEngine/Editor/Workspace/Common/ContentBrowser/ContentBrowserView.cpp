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

#include "ContentBrowserView.h"
#include "Editor/Manager/EditorIcons.h"
#include "Editor/Style/EditorTheme.h"
#include "Editor/Style/DrawPrimitives.h"
#include "Editor/Widgets/CardWidget.h"
#include "Editor/Widgets/ItemCardWidget.h"
#include "Editor/Widgets/ItemCardContainerWidget.h"
#include "Editor/Widgets/SurfaceWidgets.h"
#include "Editor/Widgets/Controls.h"
#include "Editor/Widgets/ToggleWidget.h"
#include "Editor/Widgets/TreeRowWidget.h"

#include <imgui.h>
#include <imgui_internal.h>
#include <algorithm>
#include <cctype>
#include <cstring>
#include <format>
#include <sstream>

namespace Syn {

    namespace {
        void BeginStyledPopup() {
            const auto& p = Syn::UI::GetTheme().palette;
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.0f, 9.0f));
            ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 7.0f);
            ImGui::PushStyleColor(ImGuiCol_PopupBg, p.bgPopup);
            ImGui::PushStyleColor(ImGuiCol_Border, p.borderControl);
        }

        void EndStyledPopup() {
            ImGui::PopStyleColor(2);
            ImGui::PopStyleVar(2);
        }

        void AddTooltipRow(const char* label, const std::string& value, bool highlight = false) {
            const auto& theme = Syn::UI::GetTheme();
            const auto& p = theme.palette;
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::TextColored(p.textMuted, "%s", label);
            ImGui::TableSetColumnIndex(1);
            {
                Syn::UI::ScopedFont mono(theme.fonts.mono);
                ImGui::TextColored(highlight ? p.textPrimary : p.textSecondary, "%s", value.c_str());
            }
        }

        std::string ToUpperStr(const std::string& s) {
            std::string out = s;
            std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) {
                return static_cast<char>(std::toupper(c));
            });
            return out;
        }

        std::string ToLowerStr(const std::string& s) {
            std::string out = s;
            std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) {
                return static_cast<char>(std::tolower(c));
            });
            return out;
        }

        const char* GetSortModeLabel(ContentSortMode mode) {
            switch (mode) {
                case ContentSortMode::NameAsc:  return "Name (A - Z)";
                case ContentSortMode::NameDesc: return "Name (Z - A)";
                case ContentSortMode::TypeAsc:  return "Type (A - Z)";
                case ContentSortMode::TypeDesc: return "Type (Z - A)";
                case ContentSortMode::SizeDesc: return "Size (Largest)";
                case ContentSortMode::SizeAsc:  return "Size (Smallest)";
                default:                        return "Name (A - Z)";
            }
        }
    }

    ContentBrowserView::ContentBrowserView(IIconManager* iconManager, const std::string& windowTitle)
        : _iconManager(iconManager), _windowTitle(windowTitle) {}

    void ContentBrowserView::Draw(ContentBrowserViewModel& vm) {
        const ContentBrowserState& state = vm.GetState();

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));
        const ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;

        if (ImGui::Begin(_windowTitle.c_str(), nullptr, windowFlags)) {
            auto getCardState = [this](const char* name) -> bool& {
                std::string key(name);
                if (_cardStates.find(key) == _cardStates.end()) _cardStates[key] = true;
                return _cardStates[key];
            };

            RenderTopBar(vm, state);

            ImGui::Spacing();

            const float mainContentBottomY = ImGui::GetWindowPos().y + ImGui::GetWindowContentRegionMax().y;
            const float currentY = ImGui::GetCursorScreenPos().y;
            const float panelHeight = std::max(120.0f, mainContentBottomY - currentY - 4.0f);

            if (state.showFolderTree) {
                ImGui::BeginChild("LeftPanelContainer", ImVec2(_leftPanelWidth, panelHeight), false,
                    ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

                constexpr const char* CardFoldersTitle = "Folders";
                if (Syn::UI::BeginCard(CardFoldersTitle, SYN_ICON_FOLDER, getCardState(CardFoldersTitle))) {
                    RenderFolderTreePanel(vm, state, mainContentBottomY);
                }
                Syn::UI::EndCard();
                ImGui::EndChild();

                ImGui::SameLine(0.0f, 0.0f);

                // Subtle tactile vertical splitter
                const auto& p = Syn::UI::GetTheme().palette;
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
                ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0, 0, 0, 0));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, Syn::UI::WithAlpha(p.borderControl, 0.35f));
                ImGui::PushStyleColor(ImGuiCol_ButtonActive, Syn::UI::WithAlpha(p.accent, 0.55f));

                ImGui::Button("##ContentSplitter", ImVec2(6.0f, panelHeight));
                if (ImGui::IsItemHovered()) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
                if (ImGui::IsItemActive()) {
                    _leftPanelWidth += ImGui::GetIO().MouseDelta.x;
                    _leftPanelWidth = std::clamp(_leftPanelWidth, 160.0f, 520.0f);
                }

                ImGui::PopStyleColor(4);
                ImGui::SameLine(0.0f, 0.0f);
            }

            ImGui::BeginChild("RightPanelContainer", ImVec2(0.0f, panelHeight), false,
                ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

            constexpr const char* CardFilesTitle = "Content";
            if (Syn::UI::BeginCard(CardFilesTitle, SYN_ICON_FOLDER_OPEN, getCardState(CardFilesTitle))) {
                const float contentAvailH = std::max(60.0f, mainContentBottomY - ImGui::GetCursorScreenPos().y - 12.0f);

                if (Syn::UI::BeginInsetPanel("ContentGridScroll", ImVec2(0.0f, contentAvailH), ImVec2(8.0f, 8.0f), 0)) {
                    if (state.filteredEntries.empty()) {
                        const auto& p = Syn::UI::GetTheme().palette;
                        const bool isFiltered = !state.searchQuery.empty() || state.assetFilter != ContentAssetFilter::All;
                        const char* msg = isFiltered ? "No matching assets in this folder." : "This folder is empty.";
                        const ImVec2 textSize = ImGui::CalcTextSize(msg);
                        const ImVec2 avail = ImGui::GetContentRegionAvail();
                        ImGui::SetCursorPos(ImVec2(
                            std::max(12.0f, (avail.x - textSize.x) * 0.5f),
                            std::max(18.0f, (avail.y - textSize.y) * 0.42f)
                        ));
                        ImGui::TextColored(p.textMuted, "%s", msg);

                        if (isFiltered) {
                            const char* clearLbl = "Clear Filters";
                            const float btnW = ImGui::CalcTextSize(clearLbl).x + 24.0f;
                            ImGui::SetCursorPosX(std::max(12.0f, (avail.x - btnW) * 0.5f));
                            if (Syn::UI::BeveledButton(clearLbl, ImVec2(btnW, 0.0f))) {
                                vm.Dispatch(SetSearchQueryIntent{ "" });
                                vm.Dispatch(SetAssetFilterIntent{ ContentAssetFilter::All });
                            }
                        }
                    } else if (state.viewMode == ContentViewMode::Grid) {
                        RenderContentGrid(vm, state);
                    } else {
                        RenderContentList(vm, state);
                    }

                    // Click empty space to deselect
                    if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && ImGui::IsWindowHovered() && !ImGui::IsAnyItemHovered()) {
                        vm.Dispatch(SelectEntryIntent{ "" });
                    }

                    // Empty-area right-click context menu
                    BeginStyledPopup();
                    if (ImGui::BeginPopupContextWindow("##ContentEmptyCtx",
                        ImGuiPopupFlags_MouseButtonRight | ImGuiPopupFlags_NoOpenOverItems)) {
                        DrawEmptyContextMenu(vm, state);
                        ImGui::EndPopup();
                    }
                    EndStyledPopup();
                }
                Syn::UI::EndInsetPanel();
            }
            Syn::UI::EndCard();
            ImGui::EndChild();

            RenderNewFolderPopup(vm);
        }

        ImGui::End();
        ImGui::PopStyleVar();
    }

    void ContentBrowserView::RenderTopBar(ContentBrowserViewModel& vm, const ContentBrowserState& state) {
        const float barH = ImGui::GetFrameHeight();
        const ImVec2 btnSize(barH + 2.0f, barH);
        constexpr float kBtnGap = 3.0f;

        ImGui::BeginChild("ContentTopBar", ImVec2(0.0f, barH), false,
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

        // 1. Navigation controls
        ImGui::BeginDisabled(!state.canGoBack);
        if (Syn::UI::IconButton("##CbBack", SYN_ICON_ARROW_LEFT, "Back", false, btnSize)) {
            vm.Dispatch(NavigateBackIntent{});
        }
        ImGui::EndDisabled();

        ImGui::SameLine(0.0f, kBtnGap);
        ImGui::BeginDisabled(!state.canGoForward);
        if (Syn::UI::IconButton("##CbForward", SYN_ICON_ARROW_RIGHT, "Forward", false, btnSize)) {
            vm.Dispatch(NavigateForwardIntent{});
        }
        ImGui::EndDisabled();

        ImGui::SameLine(0.0f, kBtnGap);
        ImGui::BeginDisabled(!state.canGoUp);
        if (Syn::UI::IconButton("##CbUp", SYN_ICON_ARROW_UP, "Up to parent folder", false, btnSize)) {
            vm.Dispatch(NavigateUpIntent{});
        }
        ImGui::EndDisabled();

        ImGui::SameLine(0.0f, kBtnGap);
        if (Syn::UI::IconButton("##CbHome", SYN_ICON_HOME, "Go to Assets root", false, btnSize)) {
            vm.Dispatch(NavigateHomeIntent{});
        }

        ImGui::SameLine(0.0f, kBtnGap);
        if (Syn::UI::IconButton("##CbRefresh", SYN_ICON_SYNC, "Refresh directory", false, btnSize)) {
            vm.Dispatch(RefreshDirectoryIntent{});
        }

        ImGui::SameLine(0.0f, kBtnGap);
        if (Syn::UI::IconButton("##CbToggleTree", SYN_ICON_COLUMNS,
            state.showFolderTree ? "Hide Folders panel" : "Show Folders panel",
            state.showFolderTree, btnSize)) {
            vm.Dispatch(ToggleFolderTreeIntent{ !state.showFolderTree });
        }

        ImGui::SameLine(0.0f, 8.0f);

        // 2. Measure right-side controls so Breadcrumbs and Search share remaining space cleanly
        const float availAfterNav = ImGui::GetContentRegionAvail().x;
        const float rightButtonsW = (btnSize.x * 3.0f) + (kBtnGap * 2.0f);
        const bool showSearch = (availAfterNav > rightButtonsW + 170.0f);
        const float searchW = showSearch ? std::clamp(availAfterNav * 0.28f, 130.0f, 220.0f) : 0.0f;
        const float rightTotalW = rightButtonsW + (showSearch ? (searchW + 8.0f) : 0.0f);
        const float breadcrumbW = std::max(64.0f, availAfterNav - rightTotalW - 8.0f);

        RenderBreadCrumbs(vm, state, breadcrumbW);

        // 3. Search bar
        if (showSearch) {
            ImGui::SameLine(0.0f, 8.0f);
            char searchBuf[256];
            std::strncpy(searchBuf, state.searchQuery.c_str(), sizeof(searchBuf));
            searchBuf[sizeof(searchBuf) - 1] = '\0';

            if (Syn::UI::SearchInput("##CbSearch",
                state.recursiveSearch ? "Search recursively..." : "Search assets...",
                searchBuf, sizeof(searchBuf), searchW)) {
                vm.Dispatch(SetSearchQueryIntent{ std::string(searchBuf) });
            }
        }

        // 4. Filter, View Mode, and Settings buttons
        ImGui::SameLine(0.0f, 8.0f);
        const bool filterActive = (state.assetFilter != ContentAssetFilter::All);
        const std::string filterTip = filterActive
            ? std::format("Filter: {}", ContentBrowserViewModel::GetFilterLabel(state.assetFilter))
            : std::string("Filter by asset type");
        if (Syn::UI::IconButton("##CbFilter", SYN_ICON_FILTER, filterTip.c_str(), filterActive, btnSize)) {
            ImGui::OpenPopup("ContentFilterPopup");
        }
        RenderFilterPopup(vm, state);

        ImGui::SameLine(0.0f, kBtnGap);
        const bool isList = (state.viewMode == ContentViewMode::List);
        if (Syn::UI::IconButton("##CbViewMode",
            isList ? SYN_ICON_TH : SYN_ICON_LIST,
            isList ? "Switch to Grid View" : "Switch to Details List View",
            false, btnSize)) {
            vm.Dispatch(SetViewModeIntent{ isList ? ContentViewMode::Grid : ContentViewMode::List });
        }

        ImGui::SameLine(0.0f, kBtnGap);
        if (Syn::UI::IconButton("##CbSettings", SYN_ICON_COG, "Content Browser Settings", false, btnSize)) {
            ImGui::OpenPopup("ContentBrowserSettingsPopup");
        }
        RenderSettingsPopup(vm, state);

        ImGui::EndChild();
    }

    void ContentBrowserView::RenderBreadCrumbs(ContentBrowserViewModel& vm, const ContentBrowserState& state, float maxWidth) {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;
        const float barH = ImGui::GetFrameHeight();
        const float rounding = theme.metrics.controlRounding;

        const ImVec2 wellMin = ImGui::GetCursorScreenPos();
        const ImVec2 wellMax(wellMin.x + maxWidth, wellMin.y + barH);
        ImDrawList* dl = ImGui::GetWindowDrawList();
        Syn::UI::DrawInsetWell(dl, wellMin, wellMax, Syn::UI::ToU32(p.bgInset), Syn::UI::ToU32(p.borderDark), rounding);

        auto segments = BuildBreadcrumbSegments(state);

        ImGui::BeginChild("##BreadCrumbsWell", ImVec2(maxWidth, barH), false,
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

        if (!segments.empty()) {
            constexpr float kPadX = 6.0f;
            constexpr float kSegPadX = 6.0f;
            constexpr float kChevSlotW = 14.0f;
            constexpr float kRootIconSlotW = 18.0f;
            constexpr float kRootIconGap = 5.0f;
            const float ellipsisBtnW = ImGui::CalcTextSize(SYN_ICON_ELLIPSIS_H).x + kSegPadX * 2.0f;

            std::vector<float> segWidths(segments.size(), 0.0f);
            for (size_t i = 0; i < segments.size(); ++i) {
                const float iconW = (i == 0) ? (kRootIconSlotW + kRootIconGap) : 0.0f;
                segWidths[i] = iconW + ImGui::CalcTextSize(segments[i].label.c_str()).x + kSegPadX * 2.0f;
            }

            // Compute rightmost contiguous suffix that fits cleanly inside maxWidth
            const float innerMaxW = std::max(32.0f, maxWidth - kPadX * 2.0f);
            size_t firstVisible = 0;
            float totalW = 0.0f;
            for (size_t i = 0; i < segments.size(); ++i) {
                totalW += segWidths[i] + (i > 0 ? kChevSlotW : 0.0f);
            }

            bool hasOverflow = false;
            if (totalW > innerMaxW && segments.size() > 1) {
                hasOverflow = true;
                float usedW = ellipsisBtnW + kChevSlotW;
                firstVisible = segments.size() - 1;
                usedW += segWidths[firstVisible];

                while (firstVisible > 0) {
                    const size_t candidate = firstVisible - 1;
                    const float needed = segWidths[candidate] + kChevSlotW;
                    if (usedW + needed <= innerMaxW) {
                        usedW += needed;
                        firstVisible = candidate;
                    } else {
                        break;
                    }
                }
                if (firstVisible == 0) {
                    hasOverflow = false;
                }
            }

            ImDrawList* childDl = ImGui::GetWindowDrawList();
            const auto drawChevron = [&](float slotW) {
                const ImVec2 pos = ImGui::GetCursorScreenPos();
                ImGui::Dummy(ImVec2(slotW, barH));
                const float cx = std::floor(pos.x + slotW * 0.5f) + 0.5f;
                const float cy = std::floor(pos.y + barH * 0.5f) + 0.5f;
                const ImVec2 pts[3] = {
                    ImVec2(cx - 2.0f, cy - 3.5f),
                    ImVec2(cx + 2.0f, cy),
                    ImVec2(cx - 2.0f, cy + 3.5f)
                };
                childDl->AddPolyline(pts, 3, Syn::UI::ToU32(p.textMuted), ImDrawFlags_None, 1.4f);
            };

            const auto drawSegmentPill = [&](const char* id, const std::string& text, bool withFolderIcon, bool isLast, float width) -> bool {
                const ImVec2 min = ImGui::GetCursorScreenPos();
                const ImVec2 max(min.x + width, min.y + barH);
                const bool clicked = ImGui::InvisibleButton(id, ImVec2(width, barH));
                const bool hovered = ImGui::IsItemHovered();
                const bool held = ImGui::IsItemActive();

                if (held || hovered) {
                    childDl->AddRectFilled(
                        ImVec2(min.x, min.y + 2.0f),
                        ImVec2(max.x, max.y - 2.0f),
                        Syn::UI::ToU32(held ? p.bgControlActive : p.bgControlHover),
                        3.5f
                    );
                }

                float curX = min.x + kSegPadX;
                const ImVec4 textCol = isLast ? p.textPrimary : (hovered ? p.textPrimary : p.textSecondary);

                if (withFolderIcon) {
                    const ImVec2 iconSize = ImGui::CalcTextSize(SYN_ICON_FOLDER);
                    ImVec2 iconPos(
                        curX + (kRootIconSlotW - iconSize.x) * 0.5f,
                        min.y + (barH - iconSize.y) * 0.5f
                    );
                    unsigned int cp = 0;
                    const int bytes = ImTextCharFromUtf8(&cp, SYN_ICON_FOLDER, nullptr);
                    if (bytes > 0 && SYN_ICON_FOLDER[bytes] == '\0' && cp != 0) {
                        if (ImFontBaked* baked = ImGui::GetFontBaked()) {
                            if (const ImFontGlyph* g = baked->FindGlyphNoFallback(static_cast<ImWchar>(cp))) {
                                iconPos.x = std::floor(curX + kRootIconSlotW * 0.5f - (g->X0 + g->X1) * 0.5f);
                                iconPos.y = std::floor(min.y + barH * 0.5f - (g->Y0 + g->Y1) * 0.5f);
                            }
                        }
                    }
                    childDl->AddText(ImGui::GetFont(), ImGui::GetFontSize(), iconPos, Syn::UI::ToU32(textCol), SYN_ICON_FOLDER);
                    curX += kRootIconSlotW + kRootIconGap;
                }

                {
                    Syn::UI::ScopedFont segFont((isLast && theme.fonts.medium) ? theme.fonts.medium : theme.fonts.regular);
                    const ImVec2 textSize = ImGui::CalcTextSize(text.c_str());
                    childDl->AddText(
                        ImGui::GetFont(),
                        ImGui::GetFontSize(),
                        ImVec2(std::floor(curX), std::floor(min.y + (barH - textSize.y) * 0.5f)),
                        Syn::UI::ToU32(textCol),
                        text.c_str()
                    );
                }

                return clicked;
            };

            ImGui::SetCursorPos(ImVec2(kPadX, 0.0f));

            if (hasOverflow) {
                if (drawSegmentPill("##CbOverflow", SYN_ICON_ELLIPSIS_H, false, false, ellipsisBtnW)) {
                    ImGui::OpenPopup("BreadcrumbOverflowPopup");
                }
                if (ImGui::IsItemHovered()) {
                    ImGui::SetTooltip("Show parent folders");
                }

                BeginStyledPopup();
                if (ImGui::BeginPopup("BreadcrumbOverflowPopup")) {
                    for (size_t i = 0; i < firstVisible; ++i) {
                        ImGui::PushID(static_cast<int>(i));
                        const std::string itemLabel = std::string(SYN_ICON_FOLDER) + "  " + segments[i].label;
                        if (ImGui::MenuItem(itemLabel.c_str())) {
                            vm.Dispatch(ChangeDirectoryIntent{ segments[i].fullPath });
                        }
                        ImGui::PopID();
                    }
                    ImGui::EndPopup();
                }
                EndStyledPopup();

                ImGui::SameLine(0.0f, 0.0f);
                drawChevron(kChevSlotW);
                ImGui::SameLine(0.0f, 0.0f);
            }

            for (size_t i = firstVisible; i < segments.size(); ++i) {
                const bool isLast = (i + 1 == segments.size());

                ImGui::PushID(static_cast<int>(i));
                if (drawSegmentPill("##Seg", segments[i].label, i == 0, isLast, segWidths[i]) && !isLast) {
                    vm.Dispatch(ChangeDirectoryIntent{ segments[i].fullPath });
                }
                ImGui::PopID();

                if (!isLast) {
                    ImGui::SameLine(0.0f, 0.0f);
                    drawChevron(kChevSlotW);
                    ImGui::SameLine(0.0f, 0.0f);
                }
            }
        }

        ImGui::EndChild();
    }

    void ContentBrowserView::RenderFilterPopup(ContentBrowserViewModel& vm, const ContentBrowserState& state) {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;

        BeginStyledPopup();
        if (ImGui::BeginPopup("ContentFilterPopup")) {
            {
                Syn::UI::ScopedFont titleFont(theme.fonts.semiBold);
                ImGui::TextColored(p.textPrimary, "Filter Assets");
            }
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            constexpr ContentAssetFilter kFilters[] = {
                ContentAssetFilter::All,
                ContentAssetFilter::Folders,
                ContentAssetFilter::Models,
                ContentAssetFilter::Textures,
                ContentAssetFilter::Shaders,
                ContentAssetFilter::Audio,
                ContentAssetFilter::Video,
                ContentAssetFilter::Data
            };

            for (ContentAssetFilter f : kFilters) {
                const bool selected = (state.assetFilter == f);
                if (ImGui::MenuItem(ContentBrowserViewModel::GetFilterLabel(f), nullptr, selected)) {
                    vm.Dispatch(SetAssetFilterIntent{ f });
                }
            }

            ImGui::EndPopup();
        }
        EndStyledPopup();
    }

    void ContentBrowserView::RenderSettingsPopup(ContentBrowserViewModel& vm, const ContentBrowserState& state) {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;

        BeginStyledPopup();
        ImGui::SetNextWindowSizeConstraints(ImVec2(270.0f, 0.0f), ImVec2(340.0f, 520.0f));
        if (ImGui::BeginPopup("ContentBrowserSettingsPopup")) {
            {
                Syn::UI::ScopedFont titleFont(theme.fonts.semiBold);
                ImGui::TextColored(p.textPrimary, "Content Browser Settings");
            }
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            // Thumbnail Size
            ImGui::TextColored(p.textSecondary, "Thumbnail Size");
            float thumbSize = state.thumbnailSize;
            ImGui::SetNextItemWidth(-1.0f);
            if (Syn::UI::SliderFloat("##CbThumbSize", &thumbSize, 56.0f, 160.0f, "%.0f px")) {
                vm.Dispatch(SetThumbnailSizeIntent{ thumbSize });
            }

            ImGui::Spacing();

            // View Mode
            ImGui::TextColored(p.textSecondary, "View Mode");
            const float halfW = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
            if (Syn::UI::ToggleButton(SYN_ICON_TH " Grid", state.viewMode == ContentViewMode::Grid, ImVec2(halfW, 28.0f))) {
                vm.Dispatch(SetViewModeIntent{ ContentViewMode::Grid });
            }
            ImGui::SameLine();
            if (Syn::UI::ToggleButton(SYN_ICON_LIST " List", state.viewMode == ContentViewMode::List, ImVec2(halfW, 28.0f))) {
                vm.Dispatch(SetViewModeIntent{ ContentViewMode::List });
            }

            ImGui::Spacing();

            // Sort Mode
            ImGui::TextColored(p.textSecondary, "Sort By");
            ImGui::SetNextItemWidth(-1.0f);
            if (ImGui::BeginCombo("##CbSortMode", GetSortModeLabel(state.sortMode))) {
                constexpr ContentSortMode kModes[] = {
                    ContentSortMode::NameAsc,
                    ContentSortMode::NameDesc,
                    ContentSortMode::TypeAsc,
                    ContentSortMode::TypeDesc,
                    ContentSortMode::SizeDesc,
                    ContentSortMode::SizeAsc
                };
                for (ContentSortMode mode : kModes) {
                    const bool isSel = (state.sortMode == mode);
                    if (ImGui::Selectable(GetSortModeLabel(mode), isSel)) {
                        vm.Dispatch(SetSortModeIntent{ mode });
                    }
                    if (isSel) ImGui::SetItemDefaultFocus();
                }
                ImGui::EndCombo();
            }

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            bool showFolders = state.showFolderTree;
            if (Syn::UI::Checkbox("Show Folders Panel", &showFolders)) {
                vm.Dispatch(ToggleFolderTreeIntent{ showFolders });
            }

            bool showExt = state.showFileExtensions;
            if (Syn::UI::Checkbox("Show File Extensions", &showExt)) {
                vm.Dispatch(SetShowFileExtensionsIntent{ showExt });
            }

            bool showHidden = state.showHiddenFiles;
            if (Syn::UI::Checkbox("Show Hidden Files", &showHidden)) {
                vm.Dispatch(SetShowHiddenFilesIntent{ showHidden });
            }

            bool recSearch = state.recursiveSearch;
            if (Syn::UI::Checkbox("Recursive Search", &recSearch)) {
                vm.Dispatch(SetRecursiveSearchIntent{ recSearch });
            }

            bool restrictRoot = state.restrictToProjectRoot;
            if (Syn::UI::Checkbox("Restrict to Assets Root", &restrictRoot)) {
                vm.Dispatch(SetRestrictToProjectRootIntent{ restrictRoot });
            }

            ImGui::EndPopup();
        }
        EndStyledPopup();
    }

    void ContentBrowserView::RenderNewFolderPopup(ContentBrowserViewModel& vm) {
        if (_openNewFolderPopup) {
            ImGui::OpenPopup("NewFolderModal");
            _openNewFolderPopup = false;
        }

        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;

        BeginStyledPopup();
        ImGui::SetNextWindowSize(ImVec2(300.0f, 0.0f), ImGuiCond_Appearing);
        if (ImGui::BeginPopupModal("NewFolderModal", nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar)) {
            {
                Syn::UI::ScopedFont titleFont(theme.fonts.semiBold);
                ImGui::TextColored(p.textPrimary, SYN_ICON_FOLDER_PLUS "  Create New Folder");
            }
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            if (ImGui::IsWindowAppearing()) {
                ImGui::SetKeyboardFocusHere();
            }
            ImGui::SetNextItemWidth(-1.0f);
            const bool enterPressed = ImGui::InputTextWithHint("##NewFolderName", "Folder name...", _newFolderBuffer, sizeof(_newFolderBuffer),
                ImGuiInputTextFlags_EnterReturnsTrue);

            ImGui::Spacing();

            const bool validName = (_newFolderBuffer[0] != '\0');
            const float halfW = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;

            ImGui::BeginDisabled(!validName);
            if ((Syn::UI::BeveledButton("Create", ImVec2(halfW, 0.0f), true) || (enterPressed && validName))) {
                vm.Dispatch(CreateFolderIntent{ std::string(_newFolderBuffer) });
                _newFolderBuffer[0] = '\0';
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndDisabled();

            ImGui::SameLine();
            if (Syn::UI::BeveledButton("Cancel", ImVec2(halfW, 0.0f), false) || ImGui::IsKeyPressed(ImGuiKey_Escape)) {
                _newFolderBuffer[0] = '\0';
                ImGui::CloseCurrentPopup();
            }

            ImGui::EndPopup();
        }
        EndStyledPopup();
    }

    void ContentBrowserView::RenderFolderTreePanel(ContentBrowserViewModel& vm, const ContentBrowserState& state, float panelBottomY) {
        const float treeHeight = std::max(60.0f, panelBottomY - ImGui::GetCursorScreenPos().y - 12.0f);

        if (Syn::UI::BeginInsetPanel("FolderTreeScroll", ImVec2(0.0f, treeHeight), ImVec2(6.0f, 6.0f), 0)) {
            if (state.flatFolderNodes.empty()) {
                ImGui::SetCursorPos(ImVec2(10.0f, 10.0f));
                ImGui::TextDisabled("No folders available.");
            } else {
                constexpr float kRowHeight = 26.0f;
                constexpr float kRowSpacing = 2.0f;
                ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, kRowSpacing));

                const auto nodes = state.flatFolderNodes;
                ImGuiListClipper clipper;
                clipper.Begin(static_cast<int>(nodes.size()), kRowHeight + kRowSpacing);

                while (clipper.Step()) {
                    for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row) {
                        const FolderTreeNode& node = nodes[row];

                        Syn::UI::TreeRowDesc desc{};
                        desc.id = node.id;
                        desc.label = node.name.c_str();
                        desc.icon = (node.isExpanded || node.isSelected) ? SYN_ICON_FOLDER_OPEN : SYN_ICON_FOLDER;
                        desc.depth = node.depth;
                        desc.isLastSibling = node.isLastSibling;
                        desc.ancestorContinueMask = node.ancestorContinueMask;
                        desc.hasChildren = node.hasChildren;
                        desc.isExpanded = node.isExpanded;
                        desc.isSelected = node.isSelected;
                        desc.showVisibilityToggle = false;
                        desc.showLockToggle = false;
                        desc.rowHeight = kRowHeight;

                        desc.onContextMenu = [this, &vm, &node, &state]() {
                            if (ImGui::MenuItem(SYN_ICON_FOLDER_OPEN "  Open")) {
                                vm.Dispatch(ChangeDirectoryIntent{ node.path });
                            }
                            if (ImGui::MenuItem(SYN_ICON_FOLDER_PLUS "  New Folder...")) {
                                vm.Dispatch(ChangeDirectoryIntent{ node.path });
                                _newFolderBuffer[0] = '\0';
                                _openNewFolderPopup = true;
                            }
                            ImGui::Separator();
                            if (ImGui::MenuItem(SYN_ICON_EXPAND_ALL "  Expand All")) {
                                vm.Dispatch(ExpandAllFoldersIntent{});
                            }
                            if (ImGui::MenuItem(SYN_ICON_COLLAPSE_ALL "  Collapse All")) {
                                vm.Dispatch(CollapseAllFoldersIntent{});
                            }
                            ImGui::Separator();
                            if (ImGui::MenuItem(SYN_ICON_COPY "  Copy Relative Path")) {
                                const std::string rel = GetRelativeDisplayPath(node.path, state.rootPath);
                                ImGui::SetClipboardText(rel.c_str());
                            }
                            if (ImGui::MenuItem(SYN_ICON_COPY "  Copy Full Path")) {
                                ImGui::SetClipboardText(node.path.c_str());
                            }
                            ImGui::Separator();
                            if (ImGui::MenuItem(SYN_ICON_SYNC "  Refresh")) {
                                vm.Dispatch(RefreshDirectoryIntent{});
                            }
                        };

                        const Syn::UI::TreeRowResult res = Syn::UI::DrawTreeRow(desc);
                        if (res.toggleExpand) {
                            vm.Dispatch(ToggleFolderExpandIntent{ node.path });
                        }
                        if (res.clicked) {
                            vm.Dispatch(ChangeDirectoryIntent{ node.path });
                        }
                    }
                }

                ImGui::PopStyleVar();
            }

            // Right-click on empty area inside Folders panel
            BeginStyledPopup();
            if (ImGui::BeginPopupContextWindow("##FolderTreeEmptyCtx",
                ImGuiPopupFlags_MouseButtonRight | ImGuiPopupFlags_NoOpenOverItems)) {
                if (ImGui::MenuItem(SYN_ICON_FOLDER_PLUS "  New Folder...")) {
                    _newFolderBuffer[0] = '\0';
                    _openNewFolderPopup = true;
                }
                ImGui::Separator();
                if (ImGui::MenuItem(SYN_ICON_EXPAND_ALL "  Expand All")) {
                    vm.Dispatch(ExpandAllFoldersIntent{});
                }
                if (ImGui::MenuItem(SYN_ICON_COLLAPSE_ALL "  Collapse All")) {
                    vm.Dispatch(CollapseAllFoldersIntent{});
                }
                ImGui::Separator();
                if (ImGui::MenuItem(SYN_ICON_SYNC "  Refresh")) {
                    vm.Dispatch(RefreshDirectoryIntent{});
                }
                ImGui::EndPopup();
            }
            EndStyledPopup();
        }
        Syn::UI::EndInsetPanel();
    }

    void ContentBrowserView::RenderContentGrid(ContentBrowserViewModel& vm, const ContentBrowserState& state) {
        const auto entries = state.filteredEntries;
        const bool showExt = state.showFileExtensions;
        const std::string rootPath = state.rootPath;

        Syn::UI::ItemCardContainer("ContentGrid", static_cast<int>(entries.size()), state.thumbnailSize,
            [&](int index) {
                const FileEntry& entry = entries[index];
                const AssetVisualStyle style = GetVisualStyleForEntry(entry);
                const std::string title = GetDisplayTitle(entry, showExt);

                Syn::UI::ItemCardDesc desc;
                desc.id = entry.path.c_str();
                desc.title = title.c_str();
                desc.texture = 0; // Use crisp theme-aligned studio vector icon cards
                desc.glyph = style.glyph;
                desc.glyphColor = style.color;
                desc.accentColor = style.color;
                desc.badge = style.badge.empty() ? nullptr : style.badge.c_str();
                desc.selected = (state.selectedPath == entry.path);

                desc.events.onClick = [&vm, &entry]() {
                    vm.Dispatch(SelectEntryIntent{ entry.path });
                };

                desc.events.onDoubleClick = [&vm, &entry]() {
                    if (entry.isDirectory) {
                        vm.Dispatch(ChangeDirectoryIntent{ entry.path });
                    }
                };

                desc.events.onDragDropSource = [&entry]() {
                    const std::string payloadType = GetPayloadType(entry.extension);
                    ImGui::SetDragDropPayload(payloadType.c_str(), entry.path.c_str(), entry.path.size() + 1);
                    ImGui::TextUnformatted(entry.name.c_str());
                };

                desc.events.onContextMenu = [this, &vm, &entry, &rootPath]() {
                    DrawEntryContextMenu(vm, entry, rootPath);
                };

                desc.events.onTooltip = [this, &entry, &rootPath]() {
                    DrawEntryTooltip(entry, rootPath);
                };

                Syn::UI::ItemCard(desc, state.thumbnailSize);
            }, 10.0f);
    }

    void ContentBrowserView::RenderContentList(ContentBrowserViewModel& vm, const ContentBrowserState& state) {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;
        const auto entries = state.filteredEntries;

        const ImGuiTableFlags tableFlags =
            ImGuiTableFlags_BordersInnerV |
            ImGuiTableFlags_PadOuterX |
            ImGuiTableFlags_Resizable |
            ImGuiTableFlags_Sortable |
            ImGuiTableFlags_SizingStretchProp |
            ImGuiTableFlags_NoSavedSettings;

        ImGui::PushStyleColor(ImGuiCol_TableHeaderBg, p.bgInset);
        ImGui::PushStyleColor(ImGuiCol_TableBorderLight, p.borderSubtle);
        ImGui::PushStyleColor(ImGuiCol_TableBorderStrong, p.borderDark);
        ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(8.0f, 3.0f));

        if (ImGui::BeginTable("##ContentDetailsTable", 3, tableFlags)) {
            ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_DefaultSort, 0.56f, 0);
            ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthStretch, 0.24f, 1);
            ImGui::TableSetupColumn("Size", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_PreferSortDescending, 0.20f, 2);

            if (ImGuiTableSortSpecs* sortSpecs = ImGui::TableGetSortSpecs()) {
                if (sortSpecs->SpecsDirty) {
                    sortSpecs->SpecsDirty = false;
                    if (sortSpecs->SpecsCount > 0) {
                        const ImGuiTableColumnSortSpecs& spec = sortSpecs->Specs[0];
                        const bool asc = (spec.SortDirection == ImGuiSortDirection_Ascending);
                        if (spec.ColumnUserID == 0) {
                            vm.Dispatch(SetSortModeIntent{ asc ? ContentSortMode::NameAsc : ContentSortMode::NameDesc });
                        } else if (spec.ColumnUserID == 1) {
                            vm.Dispatch(SetSortModeIntent{ asc ? ContentSortMode::TypeAsc : ContentSortMode::TypeDesc });
                        } else {
                            vm.Dispatch(SetSortModeIntent{ asc ? ContentSortMode::SizeAsc : ContentSortMode::SizeDesc });
                        }
                    }
                }
            }

            // Native right-aligned sortable headers matching Performance Profiler & Memory Monitor
            ImGui::TableNextRow(ImGuiTableRowFlags_Headers);
            for (int col = 0; col < 3; ++col) {
                ImGui::TableSetColumnIndex(col);
                Syn::UI::ScopedFont headerFont(theme.fonts.semiBold);
                ImGui::PushStyleColor(ImGuiCol_Text, p.textSecondary);
                ImGui::TableHeader(ImGui::TableGetColumnName(col));
                ImGui::PopStyleColor();
            }

            // Subtle etched divider separating table headers from rows
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            {
                const ImVec2 p0 = ImGui::GetCursorScreenPos();
                const float fullW = ImGui::GetWindowWidth() - 16.0f;
                Syn::UI::DrawEtchedSeparator(ImGui::GetWindowDrawList(), p0.x - 4.0f, p0.x - 4.0f + fullW, p0.y + 1.0f);
                ImGui::Dummy(ImVec2(0.0f, 4.0f));
            }

            ImGuiListClipper clipper;
            clipper.Begin(static_cast<int>(entries.size()));
            while (clipper.Step()) {
                for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i) {
                    const FileEntry& entry = entries[i];
                    const AssetVisualStyle style = GetVisualStyleForEntry(entry);
                    const bool isSelected = (state.selectedPath == entry.path);
                    const std::string displayTitle = GetDisplayTitle(entry, state.showFileExtensions);

                    ImGui::TableNextRow(ImGuiTableRowFlags_None, 26.0f);
                    ImGui::PushID(entry.path.c_str());

                    ImGui::TableSetColumnIndex(0);
                    const float col0StartX = ImGui::GetCursorPosX();
                    const float rowStartY = ImGui::GetCursorPosY();
                    const float textOffsetY = std::max(0.0f, (24.0f - ImGui::GetTextLineHeight()) * 0.5f);

                    ImGui::PushStyleColor(ImGuiCol_Header, Syn::UI::WithAlpha(p.accent, 0.24f));
                    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, p.bgSurfaceHover);
                    ImGui::PushStyleColor(ImGuiCol_HeaderActive, Syn::UI::WithAlpha(p.accentActive, 0.30f));

                    const bool clicked = ImGui::Selectable("##RowSelect", isSelected,
                        ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap,
                        ImVec2(0.0f, 24.0f));
                    const bool hovered = ImGui::IsItemHovered();
                    const bool doubleClicked = hovered && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left);
                    const bool rightClicked = hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Right);

                    ImGui::PopStyleColor(3);

                    if (clicked || rightClicked) {
                        vm.Dispatch(SelectEntryIntent{ entry.path });
                    }
                    if (doubleClicked && entry.isDirectory) {
                        vm.Dispatch(ChangeDirectoryIntent{ entry.path });
                    }

                    if (ImGui::BeginDragDropSource()) {
                        const std::string payloadType = GetPayloadType(entry.extension);
                        ImGui::SetDragDropPayload(payloadType.c_str(), entry.path.c_str(), entry.path.size() + 1);
                        ImGui::TextUnformatted(entry.name.c_str());
                        ImGui::EndDragDropSource();
                    }

                    BeginStyledPopup();
                    if (ImGui::BeginPopupContextItem("##ListRowCtx")) {
                        DrawEntryContextMenu(vm, entry, state.rootPath);
                        ImGui::EndPopup();
                    }
                    EndStyledPopup();

                    if (hovered) {
                        DrawEntryTooltip(entry, state.rootPath);
                    }

                    ImGui::SetCursorPos(ImVec2(col0StartX + 4.0f, rowStartY + textOffsetY));
                    ImGui::TextColored(style.color, "%s", style.glyph ? style.glyph : SYN_ICON_FILE);
                    ImGui::SameLine(0.0f, 8.0f);
                    ImGui::SetCursorPosY(rowStartY + textOffsetY);
                    ImGui::TextColored(isSelected || hovered ? p.textPrimary : p.textSecondary, "%s", displayTitle.c_str());

                    ImGui::TableSetColumnIndex(1);
                    ImGui::SetCursorPosY(rowStartY + textOffsetY);
                    const std::string typeLabel = ContentBrowserViewModel::GetEntryTypeLabel(entry);
                    ImGui::TextColored(p.textMuted, "%s", typeLabel.c_str());

                    ImGui::TableSetColumnIndex(2);
                    ImGui::SetCursorPosY(rowStartY + textOffsetY);
                    {
                        Syn::UI::ScopedFont mono(theme.fonts.mono);
                        if (entry.isDirectory) {
                            ImGui::TextColored(p.textMuted, "--");
                        } else {
                            const std::string sizeStr = FormatFileSize(entry.sizeBytes);
                            ImGui::TextColored(p.textSecondary, "%s", sizeStr.c_str());
                        }
                    }

                    ImGui::PopID();
                }
            }

            ImGui::EndTable();
        }

        ImGui::PopStyleVar();
        ImGui::PopStyleColor(3);
    }

    void ContentBrowserView::DrawEntryTooltip(const FileEntry& entry, const std::string& rootPath) const {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;

        BeginStyledPopup();
        if (ImGui::BeginTooltip()) {
            {
                Syn::UI::ScopedFont titleFont(theme.fonts.semiBold);
                ImGui::TextColored(p.textPrimary, "%s", entry.name.c_str());
            }
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            if (ImGui::BeginTable("##CbEntryTip", 2, ImGuiTableFlags_SizingFixedFit)) {
                AddTooltipRow("Type", ContentBrowserViewModel::GetEntryTypeLabel(entry), true);
                if (!entry.isDirectory) {
                    AddTooltipRow("Size", FormatFileSize(entry.sizeBytes));
                    if (!entry.extension.empty()) {
                        AddTooltipRow("Extension", ToUpperStr(entry.extension.substr(1)));
                    }
                }
                AddTooltipRow("Path", GetRelativeDisplayPath(entry.path, rootPath));
                ImGui::EndTable();
            }

            ImGui::EndTooltip();
        }
        EndStyledPopup();
    }

    void ContentBrowserView::DrawEntryContextMenu(ContentBrowserViewModel& vm, const FileEntry& entry, const std::string& rootPath) {
        if (entry.isDirectory) {
            if (ImGui::MenuItem(SYN_ICON_FOLDER_OPEN "  Open Folder")) {
                vm.Dispatch(ChangeDirectoryIntent{ entry.path });
            }
            ImGui::Separator();
        }

        if (ImGui::MenuItem(SYN_ICON_COPY "  Copy Relative Path")) {
            const std::string rel = GetRelativeDisplayPath(entry.path, rootPath);
            ImGui::SetClipboardText(rel.c_str());
        }
        if (ImGui::MenuItem(SYN_ICON_COPY "  Copy Full Path")) {
            ImGui::SetClipboardText(entry.path.c_str());
        }
        if (ImGui::MenuItem(SYN_ICON_COPY "  Copy Name")) {
            ImGui::SetClipboardText(entry.name.c_str());
        }
        ImGui::Separator();
        if (ImGui::MenuItem(SYN_ICON_SYNC "  Refresh")) {
            vm.Dispatch(RefreshDirectoryIntent{});
        }
    }

    void ContentBrowserView::DrawEmptyContextMenu(ContentBrowserViewModel& vm, const ContentBrowserState& state) {
        if (ImGui::MenuItem(SYN_ICON_FOLDER_PLUS "  New Folder...")) {
            _newFolderBuffer[0] = '\0';
            _openNewFolderPopup = true;
        }
        if (ImGui::MenuItem(SYN_ICON_SYNC "  Refresh")) {
            vm.Dispatch(RefreshDirectoryIntent{});
        }
        if (!state.searchQuery.empty() || state.assetFilter != ContentAssetFilter::All) {
            ImGui::Separator();
            if (ImGui::MenuItem(SYN_ICON_TIMES "  Clear Filters")) {
                vm.Dispatch(SetSearchQueryIntent{ "" });
                vm.Dispatch(SetAssetFilterIntent{ ContentAssetFilter::All });
            }
        }
    }

    ContentBrowserView::AssetVisualStyle ContentBrowserView::GetVisualStyleForEntry(const FileEntry& entry) {
        AssetVisualStyle style{};

        if (entry.isDirectory) {
            style.glyph = SYN_ICON_FOLDER;
            style.color = ImVec4(0.765f, 0.600f, 0.320f, 1.0f); // Warm studio ochre-amber
            return style;
        }

        if (entry.extension.size() > 1) {
            style.badge = ToUpperStr(entry.extension.substr(1));
            if (style.badge.size() > 5) {
                style.badge.resize(5);
            }
        }

        switch (ContentBrowserViewModel::ClassifyEntry(entry)) {
            case ContentAssetFilter::Models:
                style.glyph = SYN_ICON_CUBE;
                style.color = ImVec4(0.390f, 0.610f, 0.880f, 1.0f); // Muted studio steel-blue
                break;
            case ContentAssetFilter::Textures:
                style.glyph = SYN_ICON_IMAGE;
                style.color = ImVec4(0.380f, 0.690f, 0.490f, 1.0f); // Muted studio emerald
                break;
            case ContentAssetFilter::Shaders:
                style.glyph = SYN_ICON_FILE_CODE;
                style.color = ImVec4(0.620f, 0.500f, 0.820f, 1.0f); // Muted studio lavender
                break;
            case ContentAssetFilter::Audio:
                style.glyph = SYN_ICON_FILE_AUDIO;
                style.color = ImVec4(0.800f, 0.450f, 0.440f, 1.0f); // Muted studio coral
                break;
            case ContentAssetFilter::Video:
                style.glyph = SYN_ICON_FILE_VIDEO;
                style.color = ImVec4(0.750f, 0.480f, 0.660f, 1.0f); // Muted studio rose-plum
                break;
            case ContentAssetFilter::Data:
            default:
                if (entry.extension == ".ttf" || entry.extension == ".otf") {
                    style.glyph = SYN_ICON_FONT;
                    style.color = ImVec4(0.700f, 0.640f, 0.540f, 1.0f); // Muted warm sand
                } else {
                    style.glyph = SYN_ICON_FILE_ALT;
                    style.color = ImVec4(0.560f, 0.540f, 0.510f, 1.0f); // Restrained warm slate
                }
                break;
        }

        return style;
    }

    std::string ContentBrowserView::GetPayloadType(const std::string& extension) {
        if (extension == ".obj" || extension == ".fbx" || extension == ".gltf" || extension == ".glb" ||
            extension == ".usd" || extension == ".usda" || extension == ".usdc") {
            return "Model";
        }
        if (extension == ".png" || extension == ".jpg" || extension == ".jpeg" || extension == ".tga" ||
            extension == ".hdr" || extension == ".exr" || extension == ".dds" || extension == ".ktx2") {
            return "Texture";
        }
        return "FILE_PATH";
    }

    std::string ContentBrowserView::GetDisplayTitle(const FileEntry& entry, bool showExtension) {
        if (entry.isDirectory || showExtension || entry.extension.empty()) {
            return entry.name;
        }
        if (entry.name.size() > entry.extension.size()) {
            return entry.name.substr(0, entry.name.size() - entry.extension.size());
        }
        return entry.name;
    }

    std::string ContentBrowserView::GetRelativeDisplayPath(const std::string& path, const std::string& rootPath) {
        if (rootPath.empty() || path.empty()) return path;
#ifdef _WIN32
        const std::string pLow = ToLowerStr(path);
        const std::string rLow = ToLowerStr(rootPath);
#else
        const std::string& pLow = path;
        const std::string& rLow = rootPath;
#endif
        const size_t slashPos = rootPath.find_last_of('/');
        const std::string rootName = (slashPos == std::string::npos) ? rootPath : rootPath.substr(slashPos + 1);

        if (pLow == rLow) return rootName;
        if (pLow.size() > rLow.size() && pLow.compare(0, rLow.size(), rLow) == 0 && path[rLow.size()] == '/') {
            return rootName + path.substr(rLow.size());
        }
        return path;
    }

    std::string ContentBrowserView::FormatFileSize(uint64_t bytes) {
        constexpr double kKB = 1024.0;
        constexpr double kMB = 1024.0 * 1024.0;
        constexpr double kGB = 1024.0 * 1024.0 * 1024.0;

        if (bytes >= static_cast<uint64_t>(kGB)) {
            return std::format("{:.2f} GB", static_cast<double>(bytes) / kGB);
        }
        if (bytes >= static_cast<uint64_t>(kMB)) {
            return std::format("{:.1f} MB", static_cast<double>(bytes) / kMB);
        }
        if (bytes >= static_cast<uint64_t>(kKB)) {
            return std::format("{:.1f} KB", static_cast<double>(bytes) / kKB);
        }
        return std::format("{} B", bytes);
    }

    std::vector<ContentBrowserView::BreadcrumbSegment> ContentBrowserView::BuildBreadcrumbSegments(const ContentBrowserState& state) {
        std::vector<BreadcrumbSegment> segments;
        if (state.currentPath.empty()) return segments;

        // If inside project Assets root, start breadcrumbs cleanly at "Assets"
        if (!state.rootPath.empty()) {
#ifdef _WIN32
            const std::string curLow = ToLowerStr(state.currentPath);
            const std::string rootLow = ToLowerStr(state.rootPath);
#else
            const std::string& curLow = state.currentPath;
            const std::string& rootLow = state.rootPath;
#endif
            const bool insideRoot = (curLow == rootLow) ||
                (curLow.size() > rootLow.size() && curLow.compare(0, rootLow.size(), rootLow) == 0 &&
                 (rootLow.back() == '/' || state.currentPath[rootLow.size()] == '/'));

            if (insideRoot) {
                const size_t slashPos = state.rootPath.find_last_of('/');
                const std::string rootName = (slashPos == std::string::npos) ? state.rootPath : state.rootPath.substr(slashPos + 1);
                segments.push_back({ rootName, state.rootPath });

                if (state.currentPath.size() > state.rootPath.size()) {
                    std::string tail = state.currentPath.substr(state.rootPath.size());
                    if (!tail.empty() && tail[0] == '/') tail.erase(tail.begin());

                    std::string acc = state.rootPath;
                    std::istringstream iss(tail);
                    std::string part;
                    while (std::getline(iss, part, '/')) {
                        if (part.empty()) continue;
                        if (acc.back() != '/') acc.push_back('/');
                        acc += part;
                        segments.push_back({ part, acc });
                    }
                }
                return segments;
            }
        }

        // Outside project root: build full filesystem segments
        std::string acc;
        if (state.currentPath[0] == '/') {
            segments.push_back({ "/", "/" });
            acc = "/";
        }

        std::istringstream iss(state.currentPath);
        std::string part;
        while (std::getline(iss, part, '/')) {
            if (part.empty()) continue;
            if (acc.empty()) {
                acc = (part.size() == 2 && part[1] == ':') ? (part + "/") : part;
            } else {
                if (acc.back() != '/') acc.push_back('/');
                acc += part;
            }
            segments.push_back({ part, acc });
        }

        return segments;
    }
}
