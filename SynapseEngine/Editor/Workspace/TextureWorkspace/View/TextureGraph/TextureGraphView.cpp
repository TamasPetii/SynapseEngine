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

#include "TextureGraphView.h"
#include "Editor/Manager/EditorIcons.h"
#include "Editor/Widgets/Style/EditorTheme.h"
#include "Editor/Widgets/Style/DrawPrimitives.h"
#include "Editor/Widgets/UiWidgets.h"
#include <imgui_node_editor.h>
#include <algorithm>
#include <cctype>
#include <format>
#include <string>

namespace ed = ax::NodeEditor;

namespace Syn {

    namespace {
        std::string ToLowerStr(std::string_view input) {
            std::string out(input);
            std::transform(out.begin(), out.end(), out.begin(),
                [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return out;
        }

        void BeginStyledPopup() {
            const auto& p = Syn::UI::GetTheme().palette;
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.0f, 10.0f));
            ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 6.0f);
            ImGui::PushStyleColor(ImGuiCol_PopupBg, p.bgPopup);
            ImGui::PushStyleColor(ImGuiCol_Border, p.borderControl);
        }

        void EndStyledPopup() {
            ImGui::PopStyleColor(2);
            ImGui::PopStyleVar(2);
        }

        void DrawLinkTooltip(const char* label, const ImVec4& accent) {
            const auto& p = Syn::UI::GetTheme().palette;
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() - ImGui::GetTextLineHeight());
            const ImVec2 size = ImGui::CalcTextSize(label);
            const ImVec2 pad = ImGui::GetStyle().FramePadding;
            const ImVec2 cursor = ImGui::GetCursorScreenPos();
            const ImVec2 min(cursor.x + 14.0f, cursor.y - 6.0f);
            const ImVec2 max(min.x + size.x + pad.x * 2.0f, min.y + size.y + pad.y * 2.0f);

