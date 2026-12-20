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

#include "ModelPropertiesView.h"
#include "Editor/Manager/EditorIcons.h"
#include "Editor/Style/EditorTheme.h"
#include "Editor/Widgets/Controls.h"
#include "Editor/Widgets/PropertyGrid.h"
#include "Editor/Widgets/SurfaceWidgets.h"
#include "Editor/Widgets/Vector3Widget.h"

#include <imgui.h>
#include <algorithm>
#include <cctype>
#include <format>

namespace Syn {
    namespace {
        std::string ToLowerStr(std::string_view input) {
            std::string out(input);
            std::transform(out.begin(), out.end(), out.begin(),
                [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return out;
        }

        std::string FormatCount(uint64_t count) {
            if (count >= 1'000'000ULL) return std::format("{:.2f} M", static_cast<double>(count) / 1'000'000.0);
            if (count >= 1'000ULL)     return std::format("{:.1f} K", static_cast<double>(count) / 1'000.0);
            return std::format("{}", count);
        }

        std::string FormatByteSize(uint64_t bytes) {
            if (bytes == 0) return "0 B";
            constexpr double kKB = 1024.0;
            constexpr double kMB = kKB * 1024.0;
            constexpr double kGB = kMB * 1024.0;
            if (bytes >= static_cast<uint64_t>(kGB)) return std::format("{:.2f} GB", static_cast<double>(bytes) / kGB);
            if (bytes >= static_cast<uint64_t>(kMB)) return std::format("{:.2f} MB", static_cast<double>(bytes) / kMB);
            if (bytes >= static_cast<uint64_t>(kKB)) return std::format("{:.1f} KB", static_cast<double>(bytes) / kKB);
            return std::format("{} B", bytes);
        }

        std::string FormatVec3Extent(const glm::vec3& aabbMin, const glm::vec3& aabbMax) {
            const glm::vec3 sz = glm::max(glm::vec3(0.0f), aabbMax - aabbMin);
            return std::format("{:.2f} x {:.2f} x {:.2f}", sz.x, sz.y, sz.z);
        }
    }

    void ModelPropertiesView::Draw(ModelPropertiesViewModel& vm) {
        const ModelPropertiesState& state = vm.GetState();

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));
        const ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;

        if (ImGui::Begin(SYN_ICON_INFO_CIRCLE " Model Properties##ModelPropsWindow", nullptr, windowFlags)) {
            Syn::UI::CardExpandCommand expandCmd = Syn::UI::CardExpandCommand::None;
            RenderTopBar(expandCmd);

            if (!state.hasSelection) {
                const auto& p = Syn::UI::GetTheme().palette;
                const char* msg = "Select a model or mesh node to inspect and edit its properties.";
                const ImVec2 ts = ImGui::CalcTextSize(msg);
                const ImVec2 avail = ImGui::GetContentRegionAvail();
                ImGui::SetCursorPos(ImVec2(
                    std::max(12.0f, (avail.x - ts.x) * 0.5f),
                    std::max(24.0f, (avail.y - ts.y) * 0.35f)
                ));
                ImGui::TextColored(p.textMuted, "%s", msg);
                ImGui::End();
                ImGui::PopStyleVar();
                return;
            }

            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(4.0f, 4.0f));
            if (ImGui::BeginChild("##ModelPropsCardsScroll", ImVec2(0.0f, 0.0f), ImGuiChildFlags_AlwaysUseWindowPadding)) {
                Syn::UI::ScopedCardExpandCommand expandScope(expandCmd);

                if (state.isNodeSelected) {
                    RenderNodeTransformCard(vm, state);
                    RenderSelectedNodeCard(state);
                }
                RenderModelOverviewCard(vm, state);
            }
            ImGui::EndChild();
            ImGui::PopStyleVar();
        }

