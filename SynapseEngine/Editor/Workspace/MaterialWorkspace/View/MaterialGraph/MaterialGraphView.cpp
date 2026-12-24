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

#include "MaterialGraphView.h"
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
            const ImVec2 pos(cursor.x + 14.0f, cursor.y - 6.0f);
            const ImVec2 min = pos;
            const ImVec2 max(pos.x + size.x + pad.x * 2.0f, pos.y + size.y + pad.y * 2.0f);

            ImDrawList* dl = ImGui::GetForegroundDrawList();
            dl->AddRectFilled(min, max, Syn::UI::ToU32(p.bgPopup), 4.0f);
            dl->AddRect(min, max, Syn::UI::ToU32(accent), 4.0f, 0, 1.2f);
            dl->AddText(ImVec2(min.x + pad.x, min.y + pad.y), Syn::UI::ToU32(p.textPrimary), label);
        }

        // Cohesive studio card chrome wrapper for every Material Graph node.
        // Strictly constrains header title width so long names never stretch nodes.
        class NodeCardScope {
        public:
            NodeCardScope(GraphID nodeId, float width, const char* icon, std::string_view title, const ImVec4& accent)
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

                // Category color accent strip along top edge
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
            GraphID _nodeId = 0;
            ImVec4 _accent{};
            ImVec2 _contentStart{};
            float _headerBottomY = 0.0f;
        };
    }

    MaterialGraphView::MaterialGraphView() {
        ed::Config config;
        config.SettingsFile = nullptr;
        config.EnableSmoothZoom = true;
        _context = ed::CreateEditor(&config);
    }

    MaterialGraphView::~MaterialGraphView() {
        if (_context) {
            ed::DestroyEditor(_context);
            _context = nullptr;
        }
    }

    MaterialGraphView::MaterialGraphView(MaterialGraphView&& other) noexcept
        : _context(other._context)
        , _lastLayoutRevision(other._lastLayoutRevision)
        , _pendingFitView(other._pendingFitView)
    {
        other._context = nullptr;
    }

    MaterialGraphView& MaterialGraphView::operator=(MaterialGraphView&& other) noexcept {
        if (this != &other) {
            if (_context) ed::DestroyEditor(_context);
            _context = other._context;
            _lastLayoutRevision = other._lastLayoutRevision;
            _pendingFitView = other._pendingFitView;
            other._context = nullptr;
        }
        return *this;
    }

    void MaterialGraphView::ApplyNodeEditorStyle() {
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
        s.FlowMarkerDistance        = 30.0f;
        s.FlowSpeed                 = 120.0f;
        s.FlowDuration              = 1.5f;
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

        s.Colors[ed::StyleColor_Bg]                = p.bgDeepest;
        s.Colors[ed::StyleColor_Grid]              = ImVec4(0.180f, 0.173f, 0.165f, 0.28f);
        s.Colors[ed::StyleColor_NodeBg]            = p.bgSurface;
        s.Colors[ed::StyleColor_NodeBorder]        = p.borderControl;
        s.Colors[ed::StyleColor_HovNodeBorder]     = p.accentHover;
        s.Colors[ed::StyleColor_SelNodeBorder]     = p.accentBorder;
        s.Colors[ed::StyleColor_NodeSelRect]       = ImVec4(p.accent.x, p.accent.y, p.accent.z, 0.16f);
        s.Colors[ed::StyleColor_NodeSelRectBorder] = p.accentBorder;
        s.Colors[ed::StyleColor_HovLinkBorder]     = p.accentHover;
        s.Colors[ed::StyleColor_SelLinkBorder]     = p.accentBorder;
        s.Colors[ed::StyleColor_HighlightLinkBorder] = p.accent;
        s.Colors[ed::StyleColor_LinkSelRect]       = ImVec4(p.accent.x, p.accent.y, p.accent.z, 0.16f);
        s.Colors[ed::StyleColor_LinkSelRectBorder] = p.accentBorder;
        s.Colors[ed::StyleColor_PinRect]           = ImVec4(p.accent.x, p.accent.y, p.accent.z, 0.35f);
        s.Colors[ed::StyleColor_PinRectBorder]     = p.accentBorder;
        s.Colors[ed::StyleColor_Flow]              = p.accentBorder;
        s.Colors[ed::StyleColor_FlowMarker]        = p.accentHover;
        s.Colors[ed::StyleColor_GroupBg]           = ImVec4(p.bgSurface.x, p.bgSurface.y, p.bgSurface.z, 0.45f);
        s.Colors[ed::StyleColor_GroupBorder]       = p.borderControl;
    }

    void MaterialGraphView::Draw(MaterialGraphViewModel& vm) {
        const auto& state = vm.GetState();

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.0f, 8.0f));
        const ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;

        if (ImGui::Begin(SYN_ICON_PROJECT_DIAGRAM " Material Graph", nullptr, windowFlags)) {
            RenderTopBar(vm, state);

            ImGui::Spacing();

            const ImVec2 canvasAvail = ImGui::GetContentRegionAvail();
            const ImVec2 panelSize(std::max(1.0f, canvasAvail.x), std::max(1.0f, canvasAvail.y));

            const ImGuiWindowFlags insetFlags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;
            UI::InsetPanel({
                .id      = "MaterialGraphFrame",
                .size    = panelSize,
                .padding = ImVec2(0.0f, 0.0f),
                .flags   = insetFlags,
            }, [&] {
                if (!state.isMaterialSelected) {
                    UI::EmptyState({
                        .icon  = UI::Icon::ProjectDiagram,
                        .title = UI::Raw("Select a material to inspect or edit its node graph."),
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

                    ed::Begin("MaterialEditorCanvas", ImVec2(std::max(1.0f, innerSize.x), std::max(1.0f, innerSize.y)));

                    // Apply pending positions for newly spawned or auto-laid-out nodes
                    bool clearedAnyPosition = false;
                    for (const auto& node : state.nodes) {
                        if (node.hasPendingPosition) {
                            ed::SetNodePosition(ed::NodeId(node.id), ImVec2(node.pendingPosition.x, node.pendingPosition.y));
                            clearedAnyPosition = true;
                        }
                    }
                    if (clearedAnyPosition) {
                        vm.Dispatch(ClearPendingNodePositionsIntent{});
                    }

                    // Render nodes (iterate snapshot since inline widgets may dispatch intents)
                    const auto nodesCopy = state.nodes;
                    for (const auto& node : nodesCopy) {
                        switch (node.type) {
                            case GraphNodeType::Material: DrawMaterialNode(vm, node, state); break;
                            case GraphNodeType::Texture:  DrawTextureNode(vm, node); break;
                            case GraphNodeType::Color:    DrawColorNode(vm, node); break;
                            case GraphNodeType::Scalar:   DrawScalarNode(vm, node); break;
                        }
                    }

                    // Render colored links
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

                    // Suspend canvas transform for screen-space context menus & popups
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

    void MaterialGraphView::RenderTopBar(MaterialGraphViewModel& vm, const MaterialGraphState& state) {
        const auto& p = Syn::UI::GetTheme().palette;
        const float barH = ImGui::GetFrameHeight();
        const float btnW = barH + 2.0f;
        constexpr float kGap = 3.0f;

        ImGui::BeginChild("##MaterialGraphTopBar", ImVec2(0.0f, barH), false,
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

        ImGui::BeginDisabled(!state.isMaterialSelected);
        UI::Button({
            .label   = UI::Raw("Add Node"),
            .id      = "mat.graph.add",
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
                ImGui::OpenPopup("GraphToolbarAddPopup");
            },
        });

        BeginStyledPopup();
        if (ImGui::BeginPopup("GraphToolbarAddPopup")) {
            RenderAddNodeMenuItems(vm, state, _popupSpawnCanvasPos, 0);
            ImGui::EndPopup();
        }
        EndStyledPopup();

        ImGui::SameLine(0.0f, kGap + 4.0f);
        UI::IconButton({
            .id      = "mat.graph.layout",
            .icon    = UI::Icon::ProjectDiagram,
            .tooltip = UI::Raw("Auto Layout Nodes"),
            .width   = btnW,
            .height  = barH,
            .onClick = [&] { vm.Dispatch(RequestAutoLayoutIntent{}); },
        });

        ImGui::SameLine(0.0f, kGap);
        UI::IconButton({
            .id      = "mat.graph.fit",
            .icon    = UI::Icon::ArrowsAlt,
            .tooltip = UI::Raw("Fit Graph to View"),
            .width   = btnW,
            .height  = barH,
            .onClick = [&] { _pendingFitView = true; },
        });

        ImGui::SameLine(0.0f, kGap);
        UI::IconButton({
            .id      = "mat.graph.refresh",
            .icon    = UI::Icon::Sync,
            .tooltip = UI::Raw("Rebuild Graph from Material"),
            .width   = btnW,
            .height  = barH,
            .onClick = [&] { vm.Dispatch(RefreshMaterialGraphIntent{}); },
        });
        ImGui::EndDisabled();

        if (state.isMaterialSelected) {
            const float availRight = ImGui::GetWindowContentRegionMax().x - ImGui::GetCursorPosX() - 18.0f;
            if (availRight > 60.0f) {
                const std::string fullBadge = std::format("{}  {} (#{})",
                    SYN_ICON_BRUSH, state.selectedMaterialName, state.selectedMaterialId);
                const std::string displayBadge = Syn::UI::TruncateWithEllipsis(fullBadge, availRight);
                const float textW = ImGui::CalcTextSize(displayBadge.c_str()).x;
                const float rightX = ImGui::GetWindowContentRegionMax().x - textW - 6.0f;

                ImGui::SameLine();
                ImGui::SetCursorPosX(std::max(ImGui::GetCursorPosX() + 12.0f, rightX));
                ImGui::AlignTextToFramePadding();
                ImGui::TextColored(p.textSecondary, "%s", displayBadge.c_str());
                if (ImGui::IsItemHovered()) {
                    ImGui::SetTooltip("%s (#%u)", state.selectedMaterialName.c_str(), state.selectedMaterialId);
                }
            }
        }

        ImGui::EndChild();
    }

    void MaterialGraphView::RenderCanvasInteractions(MaterialGraphViewModel& vm) {
        const auto& p = Syn::UI::GetTheme().palette;

        // Interactive link creation & drop-to-create node
        if (ed::BeginCreate(p.accentHover, 2.4f)) {
            ed::PinId startPinId, endPinId;
            if (ed::QueryNewLink(&startPinId, &endPinId)) {
                if (startPinId && endPinId) {
                    const GraphID sId = static_cast<GraphID>(startPinId.Get());
                    const GraphID eId = static_cast<GraphID>(endPinId.Get());
                    if (vm.CanCreateLink(sId, eId)) {
                        DrawLinkTooltip("Connect", p.success);
                        if (ed::AcceptNewItem(p.success, 3.0f)) {
                            vm.Dispatch(CreateLinkIntent{ sId, eId });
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
                    // Inside ed::Begin (not suspended), ImGui::GetMousePos() is already in canvas coordinates
                    const ImVec2 dropCanvas = ImGui::GetMousePos();
                    _newNodeSourcePinId = static_cast<GraphID>(draggedPinId.Get());
                    _popupSpawnCanvasPos = glm::vec2(dropCanvas.x - 196.0f, dropCanvas.y - 60.0f);
                    _openBgContextPopup = true;
                }
            }
        }
        ed::EndCreate();

        // Interactive link & node deletion (Delete key)
        if (ed::BeginDelete()) {
            ed::LinkId deletedLinkId;
            while (ed::QueryDeletedLink(&deletedLinkId)) {
                if (ed::AcceptDeletedItem()) {
                    vm.Dispatch(DeleteLinkIntent{ static_cast<GraphID>(deletedLinkId.Get()) });
                }
            }

            ed::NodeId deletedNodeId;
            while (ed::QueryDeletedNode(&deletedNodeId)) {
                const GraphID nId = static_cast<GraphID>(deletedNodeId.Get());
                const GraphNodeData* n = vm.FindNode(nId);
                if (n && n->type != GraphNodeType::Material) {
                    if (ed::AcceptDeletedItem()) {
                        vm.Dispatch(DeleteNodeIntent{ nId });
                    }
                } else {
                    ed::RejectDeletedItem();
                }
            }
        }
        ed::EndDelete();
    }

    void MaterialGraphView::DrawMaterialNode(MaterialGraphViewModel& vm, const GraphNodeData& node, const MaterialGraphState& state) {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;
        constexpr float kNodeWidth = 244.0f;
        constexpr float kPreviewSize = 148.0f;

        NodeCardScope card(node.id, kNodeWidth, SYN_ICON_BRUSH, "Material Output", p.accent);
        const ImVec2 contentStart = card.ContentStart();
        ImDrawList* dl = ImGui::GetWindowDrawList();

        // Centered Live PBR Material Preview
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (kNodeWidth - kPreviewSize) * 0.5f);
        const ImVec2 prevMin = ImGui::GetCursorScreenPos();
        const ImVec2 prevMax(prevMin.x + kPreviewSize, prevMin.y + kPreviewSize);

        Syn::UI::DrawInsetWell(dl, prevMin, prevMax, Syn::UI::ToU32(p.bgInset), Syn::UI::ToU32(p.borderDark), 6.0f);
        if (node.hasPreview && node.textureHandle != InvalidTextureHandle) {
            dl->AddImageRounded(
                node.textureHandle,
                ImVec2(prevMin.x + 1.0f, prevMin.y + 1.0f),
                ImVec2(prevMax.x - 1.0f, prevMax.y - 1.0f),
                ImVec2(node.uv0.x, node.uv0.y),
                ImVec2(node.uv1.x, node.uv1.y),
                IM_COL32_WHITE,
                5.0f
            );
        } else {
            const char* placeholder = "Material Preview";
            const ImVec2 ts = ImGui::CalcTextSize(placeholder);
            dl->AddText(
                ImVec2(prevMin.x + (kPreviewSize - ts.x) * 0.5f, prevMin.y + (kPreviewSize - ts.y) * 0.5f),
                Syn::UI::ToU32(p.textMuted),
                placeholder
            );
        }
        ImGui::Dummy(ImVec2(kPreviewSize, kPreviewSize));

        // Ellipsized material subtitle centered cleanly inside fixed node width
        if (!node.name.empty()) {
            ImGui::Dummy(ImVec2(0.0f, 3.0f));
            const std::string sub = Syn::UI::TruncateWithEllipsis(node.name, kNodeWidth - 6.0f);
            const float subW = ImGui::CalcTextSize(sub.c_str()).x;
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0f, (kNodeWidth - subW) * 0.5f));
            ImGui::TextColored(p.textMuted, "%s", sub.c_str());
        }
        ImGui::Dummy(ImVec2(0.0f, 5.0f));

        auto drawGroupHeading = [&](const char* heading) {
            const ImVec2 sepPos = ImGui::GetCursorScreenPos();
            Syn::UI::DrawEtchedSeparator(dl, sepPos.x, sepPos.x + kNodeWidth, sepPos.y + 2.0f);
            ImGui::Dummy(ImVec2(0.0f, 5.0f));
            {
                Syn::UI::ScopedFont medFont(theme.fonts.medium);
                ImGui::TextColored(p.textMuted, "%s", heading);
            }
            ImGui::Dummy(ImVec2(0.0f, 2.0f));
        };

        auto drawPinGroup = [&](const char* heading, GraphPinDataType filterType) {
            drawGroupHeading(heading);
            for (const auto& pin : node.pins) {
                if (pin.dataType == filterType) {
                    DrawInputPinRow(pin, vm.IsPinConnected(pin.id), state, contentStart, kNodeWidth);
                }
            }
        };

        drawPinGroup("Texture Maps", GraphPinDataType::Texture);
        drawPinGroup("Color Inputs", GraphPinDataType::Color);
        drawPinGroup("Scalar Inputs", GraphPinDataType::Scalar);
    }

    void MaterialGraphView::DrawTextureNode(MaterialGraphViewModel& vm, const GraphNodeData& node) {
        const auto& p = Syn::UI::GetTheme().palette;
        constexpr float kNodeWidth = 188.0f;
        constexpr float kPreviewSize = 124.0f;
        const ImVec4 texAccent = GetDataTypeColor(GraphPinDataType::Texture);

        NodeCardScope card(node.id, kNodeWidth, SYN_ICON_IMAGE, "Texture Sample", texAccent);
        const ImVec2 contentStart = card.ContentStart();
        ImDrawList* dl = ImGui::GetWindowDrawList();

        // Centered Texture Preview
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (kNodeWidth - kPreviewSize) * 0.5f);
        const ImVec2 prevMin = ImGui::GetCursorScreenPos();
        const ImVec2 prevMax(prevMin.x + kPreviewSize, prevMin.y + kPreviewSize);

        Syn::UI::DrawInsetWell(dl, prevMin, prevMax, Syn::UI::ToU32(p.bgInset), Syn::UI::ToU32(p.borderDark), 5.0f);
        if (node.hasPreview && node.textureHandle != InvalidTextureHandle) {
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
        ImGui::Spacing();

        const std::string displayTex = node.name.empty() ? "Select Texture..." : node.name;
        UI::Button({
            .label   = UI::Raw(displayTex),
            .id      = "TexPickBtn",
            .width   = kNodeWidth,
            .onClick = [&] {
                _texturePickerNodeId = node.id;
                _texSearchQuery.clear();
                _openTexturePickerPopup = true;
            },
        });

        ImGui::Spacing();

        if (!node.pins.empty()) {
            const GraphPinData& pin = node.pins[0];
            DrawOutputPinRow(pin, vm.IsPinConnected(pin.id), texAccent, contentStart, kNodeWidth);
        }
    }

    void MaterialGraphView::DrawColorNode(MaterialGraphViewModel& vm, const GraphNodeData& node) {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;
        constexpr float kNodeWidth = 188.0f;
        const ImVec4 colAccent = GetDataTypeColor(GraphPinDataType::Color);

        NodeCardScope card(node.id, kNodeWidth, SYN_ICON_BRUSH, node.name, colAccent);
        const ImVec2 contentStart = card.ContentStart();

        // Clickable color swatch bar (opens ColorPicker4 popup via ed::Suspend)
        constexpr float kSwatchH = 28.0f;
        const ImVec2 swMin = ImGui::GetCursorScreenPos();
        const ImVec2 swMax(swMin.x + kNodeWidth, swMin.y + kSwatchH);
        ImDrawList* dl = ImGui::GetWindowDrawList();

        if (ImGui::InvisibleButton("##ColorSwatchBtn", ImVec2(kNodeWidth, kSwatchH))) {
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
            const GraphPinData& pin = node.pins[0];
            DrawOutputPinRow(pin, vm.IsPinConnected(pin.id), colAccent, contentStart, kNodeWidth);
        }
    }

    void MaterialGraphView::DrawScalarNode(MaterialGraphViewModel& vm, const GraphNodeData& node) {
        constexpr float kNodeWidth = 188.0f;
        const ImVec4 scalarAccent = GetDataTypeColor(GraphPinDataType::Scalar);

        NodeCardScope card(node.id, kNodeWidth, SYN_ICON_SLIDERS_H, node.name, scalarAccent);
        const ImVec2 contentStart = card.ContentStart();

        UI::SliderFloat({
            .id       = "ScalarVal",
            .value    = node.scalarValue,
            .min      = node.scalarMin,
            .max      = node.scalarMax,
            .format   = "%.2f",
            .width    = kNodeWidth,
            .onChange = [&](float v) { vm.Dispatch(SetScalarNodeValueIntent{ node.id, v }); },
        });

        ImGui::Spacing();

        if (!node.pins.empty()) {
            const GraphPinData& pin = node.pins[0];
            DrawOutputPinRow(pin, vm.IsPinConnected(pin.id), scalarAccent, contentStart, kNodeWidth);
        }
    }

    void MaterialGraphView::DrawInputPinRow(const GraphPinData& pin, bool connected, const MaterialGraphState& state,
        const ImVec2& contentStart, float nodeWidth) const
    {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;
        const ImVec4 pinCol = GetPinColor(pin.type, pin.dataType);
        const float rowH = ImGui::GetTextLineHeight() + 4.0f;
        ImDrawList* dl = ImGui::GetWindowDrawList();

        ed::PushStyleVar(ed::StyleVar_PivotAlignment, ImVec2(0.0f, 0.5f));
        ed::BeginPin(ed::PinId(pin.id), ed::PinKind::Input);

        const ImVec2 pinStart = ImGui::GetCursorScreenPos();
        DrawPinSocket(ImVec2(pinStart.x + 6.0f, pinStart.y + rowH * 0.5f), pinCol, connected);

        ImGui::Dummy(ImVec2(16.0f, rowH));
        ImGui::SameLine(0.0f, 4.0f);
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + (rowH - ImGui::GetTextLineHeight()) * 0.5f);
        ImGui::TextColored(connected ? p.textPrimary : p.textSecondary, "%s", MaterialPinRegistry::GetDisplayName(pin.type));

        ed::EndPin();
        ed::PopStyleVar();

        // Live right-aligned value indicator flush with fixed nodeWidth
        if (pin.dataType == GraphPinDataType::Color) {
            const glm::vec4 colVal = MaterialPinRegistry::GetColorSlot(state.materialData, pin.type);
            const ImVec2 swMin(contentStart.x + nodeWidth - 22.0f, pinStart.y + 3.0f);
            const ImVec2 swMax(contentStart.x + nodeWidth - 2.0f, pinStart.y + rowH - 3.0f);
            dl->AddRectFilled(swMin, swMax, ImGui::ColorConvertFloat4ToU32(ImVec4(colVal.r, colVal.g, colVal.b, 1.0f)), 3.0f);
            dl->AddRect(swMin, swMax, Syn::UI::ToU32(p.borderDark), 3.0f, 0, 1.0f);
        } else if (pin.dataType == GraphPinDataType::Scalar) {
            const float val = MaterialPinRegistry::GetScalarSlot(state.materialData, pin.type);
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
        }
    }

    void MaterialGraphView::DrawOutputPinRow(const GraphPinData& pin, bool connected, const ImVec4& accentCol,
        const ImVec2& contentStart, float nodeWidth) const
    {
        const auto& p = Syn::UI::GetTheme().palette;
        const float rowH = ImGui::GetTextLineHeight() + 4.0f;
        const char* pinLbl = MaterialPinRegistry::GetDisplayName(pin.type);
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

    void MaterialGraphView::DrawPinSocket(const ImVec2& center, const ImVec4& color, bool connected) const {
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

    void MaterialGraphView::RenderSuspendedOverlays(MaterialGraphViewModel& vm, const MaterialGraphState& state) {
        // Query context menus inside ed::Suspend() so ImGui::GetMousePos() is real screen-space
        // and ed::ScreenToCanvas() returns exact canvas coordinates at any pan/zoom level.
        ed::NodeId ctxNode;
        ed::LinkId ctxLink;
        ed::PinId ctxPin;
        if (ed::ShowNodeContextMenu(&ctxNode)) {
            _contextNodeId = static_cast<GraphID>(ctxNode.Get());
            ImGui::OpenPopup("GraphNodeContext");
        } else if (ed::ShowPinContextMenu(&ctxPin)) {
            _contextPinId = static_cast<GraphID>(ctxPin.Get());
            ImGui::OpenPopup("GraphPinContext");
        } else if (ed::ShowLinkContextMenu(&ctxLink)) {
            _contextLinkId = static_cast<GraphID>(ctxLink.Get());
            ImGui::OpenPopup("GraphLinkContext");
        } else if (ed::ShowBackgroundContextMenu()) {
            _newNodeSourcePinId = 0;
            const ImVec2 mouseCanvas = ed::ScreenToCanvas(ImGui::GetMousePos());
            _popupSpawnCanvasPos = glm::vec2(mouseCanvas.x, mouseCanvas.y);
            ImGui::OpenPopup("GraphBgContext");
        }

        if (_openBgContextPopup)     { ImGui::OpenPopup("GraphBgContext"); _openBgContextPopup = false; }
        if (_openTexturePickerPopup) { ImGui::OpenPopup("GraphTexturePicker"); _openTexturePickerPopup = false; }
        if (_openColorPickerPopup)   { ImGui::OpenPopup("GraphColorPicker"); _openColorPickerPopup = false; }

        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;

        // 1. Background / Drop-to-Create popup
        BeginStyledPopup();
        if (ImGui::BeginPopup("GraphBgContext")) {
            RenderAddNodeMenuItems(vm, state, _popupSpawnCanvasPos, _newNodeSourcePinId);
            ImGui::EndPopup();
        }
        EndStyledPopup();

        // 2. Node context menu
        BeginStyledPopup();
        if (ImGui::BeginPopup("GraphNodeContext")) {
            if (const GraphNodeData* node = vm.FindNode(_contextNodeId)) {
                if (node->type == GraphNodeType::Texture) {
                    if (ImGui::MenuItem(SYN_ICON_IMAGE "  Change Texture...")) {
                        _texturePickerNodeId = node->id;
                        _texSearchQuery.clear();
                        _openTexturePickerPopup = true;
                    }
                    ImGui::Separator();
                } else if (node->type == GraphNodeType::Color) {
                    if (ImGui::MenuItem(SYN_ICON_BRUSH "  Edit Color...")) {
                        _colorPickerNodeId = node->id;
                        _openColorPickerPopup = true;
                    }
                    ImGui::Separator();
                }

                if (ImGui::MenuItem(SYN_ICON_CUT "  Break All Links")) {
                    for (const auto& pin : node->pins) {
                        vm.Dispatch(BreakPinLinksIntent{ pin.id });
                    }
                }

                if (node->type != GraphNodeType::Material) {
                    if (ImGui::MenuItem(SYN_ICON_COPY "  Duplicate Node")) {
                        const ImVec2 curPos = ed::GetNodePosition(ed::NodeId(node->id));
                        const glm::vec2 dupPos(curPos.x + 32.0f, curPos.y + 32.0f);
                        if (node->type == GraphNodeType::Texture) {
                            vm.Dispatch(CreateTextureNodeIntent{ node->engineResourceId, dupPos, 0 });
                        } else if (node->type == GraphNodeType::Color) {
                            vm.Dispatch(CreateColorNodeIntent{ node->colorValue, node->name, dupPos, 0 });
                        } else if (node->type == GraphNodeType::Scalar) {
                            vm.Dispatch(CreateScalarNodeIntent{ node->scalarValue, node->scalarMin, node->scalarMax, node->name, dupPos, 0 });
                        }
                    }

                    ImGui::Separator();
                    if (ImGui::MenuItem(SYN_ICON_TRASH "  Delete Node")) {
                        vm.Dispatch(DeleteNodeIntent{ node->id });
                    }
                }
            }
            ImGui::EndPopup();
        }
        EndStyledPopup();

        // 3. Link context menu
        BeginStyledPopup();
        if (ImGui::BeginPopup("GraphLinkContext")) {
            if (ImGui::MenuItem(SYN_ICON_CUT "  Disconnect")) {
                vm.Dispatch(DeleteLinkIntent{ _contextLinkId });
            }
            ImGui::EndPopup();
        }
        EndStyledPopup();

        // 4. Pin context menu
        BeginStyledPopup();
        if (ImGui::BeginPopup("GraphPinContext")) {
            if (ImGui::MenuItem(SYN_ICON_CUT "  Break Pin Links")) {
                vm.Dispatch(BreakPinLinksIntent{ _contextPinId });
            }
            ImGui::EndPopup();
        }
        EndStyledPopup();

        // 5. Texture Picker popup for Texture Sample nodes
        BeginStyledPopup();
        ImGui::SetNextWindowSizeConstraints(ImVec2(260.0f, 180.0f), ImVec2(360.0f, 380.0f));
        if (ImGui::BeginPopup("GraphTexturePicker")) {
            {
                Syn::UI::ScopedFont titleFont(theme.fonts.semiBold);
                ImGui::TextColored(p.textPrimary, SYN_ICON_IMAGE "  Select Texture");
            }
            ImGui::Spacing();
            UI::SearchBar({
                .id          = "GraphTexSearch",
                .value       = _texSearchQuery,
                .placeholder = UI::Raw("Filter textures..."),
                .onChange    = [&](std::string q) { _texSearchQuery = std::move(q); },
            });
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            const GraphNodeData* curNode = vm.FindNode(_texturePickerNodeId);
            const uint32_t currentTexId = curNode ? curNode->engineResourceId : INVALID_TEXTURE_ID;
            const std::string filterLow = ToLowerStr(_texSearchQuery);

            if (ImGui::BeginChild("##GraphTexList", ImVec2(0.0f, 240.0f), false)) {
                if (filterLow.empty() || std::string("none").find(filterLow) != std::string::npos) {
                    if (ImGui::Selectable("None", currentTexId == INVALID_TEXTURE_ID)) {
                        vm.Dispatch(SetTextureNodeAssetIntent{ _texturePickerNodeId, INVALID_TEXTURE_ID });
                        ImGui::CloseCurrentPopup();
                    }
                }

                for (const auto& opt : state.availableTextures) {
                    if (!filterLow.empty() && ToLowerStr(opt.name).find(filterLow) == std::string::npos) continue;
                    ImGui::PushID(static_cast<int>(opt.id));
                    if (ImGui::Selectable(opt.name.c_str(), currentTexId == opt.id)) {
                        vm.Dispatch(SetTextureNodeAssetIntent{ _texturePickerNodeId, opt.id });
                        ImGui::CloseCurrentPopup();
                    }
                    ImGui::PopID();
                }
            }
            ImGui::EndChild();

            ImGui::EndPopup();
        }
        EndStyledPopup();

        // 6. Color Picker popup for Color Parameter nodes
        BeginStyledPopup();
        if (ImGui::BeginPopup("GraphColorPicker")) {
            if (const GraphNodeData* node = vm.FindNode(_colorPickerNodeId)) {
                {
                    Syn::UI::ScopedFont titleFont(theme.fonts.semiBold);
                    ImGui::TextColored(p.textPrimary, SYN_ICON_BRUSH "  %s", node->name.c_str());
                }
                ImGui::Spacing();
                glm::vec4 col = node->colorValue;
                if (ImGui::ColorPicker4("##GraphColorPickerWidget", &col.x,
                    ImGuiColorEditFlags_AlphaBar | ImGuiColorEditFlags_PickerHueWheel | ImGuiColorEditFlags_DisplayRGB)) {
                    vm.Dispatch(SetColorNodeValueIntent{ node->id, col });
                }
            }
            ImGui::EndPopup();
        }
        EndStyledPopup();

        // 7. Clean screen-space hover tooltip for long texture or material names
        if (!ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId)) {
            const ed::NodeId hoveredNodeId = ed::GetHoveredNode();
            if (hoveredNodeId) {
                if (const GraphNodeData* hovered = vm.FindNode(static_cast<GraphID>(hoveredNodeId.Get()))) {
                    if ((hovered->type == GraphNodeType::Texture || hovered->type == GraphNodeType::Material) &&
                        !hovered->name.empty() && hovered->name.size() > 24) {
                        ImGui::SetTooltip("%s", hovered->name.c_str());
                    }
                }
            }
        }
    }

    void MaterialGraphView::RenderAddNodeMenuItems(MaterialGraphViewModel& vm, const MaterialGraphState& state,
        const glm::vec2& spawnPos, GraphID autoConnectPinId)
    {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;

        const GraphPinData* targetPin = (autoConnectPinId != 0) ? vm.FindPin(autoConnectPinId) : nullptr;
        const bool filterByPin = (targetPin != nullptr && targetPin->isInput);

        {
            Syn::UI::ScopedFont titleFont(theme.fonts.semiBold);
            ImGui::TextColored(p.textPrimary, "Add Node");
        }
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        if (!filterByPin || targetPin->dataType == GraphPinDataType::Texture) {
            if (ImGui::MenuItem(SYN_ICON_IMAGE "  Texture Sample")) {
                vm.Dispatch(CreateTextureNodeIntent{ INVALID_TEXTURE_ID, spawnPos, autoConnectPinId });
            }
        }

        if (!filterByPin || targetPin->dataType == GraphPinDataType::Color) {
            if (ImGui::MenuItem(SYN_ICON_BRUSH "  Color Parameter")) {
                glm::vec4 initialCol(1.0f);
                std::string label = "Color";
                if (targetPin) {
                    initialCol = MaterialPinRegistry::GetColorSlot(state.materialData, targetPin->type);
                    label = MaterialPinRegistry::GetDisplayName(targetPin->type);
                }
                vm.Dispatch(CreateColorNodeIntent{ initialCol, label, spawnPos, autoConnectPinId });
            }
        }

        if (!filterByPin || targetPin->dataType == GraphPinDataType::Scalar) {
            if (ImGui::MenuItem(SYN_ICON_SLIDERS_H "  Scalar Parameter")) {
                float minV = 0.0f;
                float maxV = 1.0f;
                float curV = 0.5f;
                std::string label = "Scalar";
                if (targetPin) {
                    if (const MaterialPinSpec* spec = MaterialPinRegistry::FindSpec(targetPin->type)) {
                        minV = spec->minValue;
                        maxV = spec->maxValue;
                        label = spec->displayName;
                    }
                    curV = MaterialPinRegistry::GetScalarSlot(state.materialData, targetPin->type);
                }
                vm.Dispatch(CreateScalarNodeIntent{ curV, minV, maxV, label, spawnPos, autoConnectPinId });
            }
        }

        if (!filterByPin) {
            ImGui::Separator();
            if (ImGui::MenuItem(SYN_ICON_PROJECT_DIAGRAM "  Auto Layout")) {
                vm.Dispatch(RequestAutoLayoutIntent{});
            }
            if (ImGui::MenuItem(SYN_ICON_ARROWS_ALT "  Fit View")) {
                _pendingFitView = true;
            }
        }
    }

    ImVec4 MaterialGraphView::GetPinColor(GraphPinType type, GraphPinDataType dataType) {
        if (const MaterialPinSpec* spec = MaterialPinRegistry::FindSpec(type); spec && spec->isNormalMap) {
            return ImVec4(0.560f, 0.540f, 0.880f, 1.0f); // Muted studio tangent-normal lavender
        }
        return GetDataTypeColor(dataType);
    }

    ImVec4 MaterialGraphView::GetDataTypeColor(GraphPinDataType dataType) {
        switch (dataType) {
            case GraphPinDataType::Texture: return ImVec4(0.380f, 0.690f, 0.490f, 1.0f); // Muted studio emerald
            case GraphPinDataType::Color:   return ImVec4(0.840f, 0.640f, 0.340f, 1.0f); // Warm studio amber
            case GraphPinDataType::Scalar:  return ImVec4(0.420f, 0.660f, 0.900f, 1.0f); // Studio steel-blue
            default:                        return ImVec4(0.650f, 0.630f, 0.600f, 1.0f);
        }
    }
}