            ImDrawList* dl = ImGui::GetForegroundDrawList();
            dl->AddRectFilled(min, max, Syn::UI::ToU32(p.bgPopup), 4.0f);
            dl->AddRect(min, max, Syn::UI::ToU32(accent), 4.0f, 0, 1.2f);
            dl->AddText(ImVec2(min.x + pad.x, min.y + pad.y), Syn::UI::ToU32(p.textPrimary), label);
        }

        void DrawCheckerboard(ImDrawList* dl, const ImVec2& min, const ImVec2& max, float cell = 9.0f) {
            const ImU32 cA = IM_COL32(32, 31, 29, 255);
            const ImU32 cB = IM_COL32(45, 43, 40, 255);
            dl->PushClipRect(min, max, true);
            for (float y = min.y; y < max.y; y += cell) {
                const int row = static_cast<int>((y - min.y) / cell);
                for (float x = min.x; x < max.x; x += cell) {
                    const int col = static_cast<int>((x - min.x) / cell);
                    dl->AddRectFilled(
                        ImVec2(x, y),
                        ImVec2(std::min(x + cell, max.x), std::min(y + cell, max.y)),
                        ((row + col) & 1) ? cA : cB
                    );
                }
            }
            dl->PopClipRect();
        }

        ImU32 ComputePreviewTintU32(const TextureOutputEvaluation& eval) {
            float r = std::clamp(eval.tintColor.r * eval.exposure, 0.0f, 1.0f);
            float g = std::clamp(eval.tintColor.g * eval.exposure, 0.0f, 1.0f);
            float b = std::clamp(eval.tintColor.b * eval.exposure, 0.0f, 1.0f);
            float a = std::clamp(eval.tintColor.a, 0.0f, 1.0f);

            switch (eval.channelMask) {
                case TextureChannelMask::R: g = 0.0f; b = 0.0f; a = 1.0f; break;
                case TextureChannelMask::G: r = 0.0f; b = 0.0f; a = 1.0f; break;
                case TextureChannelMask::B: r = 0.0f; g = 0.0f; a = 1.0f; break;
                case TextureChannelMask::A: break;
                case TextureChannelMask::RGBA:
                default: break;
            }

            return ImGui::ColorConvertFloat4ToU32(ImVec4(r, g, b, a));
        }

        class NodeCardScope {
        public:
            NodeCardScope(TextureGraphID nodeId, float width, const char* icon, std::string_view title, const ImVec4& accent)
                : _nodeId(nodeId), _accent(accent)
            {
                const auto& theme = Syn::UI::GetTheme();
                const auto& p = theme.palette;

                ed::BeginNode(ed::NodeId(nodeId));
                ImGui::PushID(static_cast<int>(nodeId));
                _contentStart = ImGui::GetCursorScreenPos();

                {
                    Syn::UI::ScopedFont titleFont(theme.fonts.semiBold);
                    const std::string prefix = std::string(icon) + "  ";
                    const float prefixW = ImGui::CalcTextSize(prefix.c_str()).x;
                    const float availTitleW = std::max(24.0f, width - prefixW);
                    const std::string fittedTitle = Syn::UI::TruncateWithEllipsis(title, availTitleW);
                    ImGui::TextColored(p.textPrimary, "%s%s", prefix.c_str(), fittedTitle.c_str());
                }

                ImGui::Dummy(ImVec2(width, 4.0f));
                _headerBottomY = ImGui::GetCursorScreenPos().y;
                ImGui::Dummy(ImVec2(0.0f, 6.0f));
            }

            ~NodeCardScope() {
                ImGui::PopID();
                ed::EndNode();

                const ImVec2 nodeMin = ImGui::GetItemRectMin();
                const ImVec2 nodeMax = ImGui::GetItemRectMax();
                ImDrawList* bgDl = ed::GetNodeBackgroundDrawList(ed::NodeId(_nodeId));
                if (!bgDl) return;

                const auto& p = Syn::UI::GetTheme().palette;
                const ImVec2 hMin(nodeMin.x + 1.0f, nodeMin.y + 1.0f);
                const ImVec2 hMax(nodeMax.x - 1.0f, _headerBottomY);

                Syn::UI::DrawVerticalGradientRounded(
                    bgDl,
                    hMin,
                    hMax,
                    Syn::UI::ToU32(p.bgHeaderTop),
                    Syn::UI::ToU32(p.bgHeaderBot),
                    6.0f,
                    ImDrawFlags_RoundCornersTop
                );

                bgDl->AddRectFilled(
                    hMin,
                    ImVec2(hMax.x, hMin.y + 2.5f),
                    Syn::UI::ToU32(_accent),
                    6.0f,
                    ImDrawFlags_RoundCornersTop
                );

                Syn::UI::DrawEtchedSeparator(bgDl, hMin.x, hMax.x, hMax.y);
            }

            NodeCardScope(const NodeCardScope&) = delete;
            NodeCardScope& operator=(const NodeCardScope&) = delete;

            const ImVec2& ContentStart() const { return _contentStart; }

        private:
            TextureGraphID _nodeId = 0;
            ImVec4 _accent{};
            ImVec2 _contentStart{};
            float _headerBottomY = 0.0f;
        };
    }

    TextureGraphView::TextureGraphView() {
        ed::Config config;
        config.SettingsFile = nullptr;
        config.EnableSmoothZoom = true;
        _context = ed::CreateEditor(&config);
    }

    TextureGraphView::~TextureGraphView() {
        if (_context) {
            ed::DestroyEditor(_context);
            _context = nullptr;
        }
    }

    TextureGraphView::TextureGraphView(TextureGraphView&& other) noexcept
        : _context(other._context)
        , _lastLayoutRevision(other._lastLayoutRevision)
        , _pendingFitView(other._pendingFitView)
    {
        other._context = nullptr;
    }

    TextureGraphView& TextureGraphView::operator=(TextureGraphView&& other) noexcept {
        if (this != &other) {
            if (_context) ed::DestroyEditor(_context);
            _context = other._context;
            _lastLayoutRevision = other._lastLayoutRevision;
            _pendingFitView = other._pendingFitView;
            other._context = nullptr;
        }
        return *this;
    }

    void TextureGraphView::ApplyNodeEditorStyle() {
        const auto& p = Syn::UI::GetTheme().palette;
        ed::Style& s = ed::GetStyle();

        s.NodePadding               = ImVec4(10.0f, 8.0f, 10.0f, 10.0f);
        s.NodeRounding              = 7.0f;
        s.NodeBorderWidth           = 1.2f;
        s.HoveredNodeBorderWidth    = 1.8f;
        s.SelectedNodeBorderWidth   = 2.2f;
        s.PinRounding               = 4.0f;
        s.PinBorderWidth            = 0.0f;
        s.LinkStrength              = 95.0f;
        s.SourceDirection           = ImVec2(1.0f, 0.0f);
        s.TargetDirection           = ImVec2(-1.0f, 0.0f);
        s.PivotAlignment            = ImVec2(0.5f, 0.5f);
        s.PivotSize                 = ImVec2(0.0f, 0.0f);
        s.PivotScale                = ImVec2(1.0f, 1.0f);
        s.PinCorners                = ImDrawFlags_RoundCornersAll;
        s.PinRadius                 = 0.0f;
        s.PinArrowSize              = 0.0f;
        s.PinArrowWidth             = 0.0f;
        s.GroupRounding             = 7.0f;
        s.GroupBorderWidth          = 1.0f;
        s.HighlightConnectedLinks   = 1.0f;
        s.SnapLinkToPinDir          = 1.0f;

        s.Colors[ed::StyleColor_Bg]                  = p.bgDeepest;
        s.Colors[ed::StyleColor_Grid]                = ImVec4(0.180f, 0.173f, 0.165f, 0.28f);
        s.Colors[ed::StyleColor_NodeBg]              = p.bgSurface;
        s.Colors[ed::StyleColor_NodeBorder]          = p.borderControl;
        s.Colors[ed::StyleColor_HovNodeBorder]       = p.accentHover;
        s.Colors[ed::StyleColor_SelNodeBorder]       = p.accentBorder;
        s.Colors[ed::StyleColor_NodeSelRect]         = ImVec4(p.accent.x, p.accent.y, p.accent.z, 0.16f);
        s.Colors[ed::StyleColor_NodeSelRectBorder]   = p.accentBorder;
        s.Colors[ed::StyleColor_HovLinkBorder]       = p.accentHover;
        s.Colors[ed::StyleColor_SelLinkBorder]       = p.accentBorder;
        s.Colors[ed::StyleColor_HighlightLinkBorder] = p.accent;
        s.Colors[ed::StyleColor_LinkSelRect]         = ImVec4(p.accent.x, p.accent.y, p.accent.z, 0.16f);
        s.Colors[ed::StyleColor_LinkSelRectBorder]   = p.accentBorder;
        s.Colors[ed::StyleColor_PinRect]             = ImVec4(p.accent.x, p.accent.y, p.accent.z, 0.35f);
        s.Colors[ed::StyleColor_PinRectBorder]       = p.accentBorder;
        s.Colors[ed::StyleColor_Flow]                = p.accentBorder;
        s.Colors[ed::StyleColor_FlowMarker]          = p.accentHover;
        s.Colors[ed::StyleColor_GroupBg]             = ImVec4(p.bgSurface.x, p.bgSurface.y, p.bgSurface.z, 0.45f);
        s.Colors[ed::StyleColor_GroupBorder]         = p.borderControl;
    }

    void TextureGraphView::Draw(TextureGraphViewModel& vm) {
        const auto& state = vm.GetState();

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.0f, 8.0f));
        const ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;

        if (ImGui::Begin(SYN_ICON_PROJECT_DIAGRAM " Texture Graph", nullptr, windowFlags)) {
            RenderTopBar(vm, state);

            ImGui::Spacing();

            const ImVec2 canvasAvail = ImGui::GetContentRegionAvail();
            const ImVec2 panelSize(std::max(1.0f, canvasAvail.x), std::max(1.0f, canvasAvail.y));

            const ImGuiWindowFlags insetFlags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;
            UI::InsetPanel({
                .id      = "TextureGraphFrame",
                .size    = panelSize,
                .padding = ImVec2(0.0f, 0.0f),
                .flags   = insetFlags,
            }, [&] {
                if (!state.isTextureSelected) {
                    UI::EmptyState({
                        .icon  = UI::Icon::ProjectDiagram,
                        .title = UI::Raw("Select a texture to inspect or build its graph."),
                    });
                } else {
                    const ImVec2 frameScreenMin = ImGui::GetCursorScreenPos();
                    const ImVec2 innerSize = ImGui::GetContentRegionAvail();
                    const ImVec2 frameScreenCenter(
                        frameScreenMin.x + std::max(1.0f, innerSize.x) * 0.5f,
                        frameScreenMin.y + std::max(1.0f, innerSize.y) * 0.5f
                    );

                    ed::SetCurrentEditor(_context);
                    ApplyNodeEditorStyle();

                    ed::Begin("TextureEditorCanvas", ImVec2(std::max(1.0f, innerSize.x), std::max(1.0f, innerSize.y)));

                    bool clearedAnyPosition = false;
                    for (const auto& node : state.nodes) {
                        if (node.hasPendingPosition) {
                            ed::SetNodePosition(ed::NodeId(node.id), ImVec2(node.pendingPosition.x, node.pendingPosition.y));
                            clearedAnyPosition = true;
                        }
                    }
                    if (clearedAnyPosition) {
                        vm.Dispatch(TexGraphClearPendingPositionsIntent{});
                    }

                    const auto nodesCopy = state.nodes;
                    for (const auto& node : nodesCopy) {
                        switch (node.type) {
                            case TextureGraphNodeType::Output:        DrawOutputNode(vm, node, state); break;
                            case TextureGraphNodeType::TextureSource: DrawTextureSourceNode(vm, node); break;
                            case TextureGraphNodeType::ColorTint:     DrawColorNode(vm, node); break;
                            case TextureGraphNodeType::Scalar:        DrawScalarNode(vm, node); break;
                            case TextureGraphNodeType::Sampler:       DrawSamplerNode(vm, node); break;
                        }
                    }

                    for (const auto& link : state.links) {
                        ed::Link(
                            ed::LinkId(link.id),
                            ed::PinId(link.startPinId),
                            ed::PinId(link.endPinId),
                            GetDataTypeColor(link.dataType),
                            2.4f
                        );
                    }

                    RenderCanvasInteractions(vm);

                    ed::Suspend();
                    {
                        const ImVec2 centerCanvas = ed::ScreenToCanvas(frameScreenCenter);
                        _visibleCanvasCenter = glm::vec2(centerCanvas.x, centerCanvas.y);
                        RenderSuspendedOverlays(vm, state);
                    }
                    ed::Resume();

                    if (state.layoutRevision != _lastLayoutRevision) {
                        _lastLayoutRevision = state.layoutRevision;
                        _toolbarSpawnCascade = 0;
                        ed::NavigateToContent(0.0f);
                    } else if (_pendingFitView) {
                        _pendingFitView = false;
                        ed::NavigateToContent(0.25f);
                    }

                    ed::End();
                    ed::SetCurrentEditor(nullptr);
                }
            });
        }

        ImGui::End();
        ImGui::PopStyleVar();
    }

    void TextureGraphView::RenderTopBar(TextureGraphViewModel& vm, const TextureGraphState& state) {
        const auto& p = Syn::UI::GetTheme().palette;
        const float barH = ImGui::GetFrameHeight();
        const float btnW = barH + 2.0f;
        constexpr float kGap = 3.0f;

        ImGui::BeginChild("##TextureGraphTopBar", ImVec2(0.0f, barH), false,
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

        ImGui::BeginDisabled(!state.isTextureSelected);
        UI::Button({
            .label   = UI::Raw("Add Node"),
            .id      = "tex.graph.add",
            .icon    = UI::Icon::Plus,
            .height  = barH,
            .onClick = [&] {
                _newNodeSourcePinId = 0;
                const float cascade = static_cast<float>(_toolbarSpawnCascade % 6) * 26.0f;
                _toolbarSpawnCascade++;
                _popupSpawnCanvasPos = glm::vec2(
                    _visibleCanvasCenter.x - 160.0f + cascade,
                    _visibleCanvasCenter.y - 80.0f + cascade
                );
                ImGui::OpenPopup("TexGraphToolbarAddPopup");
            },
        });

        BeginStyledPopup();
        if (ImGui::BeginPopup("TexGraphToolbarAddPopup")) {
            RenderAddNodeMenuItems(vm, state, _popupSpawnCanvasPos, 0);
            ImGui::EndPopup();
        }
        EndStyledPopup();

        ImGui::SameLine(0.0f, kGap + 4.0f);
        UI::IconButton({
            .id      = "tex.graph.layout",
            .icon    = UI::Icon::ProjectDiagram,
            .tooltip = UI::Raw("Auto Layout Nodes"),
            .width   = btnW,
            .height  = barH,
            .onClick = [&] { vm.Dispatch(TexGraphAutoLayoutIntent{}); },
        });

        ImGui::SameLine(0.0f, kGap);
        UI::IconButton({
            .id      = "tex.graph.fit",
            .icon    = UI::Icon::ArrowsAlt,
            .tooltip = UI::Raw("Fit Graph to View"),
            .width   = btnW,
            .height  = barH,
            .onClick = [&] { _pendingFitView = true; },
        });

        ImGui::SameLine(0.0f, kGap);
        UI::IconButton({
            .id      = "tex.graph.refresh",
            .icon    = UI::Icon::Sync,
            .tooltip = UI::Raw("Reset Graph from Texture"),
            .width   = btnW,
            .height  = barH,
            .onClick = [&] { vm.Dispatch(TexGraphRefreshIntent{}); },
        });
        ImGui::EndDisabled();

        if (state.isTextureSelected) {
            const float availRight = ImGui::GetWindowContentRegionMax().x - ImGui::GetCursorPosX() - 18.0f;
            if (availRight > 60.0f) {
                const std::string fullBadge = std::format("{}  {} (#{})",
                    SYN_ICON_IMAGE, state.selectedTextureName, state.selectedTextureId);
                const std::string displayBadge = Syn::UI::TruncateWithEllipsis(fullBadge, availRight);
                const float textW = ImGui::CalcTextSize(displayBadge.c_str()).x;
                const float rightX = ImGui::GetWindowContentRegionMax().x - textW - 6.0f;

                ImGui::SameLine();
                ImGui::SetCursorPosX(std::max(ImGui::GetCursorPosX() + 12.0f, rightX));
                ImGui::AlignTextToFramePadding();
                ImGui::TextColored(p.textSecondary, "%s", displayBadge.c_str());
                if (ImGui::IsItemHovered()) {
                    ImGui::SetTooltip("%s (#%u)", state.selectedTextureName.c_str(), state.selectedTextureId);
                }
            }
        }

        ImGui::EndChild();
    }

    void TextureGraphView::RenderCanvasInteractions(TextureGraphViewModel& vm) {
        const auto& p = Syn::UI::GetTheme().palette;

        if (ed::BeginCreate(p.accentHover, 2.4f)) {
            ed::PinId startPinId, endPinId;
            if (ed::QueryNewLink(&startPinId, &endPinId)) {
                if (startPinId && endPinId) {
                    const TextureGraphID sId = static_cast<TextureGraphID>(startPinId.Get());
                    const TextureGraphID eId = static_cast<TextureGraphID>(endPinId.Get());
                    if (vm.CanCreateLink(sId, eId)) {
                        DrawLinkTooltip("Connect", p.success);
                        if (ed::AcceptNewItem(p.success, 3.0f)) {
                            vm.Dispatch(TexGraphCreateLinkIntent{ sId, eId });
                        }
                    } else {
                        DrawLinkTooltip("Incompatible pin types", p.error);
                        ed::RejectNewItem(p.error, 2.0f);
                    }
                }
            }

            ed::PinId draggedPinId;
            if (ed::QueryNewNode(&draggedPinId)) {
                DrawLinkTooltip("Drop to create node", p.accentBorder);
                if (ed::AcceptNewItem()) {
                    const ImVec2 dropCanvas = ImGui::GetMousePos();
                    _newNodeSourcePinId = static_cast<TextureGraphID>(draggedPinId.Get());
                    _popupSpawnCanvasPos = glm::vec2(dropCanvas.x - 196.0f, dropCanvas.y - 60.0f);
                    _openBgContextPopup = true;
                }
            }
        }
        ed::EndCreate();

        if (ed::BeginDelete()) {
            ed::LinkId deletedLinkId;
            while (ed::QueryDeletedLink(&deletedLinkId)) {
                if (ed::AcceptDeletedItem()) {
                    vm.Dispatch(TexGraphDeleteLinkIntent{ static_cast<TextureGraphID>(deletedLinkId.Get()) });
                }
            }

            ed::NodeId deletedNodeId;
            while (ed::QueryDeletedNode(&deletedNodeId)) {
                const TextureGraphID nId = static_cast<TextureGraphID>(deletedNodeId.Get());
                const TextureGraphNodeData* n = vm.FindNode(nId);
                if (n && n->type != TextureGraphNodeType::Output) {
                    if (ed::AcceptDeletedItem()) {
                        vm.Dispatch(TexGraphDeleteNodeIntent{ nId });
                    }
                } else {
                    ed::RejectDeletedItem();
                }
            }
        }
        ed::EndDelete();
    }

    void TextureGraphView::DrawOutputNode(TextureGraphViewModel& vm, const TextureGraphNodeData& node, const TextureGraphState& state) {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;
        constexpr float kNodeWidth = 264.0f;
        constexpr float kPreviewMax = 220.0f;

        NodeCardScope card(node.id, kNodeWidth, SYN_ICON_IMAGE, "Texture Output", p.accent);
        const ImVec2 contentStart = card.ContentStart();
        ImDrawList* dl = ImGui::GetWindowDrawList();

        // Aspect-preserving live texture preview with checkerboard + tint/exposure/UV-scale
        const auto& out = state.output;
        float drawW = kPreviewMax;
        float drawH = kPreviewMax;
        if (out.width > 0 && out.height > 0) {
            const float aspect = static_cast<float>(out.width) / static_cast<float>(out.height);
            if (aspect > 1.0f) drawH = std::max(72.0f, kPreviewMax / aspect);
            else drawW = std::max(72.0f, kPreviewMax * aspect);
        }

        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (kNodeWidth - drawW) * 0.5f);
        const ImVec2 prevMin = ImGui::GetCursorScreenPos();
        const ImVec2 prevMax(prevMin.x + drawW, prevMin.y + drawH);

        Syn::UI::DrawInsetWell(dl, prevMin, prevMax, Syn::UI::ToU32(p.bgInset), Syn::UI::ToU32(p.borderDark), 6.0f);
        DrawCheckerboard(dl, ImVec2(prevMin.x + 2.0f, prevMin.y + 2.0f), ImVec2(prevMax.x - 2.0f, prevMax.y - 2.0f));

        if (out.previewHandle != InvalidTextureHandle) {
            const float uvScale = std::max(0.25f, out.uvScale);
            dl->AddImageRounded(
                out.previewHandle,
                ImVec2(prevMin.x + 1.0f, prevMin.y + 1.0f),
                ImVec2(prevMax.x - 1.0f, prevMax.y - 1.0f),
                ImVec2(0.0f, 0.0f),
                ImVec2(uvScale, uvScale),
                ComputePreviewTintU32(out),
                5.0f
            );
        } else {
            const char* placeholder = "No Source Connected";
            const ImVec2 ts = ImGui::CalcTextSize(placeholder);
            dl->AddText(
                ImVec2(prevMin.x + (drawW - ts.x) * 0.5f, prevMin.y + (drawH - ts.y) * 0.5f),
                Syn::UI::ToU32(p.textMuted),
                placeholder
            );
        }
        ImGui::Dummy(ImVec2(drawW, drawH));

        // Resolution & channel mask bar
        if (out.width > 0 && out.height > 0) {
            ImGui::Dummy(ImVec2(0.0f, 3.0f));
            const std::string resTxt = std::format("{} x {}", out.width, out.height);
            Syn::UI::ScopedFont mono(theme.fonts.mono);
            const float rw = ImGui::CalcTextSize(resTxt.c_str()).x;
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (kNodeWidth - rw) * 0.5f);
            ImGui::TextColored(p.textMuted, "%s", resTxt.c_str());
        }

        ImGui::Dummy(ImVec2(0.0f, 4.0f));

        // Live Channel Preview Mask toggles (RGBA / R / G / B / A)
        {
            struct MaskOption { const char* label; TextureChannelMask mask; };
            constexpr MaskOption kMasks[] = {
                { "RGBA", TextureChannelMask::RGBA },
                { "R",    TextureChannelMask::R },
                { "G",    TextureChannelMask::G },
                { "B",    TextureChannelMask::B },
                { "A",    TextureChannelMask::A }
            };
            constexpr float kGap = 3.0f;
            const float rgbaW = 56.0f;
            const float singleW = (kNodeWidth - rgbaW - kGap * 4.0f) * 0.25f;

            for (int i = 0; i < 5; ++i) {
                if (i > 0) ImGui::SameLine(0.0f, kGap);
                const float w = (i == 0) ? rgbaW : singleW;
                UI::ToggleButton({
                    .label   = UI::Raw(kMasks[i].label),
                    .active  = (out.channelMask == kMasks[i].mask),
                    .width   = w,
                    .height  = 22.0f,
                    .onClick = [&] { vm.Dispatch(TexGraphSetChannelMaskIntent{ kMasks[i].mask }); },
                });
            }
        }

        ImGui::Dummy(ImVec2(0.0f, 5.0f));
        const ImVec2 sepPos = ImGui::GetCursorScreenPos();
        Syn::UI::DrawEtchedSeparator(dl, sepPos.x, sepPos.x + kNodeWidth, sepPos.y + 2.0f);
        ImGui::Dummy(ImVec2(0.0f, 5.0f));
        {
            Syn::UI::ScopedFont medFont(theme.fonts.medium);
            ImGui::TextColored(p.textMuted, "Output Inputs");
        }
        ImGui::Dummy(ImVec2(0.0f, 2.0f));

        for (const auto& pin : node.pins) {
            DrawInputPinRow(pin, vm.IsPinConnected(pin.id), state, contentStart, kNodeWidth);
        }
    }

    void TextureGraphView::DrawTextureSourceNode(TextureGraphViewModel& vm, const TextureGraphNodeData& node) {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;
        constexpr float kNodeWidth = 188.0f;
        constexpr float kPreviewSize = 124.0f;
        const ImVec4 texAccent = GetDataTypeColor(TexturePinDataType::Texture);

        NodeCardScope card(node.id, kNodeWidth, SYN_ICON_IMAGE, "Texture Source", texAccent);
        const ImVec2 contentStart = card.ContentStart();
        ImDrawList* dl = ImGui::GetWindowDrawList();

        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (kNodeWidth - kPreviewSize) * 0.5f);
        const ImVec2 prevMin = ImGui::GetCursorScreenPos();
        const ImVec2 prevMax(prevMin.x + kPreviewSize, prevMin.y + kPreviewSize);

        Syn::UI::DrawInsetWell(dl, prevMin, prevMax, Syn::UI::ToU32(p.bgInset), Syn::UI::ToU32(p.borderDark), 5.0f);
        DrawCheckerboard(dl, ImVec2(prevMin.x + 2.0f, prevMin.y + 2.0f), ImVec2(prevMax.x - 2.0f, prevMax.y - 2.0f), 7.0f);
        if (node.textureHandle != InvalidTextureHandle) {
            dl->AddImageRounded(
                node.textureHandle,
                ImVec2(prevMin.x + 1.0f, prevMin.y + 1.0f),
                ImVec2(prevMax.x - 1.0f, prevMax.y - 1.0f),
                ImVec2(0.0f, 0.0f),
                ImVec2(1.0f, 1.0f),
                IM_COL32_WHITE,
                4.0f
            );
        } else {
            const char* txt = "No Texture";
            const ImVec2 ts = ImGui::CalcTextSize(txt);
            dl->AddText(
                ImVec2(prevMin.x + (kPreviewSize - ts.x) * 0.5f, prevMin.y + (kPreviewSize - ts.y) * 0.5f),
                Syn::UI::ToU32(p.textMuted),
                txt
            );
        }
        ImGui::Dummy(ImVec2(kPreviewSize, kPreviewSize));

        if (node.width > 0 && node.height > 0) {
            const std::string resTxt = std::format("{}x{}", node.width, node.height);
            Syn::UI::ScopedFont mono(theme.fonts.mono);
            const float rw = ImGui::CalcTextSize(resTxt.c_str()).x;
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (kNodeWidth - rw) * 0.5f);
            ImGui::TextColored(p.textMuted, "%s", resTxt.c_str());
        } else {
            ImGui::Spacing();
        }

        const std::string displayTex = node.name.empty() ? "Select Texture..." : node.name;
        UI::Button({
            .label   = UI::Raw(displayTex),
            .id      = "TexSrcPickBtn",
            .width   = kNodeWidth,
            .onClick = [&] {
                _texturePickerNodeId = node.id;
                _texSearchQuery.clear();
                _openTexturePickerPopup = true;
            },
        });

        ImGui::Spacing();

        if (!node.pins.empty()) {
            const TextureGraphPinData& pin = node.pins[0];
            DrawOutputPinRow(pin, vm.IsPinConnected(pin.id), texAccent, contentStart, kNodeWidth);
        }
    }

    void TextureGraphView::DrawColorNode(TextureGraphViewModel& vm, const TextureGraphNodeData& node) {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;
        constexpr float kNodeWidth = 188.0f;
        const ImVec4 colAccent = GetDataTypeColor(TexturePinDataType::Color);

        NodeCardScope card(node.id, kNodeWidth, SYN_ICON_BRUSH, node.name, colAccent);
        const ImVec2 contentStart = card.ContentStart();

        constexpr float kSwatchH = 28.0f;
        const ImVec2 swMin = ImGui::GetCursorScreenPos();
        const ImVec2 swMax(swMin.x + kNodeWidth, swMin.y + kSwatchH);
        ImDrawList* dl = ImGui::GetWindowDrawList();

        if (ImGui::InvisibleButton("##TexColorSwatchBtn", ImVec2(kNodeWidth, kSwatchH))) {
            _colorPickerNodeId = node.id;
            _openColorPickerPopup = true;
        }
        const bool hovered = ImGui::IsItemHovered();

        dl->AddRectFilled(
            swMin,
            swMax,
            ImGui::ColorConvertFloat4ToU32(ImVec4(node.colorValue.r, node.colorValue.g, node.colorValue.b, 1.0f)),
            4.0f
        );
        dl->AddRect(swMin, swMax, Syn::UI::ToU32(hovered ? p.accentHover : p.borderDark), 4.0f, 0, hovered ? 1.5f : 1.0f);

        {
            Syn::UI::ScopedFont mono(theme.fonts.mono);
            ImGui::TextColored(p.textMuted, "RGB: %.2f, %.2f, %.2f",
                node.colorValue.r, node.colorValue.g, node.colorValue.b);
        }

        ImGui::Spacing();

        if (!node.pins.empty()) {
            const TextureGraphPinData& pin = node.pins[0];
            DrawOutputPinRow(pin, vm.IsPinConnected(pin.id), colAccent, contentStart, kNodeWidth);
        }
    }

    void TextureGraphView::DrawScalarNode(TextureGraphViewModel& vm, const TextureGraphNodeData& node) {
        constexpr float kNodeWidth = 188.0f;
        const ImVec4 scalarAccent = GetDataTypeColor(TexturePinDataType::Scalar);

        NodeCardScope card(node.id, kNodeWidth, SYN_ICON_SLIDERS_H, node.name, scalarAccent);
        const ImVec2 contentStart = card.ContentStart();

        UI::SliderFloat({
            .id       = "TexScalarVal",
            .value    = node.scalarValue,
            .min      = node.scalarMin,
            .max      = node.scalarMax,
            .format   = "%.2f",
            .width    = kNodeWidth,
            .onChange = [&](float v) { vm.Dispatch(TexGraphSetScalarValueIntent{ node.id, v }); },
        });

        ImGui::Spacing();

        if (!node.pins.empty()) {
            const TextureGraphPinData& pin = node.pins[0];
            DrawOutputPinRow(pin, vm.IsPinConnected(pin.id), scalarAccent, contentStart, kNodeWidth);
        }
    }

    void TextureGraphView::DrawSamplerNode(TextureGraphViewModel& vm, const TextureGraphNodeData& node) {
        constexpr float kNodeWidth = 188.0f;
        const ImVec4 samplerAccent = GetDataTypeColor(TexturePinDataType::Sampler);

        NodeCardScope card(node.id, kNodeWidth, SYN_ICON_FILTER, "Sampler", samplerAccent);
        const ImVec2 contentStart = card.ContentStart();

        const std::string displaySampler = node.samplerName.empty() ? "Select Sampler..." : node.samplerName;
        UI::Button({
            .label   = UI::Raw(displaySampler),
            .id      = "SamplerPickBtn",
            .width   = kNodeWidth,
            .onClick = [&] {
                _samplerPickerNodeId = node.id;
                _openSamplerPickerPopup = true;
            },
        });

        ImGui::Spacing();

        if (!node.pins.empty()) {
            const TextureGraphPinData& pin = node.pins[0];
            DrawOutputPinRow(pin, vm.IsPinConnected(pin.id), samplerAccent, contentStart, kNodeWidth);
        }
    }

    void TextureGraphView::DrawInputPinRow(const TextureGraphPinData& pin, bool connected, const TextureGraphState& state,
        const ImVec2& contentStart, float nodeWidth) const
    {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;
        const ImVec4 pinCol = GetDataTypeColor(pin.dataType);
        const float rowH = ImGui::GetTextLineHeight() + 4.0f;
        ImDrawList* dl = ImGui::GetWindowDrawList();

        ed::PushStyleVar(ed::StyleVar_PivotAlignment, ImVec2(0.0f, 0.5f));
        ed::BeginPin(ed::PinId(pin.id), ed::PinKind::Input);

        const ImVec2 pinStart = ImGui::GetCursorScreenPos();
        DrawPinSocket(ImVec2(pinStart.x + 6.0f, pinStart.y + rowH * 0.5f), pinCol, connected);

        ImGui::Dummy(ImVec2(16.0f, rowH));
        ImGui::SameLine(0.0f, 4.0f);
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + (rowH - ImGui::GetTextLineHeight()) * 0.5f);
        ImGui::TextColored(connected ? p.textPrimary : p.textSecondary, "%s", TexturePinRegistry::GetDisplayName(pin.type));

        ed::EndPin();
        ed::PopStyleVar();

        // Live right-aligned value indicators flush with nodeWidth
        if (pin.type == TextureGraphPinType::TintColor) {
            const auto& colVal = state.output.tintColor;
            const ImVec2 swMin(contentStart.x + nodeWidth - 22.0f, pinStart.y + 3.0f);
            const ImVec2 swMax(contentStart.x + nodeWidth - 2.0f, pinStart.y + rowH - 3.0f);
            dl->AddRectFilled(swMin, swMax, ImGui::ColorConvertFloat4ToU32(ImVec4(colVal.r, colVal.g, colVal.b, 1.0f)), 3.0f);
            dl->AddRect(swMin, swMax, Syn::UI::ToU32(p.borderDark), 3.0f, 0, 1.0f);
        } else if (pin.type == TextureGraphPinType::Exposure || pin.type == TextureGraphPinType::UvScale) {
            const float val = (pin.type == TextureGraphPinType::Exposure) ? state.output.exposure : state.output.uvScale;
            const std::string valStr = std::format("{:.2f}", val);
            Syn::UI::ScopedFont mono(theme.fonts.mono);
            const ImVec2 vs = ImGui::CalcTextSize(valStr.c_str());
            dl->AddText(
                ImGui::GetFont(),
                ImGui::GetFontSize(),
                ImVec2(contentStart.x + nodeWidth - vs.x - 2.0f, pinStart.y + (rowH - vs.y) * 0.5f),
                Syn::UI::ToU32(p.textMuted),
                valStr.c_str()
            );
        } else if (pin.type == TextureGraphPinType::SamplerInput && !state.output.samplerName.empty()) {
            Syn::UI::ScopedFont mono(theme.fonts.mono);
            const std::string fitted = Syn::UI::TruncateWithEllipsis(state.output.samplerName, nodeWidth * 0.52f);
            const ImVec2 vs = ImGui::CalcTextSize(fitted.c_str());
            dl->AddText(
                ImGui::GetFont(),
                ImGui::GetFontSize(),
                ImVec2(contentStart.x + nodeWidth - vs.x - 2.0f, pinStart.y + (rowH - vs.y) * 0.5f),
                Syn::UI::ToU32(p.textMuted),
                fitted.c_str()
            );
        }
    }

    void TextureGraphView::DrawOutputPinRow(const TextureGraphPinData& pin, bool connected, const ImVec4& accentCol,
        const ImVec2& contentStart, float nodeWidth) const
    {
        const auto& p = Syn::UI::GetTheme().palette;
        const float rowH = ImGui::GetTextLineHeight() + 4.0f;
        const char* pinLbl = TexturePinRegistry::GetDisplayName(pin.type);
        const float lblW = ImGui::CalcTextSize(pinLbl).x;
        const float pinBlockW = lblW + 20.0f;

        ImGui::SetCursorScreenPos(ImVec2(contentStart.x + nodeWidth - pinBlockW, ImGui::GetCursorScreenPos().y));

        ed::PushStyleVar(ed::StyleVar_PivotAlignment, ImVec2(1.0f, 0.5f));
        ed::BeginPin(ed::PinId(pin.id), ed::PinKind::Output);

        const float startY = ImGui::GetCursorPosY();
        ImGui::SetCursorPosY(startY + (rowH - ImGui::GetTextLineHeight()) * 0.5f);
        ImGui::TextColored(connected ? p.textPrimary : p.textSecondary, "%s", pinLbl);
        ImGui::SameLine(0.0f, 6.0f);
        ImGui::SetCursorPosY(startY);

        const ImVec2 sockStart = ImGui::GetCursorScreenPos();
        DrawPinSocket(ImVec2(sockStart.x + 6.0f, sockStart.y + rowH * 0.5f), accentCol, connected);
        ImGui::Dummy(ImVec2(14.0f, rowH));

        ed::EndPin();
        ed::PopStyleVar();
    }

    void TextureGraphView::DrawPinSocket(const ImVec2& center, const ImVec4& color, bool connected) const {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const auto& p = Syn::UI::GetTheme().palette;
        constexpr float kRadius = 5.0f;

        if (connected) {
            dl->AddCircleFilled(center, kRadius, Syn::UI::ToU32(color), 16);
            dl->AddCircle(center, kRadius, Syn::UI::ToU32(p.borderDark), 16, 1.0f);
        } else {
            dl->AddCircleFilled(center, kRadius, Syn::UI::ToU32(p.bgInset), 16);
            dl->AddCircle(center, kRadius, Syn::UI::ToU32(color), 16, 1.6f);
        }
    }

    void TextureGraphView::RenderSuspendedOverlays(TextureGraphViewModel& vm, const TextureGraphState& state) {
        ed::NodeId ctxNode;
        ed::LinkId ctxLink;
        ed::PinId ctxPin;
        if (ed::ShowNodeContextMenu(&ctxNode)) {
            _contextNodeId = static_cast<TextureGraphID>(ctxNode.Get());
            ImGui::OpenPopup("TexGraphNodeContext");
        } else if (ed::ShowPinContextMenu(&ctxPin)) {
            _contextPinId = static_cast<TextureGraphID>(ctxPin.Get());
            ImGui::OpenPopup("TexGraphPinContext");
        } else if (ed::ShowLinkContextMenu(&ctxLink)) {
            _contextLinkId = static_cast<TextureGraphID>(ctxLink.Get());
            ImGui::OpenPopup("TexGraphLinkContext");
        } else if (ed::ShowBackgroundContextMenu()) {
            _newNodeSourcePinId = 0;
            const ImVec2 mouseCanvas = ed::ScreenToCanvas(ImGui::GetMousePos());
            _popupSpawnCanvasPos = glm::vec2(mouseCanvas.x, mouseCanvas.y);
            ImGui::OpenPopup("TexGraphBgContext");
        }

        if (_openBgContextPopup)      { ImGui::OpenPopup("TexGraphBgContext"); _openBgContextPopup = false; }
        if (_openTexturePickerPopup)  { ImGui::OpenPopup("TexGraphTexturePicker"); _openTexturePickerPopup = false; }
        if (_openColorPickerPopup)    { ImGui::OpenPopup("TexGraphColorPicker"); _openColorPickerPopup = false; }
        if (_openSamplerPickerPopup)  { ImGui::OpenPopup("TexGraphSamplerPicker"); _openSamplerPickerPopup = false; }

        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;

        // 1. Background / Drop-to-Create popup
        BeginStyledPopup();
        if (ImGui::BeginPopup("TexGraphBgContext")) {
            RenderAddNodeMenuItems(vm, state, _popupSpawnCanvasPos, _newNodeSourcePinId);
            ImGui::EndPopup();
        }
        EndStyledPopup();

        // 2. Node context menu
        BeginStyledPopup();
        if (ImGui::BeginPopup("TexGraphNodeContext")) {
            if (const TextureGraphNodeData* node = vm.FindNode(_contextNodeId)) {
                if (node->type == TextureGraphNodeType::TextureSource) {
                    if (ImGui::MenuItem(SYN_ICON_IMAGE "  Change Texture...")) {
                        _texturePickerNodeId = node->id;
                        _texSearchQuery.clear();
                        _openTexturePickerPopup = true;
                    }
                    ImGui::Separator();
                } else if (node->type == TextureGraphNodeType::ColorTint) {
                    if (ImGui::MenuItem(SYN_ICON_BRUSH "  Edit Color...")) {
                        _colorPickerNodeId = node->id;
                        _openColorPickerPopup = true;
                    }
                    ImGui::Separator();
                } else if (node->type == TextureGraphNodeType::Sampler) {
                    if (ImGui::MenuItem(SYN_ICON_FILTER "  Change Sampler...")) {
                        _samplerPickerNodeId = node->id;
                        _openSamplerPickerPopup = true;
                    }
                    ImGui::Separator();
                }

                if (ImGui::MenuItem(SYN_ICON_CUT "  Break All Links")) {
                    for (const auto& pin : node->pins) {
                        vm.Dispatch(TexGraphBreakPinLinksIntent{ pin.id });
                    }
                }

                if (node->type != TextureGraphNodeType::Output) {
                    if (ImGui::MenuItem(SYN_ICON_COPY "  Duplicate Node")) {
                        const ImVec2 curPos = ed::GetNodePosition(ed::NodeId(node->id));
                        const glm::vec2 dupPos(curPos.x + 32.0f, curPos.y + 32.0f);
                        switch (node->type) {
                            case TextureGraphNodeType::TextureSource:
                                vm.Dispatch(TexGraphCreateTextureNodeIntent{ node->engineResourceId, dupPos, 0 });
                                break;
                            case TextureGraphNodeType::ColorTint:
                                vm.Dispatch(TexGraphCreateColorNodeIntent{ node->colorValue, node->name, dupPos, 0 });
                                break;
                            case TextureGraphNodeType::Scalar:
                                vm.Dispatch(TexGraphCreateScalarNodeIntent{ node->scalarValue, node->scalarMin, node->scalarMax, node->name, dupPos, 0 });
                                break;
                            case TextureGraphNodeType::Sampler:
                                vm.Dispatch(TexGraphCreateSamplerNodeIntent{ node->samplerId, dupPos, 0 });
                                break;
                            default: break;
                        }
                    }

                    ImGui::Separator();
                    if (ImGui::MenuItem(SYN_ICON_TRASH "  Delete Node")) {
                        vm.Dispatch(TexGraphDeleteNodeIntent{ node->id });
                    }
                }
            }
            ImGui::EndPopup();
        }
        EndStyledPopup();

        // 3. Link context menu
        BeginStyledPopup();
        if (ImGui::BeginPopup("TexGraphLinkContext")) {
            if (ImGui::MenuItem(SYN_ICON_CUT "  Disconnect")) {
                vm.Dispatch(TexGraphDeleteLinkIntent{ _contextLinkId });
            }
            ImGui::EndPopup();
        }
        EndStyledPopup();

        // 4. Pin context menu
        BeginStyledPopup();
        if (ImGui::BeginPopup("TexGraphPinContext")) {
            if (ImGui::MenuItem(SYN_ICON_CUT "  Break Pin Links")) {
                vm.Dispatch(TexGraphBreakPinLinksIntent{ _contextPinId });
            }
            ImGui::EndPopup();
        }
        EndStyledPopup();

        // 5. Texture Picker popup
        BeginStyledPopup();
        ImGui::SetNextWindowSizeConstraints(ImVec2(260.0f, 180.0f), ImVec2(360.0f, 380.0f));
        if (ImGui::BeginPopup("TexGraphTexturePicker")) {
            {
                Syn::UI::ScopedFont titleFont(theme.fonts.semiBold);
                ImGui::TextColored(p.textPrimary, SYN_ICON_IMAGE "  Select Texture");
            }
            ImGui::Spacing();
            UI::SearchBar({
                .id          = "TexGraphTexSearch",
                .value       = _texSearchQuery,
                .placeholder = UI::Raw("Filter textures..."),
                .onChange    = [&](std::string q) { _texSearchQuery = std::move(q); },
            });
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            const TextureGraphNodeData* curNode = vm.FindNode(_texturePickerNodeId);
            const uint32_t currentTexId = curNode ? curNode->engineResourceId : INVALID_TEXTURE_ID;
            const std::string filterLow = ToLowerStr(_texSearchQuery);

            if (ImGui::BeginChild("##TexGraphTexList", ImVec2(0.0f, 240.0f), false)) {
                if (filterLow.empty() || std::string("none").find(filterLow) != std::string::npos) {
                    if (ImGui::Selectable("None", currentTexId == INVALID_TEXTURE_ID)) {
                        vm.Dispatch(TexGraphSetTextureAssetIntent{ _texturePickerNodeId, INVALID_TEXTURE_ID });
                        ImGui::CloseCurrentPopup();
                    }
                }

                for (const auto& opt : state.availableTextures) {
                    if (!filterLow.empty() && ToLowerStr(opt.name).find(filterLow) == std::string::npos) continue;
                    ImGui::PushID(static_cast<int>(opt.id));
                    if (ImGui::Selectable(opt.name.c_str(), currentTexId == opt.id)) {
                        vm.Dispatch(TexGraphSetTextureAssetIntent{ _texturePickerNodeId, opt.id });
                        ImGui::CloseCurrentPopup();
                    }
                    ImGui::PopID();
                }
            }
            ImGui::EndChild();
            ImGui::EndPopup();
        }
        EndStyledPopup();

        // 6. Color Picker popup
        BeginStyledPopup();
        if (ImGui::BeginPopup("TexGraphColorPicker")) {
            if (const TextureGraphNodeData* node = vm.FindNode(_colorPickerNodeId)) {
                {
                    Syn::UI::ScopedFont titleFont(theme.fonts.semiBold);
                    ImGui::TextColored(p.textPrimary, SYN_ICON_BRUSH "  %s", node->name.c_str());
                }
                ImGui::Spacing();
                glm::vec4 col = node->colorValue;
                if (ImGui::ColorPicker4("##TexGraphColorPickerWidget", &col.x,
                    ImGuiColorEditFlags_AlphaBar | ImGuiColorEditFlags_PickerHueWheel | ImGuiColorEditFlags_DisplayRGB)) {
                    vm.Dispatch(TexGraphSetColorValueIntent{ node->id, col });
                }
            }
            ImGui::EndPopup();
        }
        EndStyledPopup();

        // 7. Sampler Picker popup
        BeginStyledPopup();
        ImGui::SetNextWindowSizeConstraints(ImVec2(220.0f, 0.0f), ImVec2(320.0f, 300.0f));
        if (ImGui::BeginPopup("TexGraphSamplerPicker")) {
            {
                Syn::UI::ScopedFont titleFont(theme.fonts.semiBold);
                ImGui::TextColored(p.textPrimary, SYN_ICON_FILTER "  Select Sampler");
            }
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            const TextureGraphNodeData* curNode = vm.FindNode(_samplerPickerNodeId);
            const uint32_t currentSamplerId = curNode ? curNode->samplerId : INVALID_SAMPLER_ID;

            for (const auto& opt : state.availableSamplers) {
                ImGui::PushID(static_cast<int>(opt.id));
                if (ImGui::Selectable(opt.name.c_str(), currentSamplerId == opt.id)) {
                    vm.Dispatch(TexGraphSetSamplerIntent{ _samplerPickerNodeId, opt.id });
                    ImGui::CloseCurrentPopup();
                }
                ImGui::PopID();
            }
            ImGui::EndPopup();
        }
        EndStyledPopup();

        // 8. Hover tooltip for long texture filenames
        if (!ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId)) {
            const ed::NodeId hoveredNodeId = ed::GetHoveredNode();
            if (hoveredNodeId) {
                if (const TextureGraphNodeData* hovered = vm.FindNode(static_cast<TextureGraphID>(hoveredNodeId.Get()))) {
                    if (hovered->type == TextureGraphNodeType::TextureSource && !hovered->name.empty() && hovered->name.size() > 22) {
                        ImGui::SetTooltip("%s", hovered->name.c_str());
                    }
                }
            }
        }
    }

    void TextureGraphView::RenderAddNodeMenuItems(TextureGraphViewModel& vm, const TextureGraphState& state,
        const glm::vec2& spawnPos, TextureGraphID autoConnectPinId)
    {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;

        const TextureGraphPinData* targetPin = (autoConnectPinId != 0) ? vm.FindPin(autoConnectPinId) : nullptr;
        const bool filterByPin = (targetPin != nullptr && targetPin->isInput);

        {
            Syn::UI::ScopedFont titleFont(theme.fonts.semiBold);
            ImGui::TextColored(p.textPrimary, "Add Node");
        }
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        if (!filterByPin || targetPin->dataType == TexturePinDataType::Texture) {
            if (ImGui::MenuItem(SYN_ICON_IMAGE "  Texture Source")) {
                vm.Dispatch(TexGraphCreateTextureNodeIntent{ INVALID_TEXTURE_ID, spawnPos, autoConnectPinId });
            }
        }

        if (!filterByPin || targetPin->dataType == TexturePinDataType::Color) {
            if (ImGui::MenuItem(SYN_ICON_BRUSH "  Color Tint")) {
                vm.Dispatch(TexGraphCreateColorNodeIntent{ state.output.tintColor, "Color Tint", spawnPos, autoConnectPinId });
            }
        }

        if (!filterByPin || targetPin->dataType == TexturePinDataType::Scalar) {
            if (ImGui::MenuItem(SYN_ICON_SLIDERS_H "  Scalar Parameter")) {
                float minV = 0.0f;
                float maxV = 4.0f;
                float curV = 1.0f;
                std::string label = "Scalar";
                if (targetPin) {
                    if (const TexturePinSpec* spec = TexturePinRegistry::FindSpec(targetPin->type)) {
                        minV = spec->minValue;
                        maxV = spec->maxValue;
                        curV = spec->defaultValue;
                        label = spec->displayName;
                    }
                    if (targetPin->type == TextureGraphPinType::Exposure) curV = state.output.exposure;
                    else if (targetPin->type == TextureGraphPinType::UvScale) curV = state.output.uvScale;
                }
                vm.Dispatch(TexGraphCreateScalarNodeIntent{ curV, minV, maxV, label, spawnPos, autoConnectPinId });
            }
        }

        if (!filterByPin || targetPin->dataType == TexturePinDataType::Sampler) {
            if (ImGui::MenuItem(SYN_ICON_FILTER "  Sampler")) {
                vm.Dispatch(TexGraphCreateSamplerNodeIntent{ INVALID_SAMPLER_ID, spawnPos, autoConnectPinId });
            }
        }

        if (!filterByPin) {
            ImGui::Separator();
            if (ImGui::MenuItem(SYN_ICON_PROJECT_DIAGRAM "  Auto Layout")) {
                vm.Dispatch(TexGraphAutoLayoutIntent{});
            }
            if (ImGui::MenuItem(SYN_ICON_ARROWS_ALT "  Fit View")) {
                _pendingFitView = true;
            }
        }
    }

    ImVec4 TextureGraphView::GetDataTypeColor(TexturePinDataType dataType) {
        switch (dataType) {
            case TexturePinDataType::Texture: return ImVec4(0.380f, 0.690f, 0.490f, 1.0f); // Muted studio emerald
            case TexturePinDataType::Color:   return ImVec4(0.840f, 0.640f, 0.340f, 1.0f); // Warm studio amber
            case TexturePinDataType::Scalar:  return ImVec4(0.420f, 0.660f, 0.900f, 1.0f); // Studio steel-blue
            case TexturePinDataType::Sampler: return ImVec4(0.560f, 0.540f, 0.880f, 1.0f); // Muted studio lavender
            default:                          return ImVec4(0.650f, 0.630f, 0.600f, 1.0f);
        }
    }
}