        ImGui::End();
        ImGui::PopStyleVar();
    }

    void ModelPropertiesView::RenderTopBar(UI::CardExpandCommand& outExpandCmd) {
        const float barH = ImGui::GetFrameHeight();
        const ImVec2 btnSize(barH + 2.0f, barH);

        ImGui::BeginChild("##ModelPropsTopBar", ImVec2(0.0f, barH), false,
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

        if (Syn::UI::IconButton("##ExpandAllModelProps", SYN_ICON_EXPAND_ALL, "Expand All", false, btnSize)) {
            outExpandCmd = Syn::UI::CardExpandCommand::ExpandAll;
        }
        ImGui::SameLine(0.0f, 3.0f);
        if (Syn::UI::IconButton("##CollapseAllModelProps", SYN_ICON_COLLAPSE_ALL, "Collapse All", false, btnSize)) {
            outExpandCmd = Syn::UI::CardExpandCommand::CollapseAll;
        }
        ImGui::SameLine(0.0f, 6.0f);
        Syn::UI::SearchInput("##SearchModelProps", "Search properties...", _searchBuffer, sizeof(_searchBuffer));

        ImGui::EndChild();
        ImGui::Spacing();
    }

    void ModelPropertiesView::RenderNodeTransformCard(ModelPropertiesViewModel& vm, const ModelPropertiesState& state) {
        const bool showPos   = MatchesFilter("Position") || MatchesFilter("Transform");
        const bool showRot   = MatchesFilter("Rotation") || MatchesFilter("Transform");
        const bool showScale = MatchesFilter("Scale")    || MatchesFilter("Transform");

        if (_searchBuffer[0] != '\0' && !showPos && !showRot && !showScale) return;

        auto& open = _cardStates.try_emplace("NodeTransform", true).first->second;
        if (Syn::UI::BeginCard("Node Transform", SYN_ICON_ARROWS_ALT, open)) {
            glm::vec3 pos = state.localPosition;
            glm::vec3 rot = state.localRotation;
            glm::vec3 scl = state.localScale;
            bool modified = false;

            if (Syn::UI::BeginPropertyGrid("##ModelNodeTransformGrid")) {
                bool deactivated = false;

                if (showPos) {
                    Syn::UI::BeginProperty("Position");
                    if (Syn::UI::DrawVec3Control("##ModelNodePos", pos, 0.0f, deactivated)) {
                        modified = true;
                    }
                }

                if (showRot) {
                    Syn::UI::BeginProperty("Rotation");
                    if (Syn::UI::DrawVec3Control("##ModelNodeRot", rot, 0.0f, deactivated)) {
                        modified = true;
                    }
                }

                if (showScale) {
                    Syn::UI::BeginProperty("Scale");
                    if (Syn::UI::DrawVec3Control("##ModelNodeScale", scl, 1.0f, deactivated)) {
                        modified = true;
                    }
                }

                Syn::UI::EndPropertyGrid();
            }

            if (modified) {
                vm.Dispatch(ModelPropertiesSetNodeTransformIntent{ pos, rot, scl });
            }

            if (state.hasModifiedTransforms && _searchBuffer[0] == '\0') {
                ImGui::Spacing();
                const float halfW = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
                if (Syn::UI::BeveledButton(SYN_ICON_SYNC " Reset Node", ImVec2(halfW, 0.0f))) {
                    vm.Dispatch(ModelPropertiesResetNodeTransformIntent{});
                }
                ImGui::SameLine();
                if (Syn::UI::BeveledButton(SYN_ICON_SYNC " Reset All", ImVec2(halfW, 0.0f))) {
                    vm.Dispatch(ModelPropertiesResetAllTransformsIntent{});
                }
            }
        }
        Syn::UI::EndCard();
    }

    void ModelPropertiesView::RenderSelectedNodeCard(const ModelPropertiesState& state) {
        const std::string kindStr = state.isMeshNode ? "Mesh Node" : "Transform Group";
        const std::string nodeIdxStr = std::format("#{}", state.nodeIndex);
        const std::string meshIdxStr = state.isMeshNode ? std::format("#{}", state.meshIndex) : "None";
        const std::string matStr = state.nodeMaterialName.empty()
            ? (state.nodeMaterialId != 0xFFFFFFFF ? std::format("Material #{}", state.nodeMaterialId) : "None")
            : std::format("{} (#{})", state.nodeMaterialName, state.nodeMaterialId);
        const std::string vertStr = FormatCount(state.nodeVertexCount);
        const std::string triStr = FormatCount(state.nodeIndexCount / 3u);
        const std::string meshletStr = FormatCount(state.nodeMeshletCount);
        const std::string boundsStr = FormatVec3Extent(state.nodeAabbMin, state.nodeAabbMax);
        const std::string radiusStr = std::format("{:.2f}", state.nodeRadius);

        const bool showName    = MatchesFilter("Node Name", state.nodeName);
        const bool showKind    = MatchesFilter("Node Type", kindStr);
        const bool showNodeIdx = MatchesFilter("Node Index", nodeIdxStr);
        const bool showParent  = MatchesFilter("Parent Node", state.parentNodeName);
        const bool showMeshIdx = state.isMeshNode && MatchesFilter("Mesh Index", meshIdxStr);
        const bool showMat     = state.isMeshNode && MatchesFilter("Material", matStr);
        const bool showVerts   = state.isMeshNode && MatchesFilter("Vertices", vertStr);
        const bool showTris    = state.isMeshNode && MatchesFilter("Triangles", triStr);
        const bool showMlets   = state.isMeshNode && MatchesFilter("Meshlets", meshletStr);
        const bool showBounds  = state.isMeshNode && MatchesFilter("Local Bounds", boundsStr);
        const bool showRad     = state.isMeshNode && MatchesFilter("Bound Radius", radiusStr);
        const bool showLods    = state.isMeshNode && MatchesFilter("LOD Chain");

        if (_searchBuffer[0] != '\0' &&
            !showName && !showKind && !showNodeIdx && !showParent &&
            !showMeshIdx && !showMat && !showVerts && !showTris &&
            !showMlets && !showBounds && !showRad && !showLods) {
            return;
        }

        const char* cardIcon = state.isMeshNode ? SYN_ICON_DRAW_POLYGON : SYN_ICON_PROJECT_DIAGRAM;
        auto& open = _cardStates.try_emplace("SelectedNode", true).first->second;
        if (Syn::UI::BeginCard("Selected Node", cardIcon, open)) {
            if (Syn::UI::BeginPropertyGrid("##ModelNodeInfoGrid")) {
                if (showName)    DrawReadOnlyRow("Node Name", state.nodeName, false, state.nodeName.c_str());
                if (showKind)    DrawReadOnlyRow("Node Type", kindStr, false);
                if (showNodeIdx) DrawReadOnlyRow("Node Index", nodeIdxStr, true);
                if (showParent)  DrawReadOnlyRow("Parent Node", state.parentNodeName, false, state.parentNodeName.c_str());

                if (state.isMeshNode) {
                    if (showMeshIdx) DrawReadOnlyRow("Mesh Index", meshIdxStr, true);
                    if (showMat)     DrawReadOnlyRow("Material", matStr, false, matStr.c_str());
                    if (showVerts)   DrawReadOnlyRow("Vertices", vertStr, true, std::format("{} vertices", state.nodeVertexCount).c_str());
                    if (showTris)    DrawReadOnlyRow("Triangles (LOD0)", triStr, true, std::format("{} triangles", state.nodeIndexCount / 3u).c_str());
                    if (showMlets)   DrawReadOnlyRow("Meshlets (LOD0)", meshletStr, true);
                    if (showBounds)  DrawReadOnlyRow("Local Bounds", boundsStr, true);
                    if (showRad)     DrawReadOnlyRow("Bound Radius", radiusStr, true);
                }

                Syn::UI::EndPropertyGrid();
            }

            if (showLods) {
                const auto& theme = Syn::UI::GetTheme();
                const auto& p = theme.palette;

                ImGui::Spacing();
                {
                    Syn::UI::ScopedFont med(theme.fonts.medium);
                    ImGui::TextColored(p.textMuted, "LOD Chain");
                }
                ImGui::Spacing();

                const ImGuiTableFlags tblFlags =
                    ImGuiTableFlags_BordersInnerV |
                    ImGuiTableFlags_PadOuterX |
                    ImGuiTableFlags_SizingStretchProp |
                    ImGuiTableFlags_NoSavedSettings;

                ImGui::PushStyleColor(ImGuiCol_TableHeaderBg, p.bgInset);
                ImGui::PushStyleColor(ImGuiCol_TableBorderLight, p.borderSubtle);
                ImGui::PushStyleColor(ImGuiCol_TableBorderStrong, p.borderDark);
                ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(8.0f, 3.0f));

                if (ImGui::BeginTable("##MeshLodTable", 3, tblFlags)) {
                    ImGui::TableSetupColumn("LOD",       ImGuiTableColumnFlags_WidthStretch, 0.24f);
                    ImGui::TableSetupColumn("Triangles", ImGuiTableColumnFlags_WidthStretch, 0.40f);
                    ImGui::TableSetupColumn("Meshlets",  ImGuiTableColumnFlags_WidthStretch, 0.36f);

                    ImGui::TableNextRow(ImGuiTableRowFlags_Headers);
                    for (int c = 0; c < 3; ++c) {
                        ImGui::TableSetColumnIndex(c);
                        Syn::UI::ScopedFont hdrFont(theme.fonts.semiBold);
                        ImGui::PushStyleColor(ImGuiCol_Text, p.textSecondary);
                        ImGui::TableHeader(ImGui::TableGetColumnName(c));
                        ImGui::PopStyleColor();
                    }

                    for (uint32_t lod = 0; lod < 4; ++lod) {
                        ImGui::TableNextRow();
                        ImGui::TableSetColumnIndex(0);
                        {
                            Syn::UI::ScopedFont mono(theme.fonts.mono);
                            ImGui::TextColored(p.textSecondary, "LOD %u", lod);
                        }
                        ImGui::TableSetColumnIndex(1);
                        {
                            Syn::UI::ScopedFont mono(theme.fonts.mono);
                            ImGui::TextColored(p.textPrimary, "%s", FormatCount(state.lodStats[lod].triangleCount).c_str());
                        }
                        ImGui::TableSetColumnIndex(2);
                        {
                            Syn::UI::ScopedFont mono(theme.fonts.mono);
                            ImGui::TextColored(p.textMuted, "%s", FormatCount(state.lodStats[lod].meshletCount).c_str());
                        }
                    }

                    ImGui::EndTable();
                }

                ImGui::PopStyleVar();
                ImGui::PopStyleColor(3);
            }
        }
        Syn::UI::EndCard();
    }

    void ModelPropertiesView::RenderModelOverviewCard(ModelPropertiesViewModel& vm, const ModelPropertiesState& state) {
        const uint32_t lod0Tris = (state.globalLod0IndexCount > 0 ? state.globalLod0IndexCount : state.globalIndexCount) / 3u;
        const std::string idStr = std::format("#{}", state.selectedModelId);
        const std::string nodesStr = std::format("{}", state.totalNodeCount);
        const std::string meshesStr = std::format("{}", state.globalMeshCount);
        const std::string vertsStr = FormatCount(state.globalVertexCount);
        const std::string trisStr = FormatCount(lod0Tris);
        const std::string vramStr = FormatByteSize(state.gpuMemoryBytes);
        const std::string boundsStr = FormatVec3Extent(state.globalAabbMin, state.globalAabbMax);
        const std::string radiusStr = std::format("{:.2f}", state.globalRadius);

        const bool showName   = MatchesFilter("Model Name", state.modelName);
        const bool showId     = MatchesFilter("Model ID", idStr);
        const bool showPath   = !state.modelPath.empty() && MatchesFilter("Source Path", state.modelPath);
        const bool showNodes  = MatchesFilter("Total Nodes", nodesStr);
        const bool showMeshes = MatchesFilter("Total Meshes", meshesStr);
        const bool showVerts  = MatchesFilter("Vertices", vertsStr);
        const bool showTris   = MatchesFilter("Triangles", trisStr);
        const bool showVram   = MatchesFilter("Allocated VRAM", vramStr);
        const bool showBounds = MatchesFilter("Global Bounds", boundsStr);
        const bool showRad    = MatchesFilter("Bound Radius", radiusStr);

        if (_searchBuffer[0] != '\0' &&
            !showName && !showId && !showPath && !showNodes && !showMeshes &&
            !showVerts && !showTris && !showVram && !showBounds && !showRad) {
            return;
        }

        auto& open = _cardStates.try_emplace("ModelOverview", true).first->second;
        if (Syn::UI::BeginCard("Model Overview", SYN_ICON_CUBE, open)) {
            const auto& theme = Syn::UI::GetTheme();
            const auto& p = theme.palette;

            if (Syn::UI::BeginPropertyGrid("##ModelOverviewGrid")) {
                if (showName)   DrawReadOnlyRow("Model Name", state.modelName, false, state.modelName.c_str());
                if (showId)     DrawReadOnlyRow("Model ID", idStr, true);
                if (showPath) {
                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);
                    ImGui::AlignTextToFramePadding();
                    ImGui::TextColored(p.textSecondary, "Source Path");

                    ImGui::TableSetColumnIndex(1);
                    const float btnW = ImGui::GetFrameHeight();
                    const float availW = std::max(40.0f, ImGui::GetContentRegionAvail().x - btnW - 4.0f);
                    const std::string shortPath = Syn::UI::EllipsizeText(state.modelPath, availW);
                    ImGui::AlignTextToFramePadding();
                    {
                        Syn::UI::ScopedFont mono(theme.fonts.mono);
                        ImGui::TextColored(p.textMuted, "%s", shortPath.c_str());
                    }
                    if (ImGui::IsItemHovered()) {
                        ImGui::SetTooltip("%s", state.modelPath.c_str());
                    }
                    ImGui::SameLine(0.0f, 4.0f);
                    if (Syn::UI::IconButton("##CopyModelPath", SYN_ICON_COPY, "Copy full path", false, ImVec2(btnW, btnW))) {
                        ImGui::SetClipboardText(state.modelPath.c_str());
                    }
                }
                if (showNodes)  DrawReadOnlyRow("Total Nodes", nodesStr, true);
                if (showMeshes) DrawReadOnlyRow("Total Meshes", meshesStr, true);
                if (showVerts)  DrawReadOnlyRow("Vertices", vertsStr, true, std::format("{} vertices", state.globalVertexCount).c_str());
                if (showTris)   DrawReadOnlyRow("Triangles (LOD0)", trisStr, true, std::format("{} triangles", lod0Tris).c_str());
                if (showVram)   DrawReadOnlyRow("Allocated VRAM", vramStr, true, std::format("{} bytes", state.gpuMemoryBytes).c_str());
                if (showBounds) DrawReadOnlyRow("Global Bounds", boundsStr, true);
                if (showRad)    DrawReadOnlyRow("Bound Radius", radiusStr, true);

                Syn::UI::EndPropertyGrid();
            }

            if (state.hasModifiedTransforms && !state.isNodeSelected && _searchBuffer[0] == '\0') {
                ImGui::Spacing();
                if (Syn::UI::BeveledButton(SYN_ICON_SYNC " Reset All Node Transforms", ImVec2(-1.0f, 0.0f))) {
                    vm.Dispatch(ModelPropertiesResetAllTransformsIntent{});
                }
            }
        }
        Syn::UI::EndCard();
    }

    void ModelPropertiesView::DrawReadOnlyRow(const char* label, const std::string& value, bool mono, const char* tooltip) const {
        const auto& theme = Syn::UI::GetTheme();
        const auto& p = theme.palette;

        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::AlignTextToFramePadding();
        ImGui::TextColored(p.textSecondary, "%s", label);

        ImGui::TableSetColumnIndex(1);
        ImGui::AlignTextToFramePadding();
        const float availW = std::max(30.0f, ImGui::GetContentRegionAvail().x);
        {
            Syn::UI::ScopedFont font(mono ? theme.fonts.mono : theme.fonts.regular);
            const std::string fitted = Syn::UI::EllipsizeText(value, availW);
            ImGui::TextColored(p.textPrimary, "%s", fitted.c_str());
        }
        if (ImGui::IsItemHovered() && (tooltip || value.size() > 24)) {
            ImGui::SetTooltip("%s", tooltip ? tooltip : value.c_str());
        }
    }

    bool ModelPropertiesView::MatchesFilter(std::string_view label, std::string_view value) const {
        if (_searchBuffer[0] == '\0') return true;
        const std::string q = ToLowerStr(_searchBuffer);
        if (ToLowerStr(label).find(q) != std::string::npos) return true;
        if (!value.empty() && ToLowerStr(value).find(q) != std::string::npos) return true;
        return false;
    }
}
