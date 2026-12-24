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
#include "Editor/Workspace/IWorkspace.h"
#include "Editor/EditorApi/EditorContext.h"
#include "Editor/Manager/IconManager.h"
#include "EditorCore/Api/IFileDialogApi.h"
#include <string>

namespace Syn {
    class VideoWorkspace : public IWorkspace {
    public:
        VideoWorkspace(EditorContext* context, IconManager* iconManager, IFileDialogApi* fileDialog, const std::string& assetPath);
        ~VideoWorkspace() override = default;

        void Initialize() override;
        void OnActivate() override;

    private:
        EditorContext* _context = nullptr;
        IconManager* _iconManager = nullptr;
        IFileDialogApi* _fileDialog = nullptr;
        std::string _assetPath;
    };
}
