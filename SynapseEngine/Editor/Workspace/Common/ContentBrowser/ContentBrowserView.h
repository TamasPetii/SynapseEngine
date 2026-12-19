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
#include "Editor/Workspace/IView.h"
#include "EditorCore/ViewModels/Common/ContentBrowser/ContentBrowserViewModel.h"
#include "Editor/Manager/IIconManager.h"
#include <imgui.h>
#include <unordered_map>
#include <string>
#include <vector>

namespace Syn {
    class ContentBrowserView : public IView<ContentBrowserViewModel> {
    public:
        explicit ContentBrowserView(IIconManager* iconManager, const std::string& windowTitle);
        ~ContentBrowserView() override = default;

        void Draw(ContentBrowserViewModel& vm) override;

    private:
        struct AssetVisualStyle {
            const char* glyph = nullptr;
            ImVec4 color = ImVec4(0.65f, 0.63f, 0.60f, 1.0f);
            std::string badge;
        };

        struct BreadcrumbSegment {
            std::string label;
            std::string fullPath;
        };

        void RenderTopBar(ContentBrowserViewModel& vm, const ContentBrowserState& state);
        void RenderBreadCrumbs(ContentBrowserViewModel& vm, const ContentBrowserState& state, float maxWidth);
        void RenderFilterPopup(ContentBrowserViewModel& vm, const ContentBrowserState& state);
        void RenderSettingsPopup(ContentBrowserViewModel& vm, const ContentBrowserState& state);
        void RenderNewFolderPopup(ContentBrowserViewModel& vm);

        void RenderFolderTreePanel(ContentBrowserViewModel& vm, const ContentBrowserState& state, float panelBottomY);
        void RenderContentGrid(ContentBrowserViewModel& vm, const ContentBrowserState& state);
        void RenderContentList(ContentBrowserViewModel& vm, const ContentBrowserState& state);

        void DrawEntryTooltip(const FileEntry& entry, const std::string& rootPath) const;
        void DrawEntryContextMenu(ContentBrowserViewModel& vm, const FileEntry& entry, const std::string& rootPath);
        void DrawEmptyContextMenu(ContentBrowserViewModel& vm, const ContentBrowserState& state);

        static AssetVisualStyle GetVisualStyleForEntry(const FileEntry& entry);
        static std::string GetPayloadType(const std::string& extension);
        static std::string GetDisplayTitle(const FileEntry& entry, bool showExtension);
        static std::string GetRelativeDisplayPath(const std::string& path, const std::string& rootPath);
        static std::string FormatFileSize(uint64_t bytes);
        static std::vector<BreadcrumbSegment> BuildBreadcrumbSegments(const ContentBrowserState& state);

    private:
        IIconManager* _iconManager = nullptr;

        std::unordered_map<std::string, bool> _cardStates;
        float _leftPanelWidth = 235.0f;
        std::string _windowTitle;

        bool _openNewFolderPopup = false;
        char _newFolderBuffer[128] = {};
    };
}
