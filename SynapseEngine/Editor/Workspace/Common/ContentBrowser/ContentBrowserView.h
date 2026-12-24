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
#include "Editor/Manager/IIconManager.h"
#include "Editor/Workspace/IView.h"
#include "EditorCore/ViewModels/Common/ContentBrowser/ContentBrowserViewModel.h"
#include <imgui.h>
#include <string>
#include <vector>

namespace Syn
{
    class ContentBrowserView : public IView<ContentBrowserViewModel>
    {
    public:
        explicit ContentBrowserView(IIconManager* iconManager, std::string windowId);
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

        void DrawTopBar(ContentBrowserViewModel& vm, const ContentBrowserState& state);
        void DrawFilterPopup(ContentBrowserViewModel& vm, const ContentBrowserState& state);
        void DrawSettingsPopup(ContentBrowserViewModel& vm, const ContentBrowserState& state);
        void DrawNewFolderModal(ContentBrowserViewModel& vm);

        void DrawFolderTreeCard(ContentBrowserViewModel& vm, const ContentBrowserState& state);
        void DrawContentCard(ContentBrowserViewModel& vm, const ContentBrowserState& state);
        void DrawContentGrid(ContentBrowserViewModel& vm, const ContentBrowserState& state);
        void DrawContentList(ContentBrowserViewModel& vm, const ContentBrowserState& state, float tableHeight);

        void DrawEntryTooltip(const FileEntry& entry, const std::string& rootPath) const;
        void DrawEntryContextMenu(ContentBrowserViewModel& vm, const FileEntry& entry, const std::string& rootPath);
        void DrawEmptyContextMenu(ContentBrowserViewModel& vm, const ContentBrowserState& state);

        static AssetVisualStyle GetVisualStyleForEntry(const FileEntry& entry);
        static std::string GetPayloadType(const std::string& extension);
        static std::string GetDisplayTitle(const FileEntry& entry, bool showExtension);
        static std::string GetRelativeDisplayPath(const std::string& path, const std::string& rootPath);
        static std::vector<BreadcrumbSegment> BuildBreadcrumbSegments(const ContentBrowserState& state);

    private:
        IIconManager* _iconManager = nullptr;
        std::string _windowId;
        bool _openNewFolderModal = false;
        std::string _newFolderName;
    };
}
