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

#include "AnimationPropertiesView.h"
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

        const char* GetChannelName(AnimationChannelType channel) {
            switch (channel) {
                case AnimationChannelType::Position: return "Position";
                case AnimationChannelType::Rotation: return "Rotation";
                case AnimationChannelType::Scale:    return "Scale";
                default:                             return "None";
            }
        }
    }

    void AnimationPropertiesView::Draw(AnimationPropertiesViewModel& vm) {
        const AnimationPropertiesState& state = vm.GetState();

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 8.0f));
        const ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;

        if (ImGui::Begin(SYN_ICON_INFO_CIRCLE " Animation Properties##AnimPropsWindow", nullptr, windowFlags)) {
            Syn::UI::CardExpandCommand expandCmd = Syn::UI::CardExpandCommand::None;
            RenderTopBar(expandCmd);

            if (!state.hasSelection) {
                const auto& p = Syn::UI::GetTheme().palette;
                const char* msg = "Select an animation, bone, or keyframe to inspect and edit its properties.";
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
            if (ImGui::BeginChild("##AnimPropsCardsScroll", ImVec2(0.0f, 0.0f), ImGuiChildFlags_AlwaysUseWindowPadding)) {
                Syn::UI::ScopedCardExpandCommand expandScope(expandCmd);

                if (state.isKeyframeSelected) {
                    RenderKeyframeTransformCard(vm, state);
                }
                if (state.isNodeSelected) {
                    RenderNodeTransformCard(vm, state);
                    RenderSelectedNodeCard(state);
                }
                RenderAnimationOverviewCard(vm, state);
            }
            ImGui::EndChild();
            ImGui::PopStyleVar();
        }

        ImGui::End();
        ImGui::PopStyleVar();
    }

    void AnimationPropertiesView::RenderTopBar(UI::CardExpandCommand& outExpandCmd) {
        const float barH = ImGui::GetFrameHeight();
        const ImVec2 btnSize(barH + 2.0f, barH);

        ImGui::BeginChild("##AnimPropsTopBar", ImVec2(0.0f, barH), false,
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

        if (Syn::UI::IconButton("##ExpandAllAnimProps", SYN_ICON_EXPAND_ALL, "Expand All", false, btnSize)) {
            outExpandCmd = Syn::UI::CardExpandCommand::ExpandAll;
        }
        ImGui::SameLine(0.0f, 3.0f);
        if (Syn::UI::IconButton("##CollapseAllAnimProps", SYN_ICON_COLLAPSE_ALL, "Collapse All", false, btnSize)) {
            outExpandCmd = Syn::UI::CardExpandCommand::CollapseAll;
        }
        ImGui::SameLine(0.0f, 6.0f);
        Syn::UI::SearchInput("##SearchAnimProps", "Search properties...", _searchBuffer, sizeof(_searchBuffer));

        ImGui::EndChild();
        ImGui::Spacing();
    }

    void AnimationPropertiesView::RenderKeyframeTransformCard(AnimationPropertiesViewModel& vm, const AnimationPropertiesState& state) {
        const char* chanName = GetChannelName(state.keyframeSelection.channel);
        const std::string keyIdxStr = std::format("#{} / {}", state.keyframeSelection.keyIndex + 1, state.keyframeChannelCount);
        const std::string timeStr = std::format("{:.3f} s", state.keyframeTimeSeconds);

        const bool showTrack   = MatchesFilter("Track", state.keyframeTrackName) || MatchesFilter("Keyframe");
        const bool showChannel = MatchesFilter("Channel", chanName) || MatchesFilter("Keyframe");
        const bool showKeyIdx  = MatchesFilter("Key Index", keyIdxStr) || MatchesFilter("Keyframe");
        const bool showFrame   = MatchesFilter("Frame") || MatchesFilter("Keyframe");
        const bool showTime    = MatchesFilter("Time", timeStr) || MatchesFilter("Keyframe");
        const bool showValue   = MatchesFilter(chanName) || MatchesFilter("Value") || MatchesFilter("Transform") || MatchesFilter("Keyframe");

        if (_searchBuffer[0] != '\0' && !showTrack && !showChannel && !showKeyIdx && !showFrame && !showTime && !showValue) {
            return;
        }

        auto& open = _cardStates.try_emplace("KeyframeTransform", true).first->second;
        if (Syn::UI::BeginCard("Keyframe Transform", SYN_ICON_KEY, open)) {
            int32_t frame = state.keyframeFrame;
            glm::vec3 val = state.keyframeValue;
            bool modified = false;
            const int32_t maxFrame = state.frameCount > 0 ? static_cast<int32_t>(state.frameCount - 1) : 0;

            if (Syn::UI::BeginPropertyGrid("##AnimKeyframeGrid")) {
                if (showTrack)   DrawReadOnlyRow("Track", state.keyframeTrackName, false, state.keyframeTrackName.c_str());
                if (showChannel) DrawReadOnlyRow("Channel", chanName, false);
                if (showKeyIdx)  DrawReadOnlyRow("Key Index", keyIdxStr, true);

                if (showFrame) {
                    Syn::UI::BeginProperty("Frame");
                    if (Syn::UI::SliderInt("##AnimKeyFrame", &frame, 0, maxFrame, "%d")) {
                        modified = true;
                    }
                }

                if (showTime) {
                    DrawReadOnlyRow("Time", timeStr, true);
                }

                if (showValue) {
                    bool deactivated = false;
                    const float resetVal = (state.keyframeSelection.channel == AnimationChannelType::Scale) ? 1.0f : 0.0f;
                    Syn::UI::BeginProperty(chanName);
                    if (Syn::UI::DrawVec3Control("##AnimKeyValue", val, resetVal, deactivated)) {
                        modified = true;
                    }
                }

                Syn::UI::EndPropertyGrid();
            }

            if (modified) {
                vm.Dispatch(AnimPropsSetKeyframeDataIntent{ frame, val });
            }

            if (_searchBuffer[0] == '\0') {
                ImGui::Spacing();
                const float halfW = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
                if (Syn::UI::BeveledButton(SYN_ICON_CLOCK " Jump Playhead", ImVec2(halfW, 0.0f))) {
                    vm.Dispatch(AnimPropsJumpToSelectedKeyIntent{});
                }
                ImGui::SameLine();
                ImGui::BeginDisabled(state.keyframeChannelCount <= 1);
                if (Syn::UI::BeveledButton(SYN_ICON_TRASH " Delete Key", ImVec2(halfW, 0.0f))) {
                    vm.Dispatch(AnimPropsDeleteSelectedKeyIntent{});
                }
                ImGui::EndDisabled();
            }
        }
        Syn::UI::EndCard();
    }

    void AnimationPropertiesView::RenderNodeTransformCard(AnimationPropertiesViewModel& vm, const AnimationPropertiesState& state) {
        const bool showPos   = MatchesFilter("Position") || MatchesFilter("Transform") || MatchesFilter("Bone");
        const bool showRot   = MatchesFilter("Rotation") || MatchesFilter("Transform") || MatchesFilter("Bone");
        const bool showScale = MatchesFilter("Scale")    || MatchesFilter("Transform") || MatchesFilter("Bone");

        if (_searchBuffer[0] != '\0' && !showPos && !showRot && !showScale) return;

        auto& open = _cardStates.try_emplace("BoneTransform", true).first->second;
        if (Syn::UI::BeginCard("Bone Default Transform", SYN_ICON_ARROWS_ALT, open)) {
            glm::vec3 pos = state.nodePosition;
            glm::vec3 rot = state.nodeRotation;
            glm::vec3 scl = state.nodeScale;
            bool modified = false;

            if (Syn::UI::BeginPropertyGrid("##AnimNodeTransformGrid")) {
                bool deactivated = false;

                if (showPos) {
                    Syn::UI::BeginProperty("Position");
                    if (Syn::UI::DrawVec3Control("##AnimNodePos", pos, 0.0f, deactivated)) {
                        modified = true;
                    }
                }
                if (showRot) {
                    Syn::UI::BeginProperty("Rotation");
                    if (Syn::UI::DrawVec3Control("##AnimNodeRot", rot, 0.0f, deactivated)) {
                        modified = true;
                    }
                }
                if (showScale) {
                    Syn::UI::BeginProperty("Scale");
                    if (Syn::UI::DrawVec3Control("##AnimNodeScale", scl, 1.0f, deactivated)) {
                        modified = true;
                    }
                }

                Syn::UI::EndPropertyGrid();
            }

            if (modified) {
                vm.Dispatch(AnimPropsSetNodeTransformIntent{ pos, rot, scl });
            }

            if (state.isAnimatedBone && _searchBuffer[0] == '\0') {
                const auto& p = Syn::UI::GetTheme().palette;
                ImGui::Spacing();
                ImGui::TextColored(p.textMuted, "Insert Key at Frame %u", state.currentFrame);
                ImGui::Spacing();
                const float gap = ImGui::GetStyle().ItemSpacing.x;
                const float thirdW = (ImGui::GetContentRegionAvail().x - gap * 2.0f) / 3.0f;
                if (Syn::UI::BeveledButton(SYN_ICON_PLUS " Pos", ImVec2(thirdW, 0.0f))) {
                    vm.Dispatch(AnimPropsInsertKeyAtPlayheadIntent{ AnimationChannelType::Position });
                }
                ImGui::SameLine();
                if (Syn::UI::BeveledButton(SYN_ICON_PLUS " Rot", ImVec2(thirdW, 0.0f))) {
                    vm.Dispatch(AnimPropsInsertKeyAtPlayheadIntent{ AnimationChannelType::Rotation });
                }
                ImGui::SameLine();
                if (Syn::UI::BeveledButton(SYN_ICON_PLUS " Scale", ImVec2(thirdW, 0.0f))) {
                    vm.Dispatch(AnimPropsInsertKeyAtPlayheadIntent{ AnimationChannelType::Scale });
                }
            }
        }
        Syn::UI::EndCard();
    }

    void AnimationPropertiesView::RenderSelectedNodeCard(const AnimationPropertiesState& state) {
        const std::string kindStr = state.isAnimatedBone ? "Animated Bone" : "Static Skeleton Node";
        const std::string nodeIdxStr = std::format("#{}", state.selectedNodeIndex);
        const std::string trackIdxStr = state.isAnimatedBone ? std::format("#{}", state.trackIndex) : "None";
        const std::string posKeysStr = std::format("{}", state.positionKeyCount);
        const std::string rotKeysStr = std::format("{}", state.rotationKeyCount);
        const std::string sclKeysStr = std::format("{}", state.scaleKeyCount);

        const bool showName   = MatchesFilter("Node Name", state.nodeName);
        const bool showKind   = MatchesFilter("Node Type", kindStr);
        const bool showIdx    = MatchesFilter("Node Index", nodeIdxStr);
        const bool showParent = MatchesFilter("Parent Node", state.parentNodeName);
        const bool showTrack  = state.isAnimatedBone && MatchesFilter("Track Index", trackIdxStr);
        const bool showKeys   = state.isAnimatedBone && (MatchesFilter("Position Keys") || MatchesFilter("Rotation Keys") || MatchesFilter("Scale Keys"));

        if (_searchBuffer[0] != '\0' && !showName && !showKind && !showIdx && !showParent && !showTrack && !showKeys) {
            return;
        }

        const char* icon = state.isAnimatedBone ? SYN_ICON_BONE : SYN_ICON_PROJECT_DIAGRAM;
        auto& open = _cardStates.try_emplace("SelectedBone", true).first->second;
        if (Syn::UI::BeginCard("Selected Bone / Node", icon, open)) {
            if (Syn::UI::BeginPropertyGrid("##AnimNodeInfoGrid")) {
                if (showName)   DrawReadOnlyRow("Node Name", state.nodeName, false, state.nodeName.c_str());
                if (showKind)   DrawReadOnlyRow("Node Type", kindStr, false);
                if (showIdx)    DrawReadOnlyRow("Node Index", nodeIdxStr, true);
                if (showParent) DrawReadOnlyRow("Parent Node", state.parentNodeName, false, state.parentNodeName.c_str());
                if (state.isAnimatedBone) {
                    if (showTrack) DrawReadOnlyRow("Track Index", trackIdxStr, true);
                    if (showKeys) {
                        DrawReadOnlyRow("Position Keys", posKeysStr, true);
                        DrawReadOnlyRow("Rotation Keys", rotKeysStr, true);
                        DrawReadOnlyRow("Scale Keys", sclKeysStr, true);
                    }
                }
                Syn::UI::EndPropertyGrid();
            }
        }
        Syn::UI::EndCard();
    }

    void AnimationPropertiesView::RenderAnimationOverviewCard(AnimationPropertiesViewModel& vm, const AnimationPropertiesState& state) {
        const std::string idStr = std::format("#{}", state.selectedAnimationId);
        const std::string baseModelStr = !state.baseModelName.empty()
            ? std::format("{} (#{})", state.baseModelName, state.baseModelId)
            : (state.baseModelId != 0xFFFFFFFF ? std::format("Model #{}", state.baseModelId) : "None");
        const std::string durationStr = std::format("{:.2f} s", state.durationInSeconds);
        const std::string framesStr = std::format("{}", state.frameCount);
        const std::string rateStr = std::format("{:.0f} fps", state.sampleRate);
        const std::string tpsStr = std::format("{:.1f} ticks/s", state.ticksPerSecond);
        const std::string bonesStr = std::format("{} / {}", state.trackCount, state.nodeCount);
        const std::string vramStr = FormatByteSize(state.gpuMemoryBytes);
        const std::string boundsStr = FormatVec3Extent(state.globalAabbMin, state.globalAabbMax);
        const std::string radiusStr = std::format("{:.2f}", state.globalRadius);

        const bool showName   = MatchesFilter("Animation Name", state.animationName);
        const bool showId     = MatchesFilter("Animation ID", idStr);
        const bool showPath   = !state.animationPath.empty() && MatchesFilter("Source Path", state.animationPath);
        const bool showBase   = MatchesFilter("Base Model", baseModelStr);
        const bool showDur    = MatchesFilter("Duration", durationStr);
        const bool showFrames = MatchesFilter("Frames", framesStr);
        const bool showRate   = MatchesFilter("Sample Rate", rateStr);
        const bool showTps    = MatchesFilter("Tick Rate", tpsStr);
        const bool showBones  = MatchesFilter("Animated Bones", bonesStr);
        const bool showVram   = MatchesFilter("Allocated VRAM", vramStr);
        const bool showBounds = MatchesFilter("Global Bounds", boundsStr);
        const bool showRad    = MatchesFilter("Bound Radius", radiusStr);

        if (_searchBuffer[0] != '\0' &&
            !showName && !showId && !showPath && !showBase && !showDur && !showFrames &&
            !showRate && !showTps && !showBones && !showVram && !showBounds && !showRad) {
            return;
        }

        auto& open = _cardStates.try_emplace("AnimationOverview", true).first->second;
        if (Syn::UI::BeginCard("Animation Overview", SYN_ICON_FILM, open)) {
            const auto& theme = Syn::UI::GetTheme();
            const auto& p = theme.palette;

            if (Syn::UI::BeginPropertyGrid("##AnimOverviewGrid")) {
                if (showName) DrawReadOnlyRow("Animation Name", state.animationName, false, state.animationName.c_str());
                if (showId)   DrawReadOnlyRow("Animation ID", idStr, true);
                if (showPath) {
                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);
                    ImGui::AlignTextToFramePadding();
                    ImGui::TextColored(p.textSecondary, "Source Path");

                    ImGui::TableSetColumnIndex(1);
                    const float btnW = ImGui::GetFrameHeight();
                    const float availW = std::max(40.0f, ImGui::GetContentRegionAvail().x - btnW - 4.0f);
                    const std::string shortPath = Syn::UI::EllipsizeText(state.animationPath, availW);
                    ImGui::AlignTextToFramePadding();
                    {
                        Syn::UI::ScopedFont mono(theme.fonts.mono);
                        ImGui::TextColored(p.textMuted, "%s", shortPath.c_str());
                    }
                    if (ImGui::IsItemHovered()) {
                        ImGui::SetTooltip("%s", state.animationPath.c_str());
                    }
                    ImGui::SameLine(0.0f, 4.0f);
                    if (Syn::UI::IconButton("##CopyAnimPath", SYN_ICON_COPY, "Copy full path", false, ImVec2(btnW, btnW))) {
                        ImGui::SetClipboardText(state.animationPath.c_str());
                    }
                }
                if (showBase)   DrawReadOnlyRow("Base Model", baseModelStr, false, baseModelStr.c_str());
                if (showDur)    DrawReadOnlyRow("Duration", durationStr, true);
                if (showFrames) DrawReadOnlyRow("Frames", framesStr, true);
                if (showRate)   DrawReadOnlyRow("Sample Rate", rateStr, true);
                if (showTps)    DrawReadOnlyRow("Tick Rate", tpsStr, true);
                if (showBones)  DrawReadOnlyRow("Animated Bones", bonesStr, true);
                if (showVram)   DrawReadOnlyRow("Allocated VRAM", vramStr, true, std::format("{} bytes", state.gpuMemoryBytes).c_str());
                if (showBounds) DrawReadOnlyRow("Global Bounds", boundsStr, true);
                if (showRad)    DrawReadOnlyRow("Bound Radius", radiusStr, true);

                Syn::UI::EndPropertyGrid();
            }

            if (state.hasModifiedAnimation && _searchBuffer[0] == '\0') {
                ImGui::Spacing();
                if (Syn::UI::BeveledButton(SYN_ICON_SYNC " Reset Animation Edits", ImVec2(-1.0f, 0.0f))) {
                    vm.Dispatch(AnimPropsResetAnimationIntent{});
                }
            }
        }
        Syn::UI::EndCard();
    }

    void AnimationPropertiesView::DrawReadOnlyRow(const char* label, const std::string& value, bool mono, const char* tooltip) const {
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

    bool AnimationPropertiesView::MatchesFilter(std::string_view label, std::string_view value) const {
        if (_searchBuffer[0] == '\0') return true;
        const std::string q = ToLowerStr(_searchBuffer);
        if (ToLowerStr(label).find(q) != std::string::npos) return true;
        if (!value.empty() && ToLowerStr(value).find(q) != std::string::npos) return true;
        return false;
    }
}
