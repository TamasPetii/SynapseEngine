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
#include "EditorCore/Api/IFileSystemApi.h"

namespace Syn {
    class FileSystemApiImpl : public IFileSystemApi {
    public:
        std::vector<FileEntry> GetEntries(const std::string& directoryPath) const override;
        std::vector<FileEntry> GetSubDirectories(const std::string& directoryPath) const override;
        bool HasSubDirectories(const std::string& directoryPath, bool includeHidden = false) const override;
        std::vector<FileEntry> SearchEntriesRecursive(const std::string& directoryPath, const std::string& query, bool includeHidden = false) const override;
        bool CreateDirectory(const std::string& parentPath, const std::string& folderName) const override;
        std::string GetParentPath(const std::string& path) const override;
        bool IsValidPath(const std::string& path) const override;
    };
}