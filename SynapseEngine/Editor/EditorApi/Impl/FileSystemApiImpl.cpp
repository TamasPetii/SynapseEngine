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

#include "FileSystemApiImpl.h"
#include <filesystem>
#include <algorithm>
#include <cctype>
#include <system_error>

namespace Syn {
    namespace {
        std::string ToLowerCopy(const std::string& s) {
            std::string out = s;
            std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) {
                return static_cast<char>(std::tolower(c));
            });
            return out;
        }

        bool IsHiddenName(const std::string& name) {
            return !name.empty() && name[0] == '.';
        }

        FileEntry BuildFileEntry(const std::filesystem::directory_entry& entry) {
            std::error_code ec;
            FileEntry fileEntry;
            const auto& path = entry.path();
            fileEntry.name = path.filename().string();
            fileEntry.path = path.generic_string();
            fileEntry.isDirectory = entry.is_directory(ec);
            fileEntry.isHidden = IsHiddenName(fileEntry.name);
            if (!fileEntry.isDirectory) {
                fileEntry.extension = ToLowerCopy(path.extension().string());
                const auto fsize = entry.file_size(ec);
                fileEntry.sizeBytes = ec ? 0 : static_cast<uint64_t>(fsize);
            }
            return fileEntry;
        }

        bool CompareEntriesDefault(const FileEntry& a, const FileEntry& b) {
            if (a.isDirectory != b.isDirectory) return a.isDirectory > b.isDirectory;
            return ToLowerCopy(a.name) < ToLowerCopy(b.name);
        }
    }

    std::vector<FileEntry> FileSystemApiImpl::GetEntries(const std::string& directoryPath) const {
        std::vector<FileEntry> entries;
        std::error_code ec;

        if (!std::filesystem::exists(directoryPath, ec) || !std::filesystem::is_directory(directoryPath, ec)) {
            return entries;
        }

        for (const auto& entry : std::filesystem::directory_iterator(directoryPath, std::filesystem::directory_options::skip_permission_denied, ec)) {
            if (ec) {
                ec.clear();
                continue;
            }
            entries.push_back(BuildFileEntry(entry));
        }

        std::sort(entries.begin(), entries.end(), CompareEntriesDefault);
        return entries;
    }

    std::vector<FileEntry> FileSystemApiImpl::GetSubDirectories(const std::string& directoryPath) const {
        std::vector<FileEntry> dirs;
        std::error_code ec;

        if (!std::filesystem::exists(directoryPath, ec) || !std::filesystem::is_directory(directoryPath, ec)) {
            return dirs;
        }

        for (const auto& entry : std::filesystem::directory_iterator(directoryPath, std::filesystem::directory_options::skip_permission_denied, ec)) {
            if (ec) {
                ec.clear();
                continue;
            }
            std::error_code dirEc;
            if (!entry.is_directory(dirEc) || dirEc) continue;
            dirs.push_back(BuildFileEntry(entry));
        }

        std::sort(dirs.begin(), dirs.end(), CompareEntriesDefault);
        return dirs;
    }

    bool FileSystemApiImpl::HasSubDirectories(const std::string& directoryPath, bool includeHidden) const {
        std::error_code ec;
        if (!std::filesystem::exists(directoryPath, ec) || !std::filesystem::is_directory(directoryPath, ec)) {
            return false;
        }

        for (const auto& entry : std::filesystem::directory_iterator(directoryPath, std::filesystem::directory_options::skip_permission_denied, ec)) {
            if (ec) {
                ec.clear();
                continue;
            }
            std::error_code dirEc;
            if (!entry.is_directory(dirEc) || dirEc) continue;
            if (!includeHidden && IsHiddenName(entry.path().filename().string())) continue;
            return true;
        }
        return false;
    }

    std::vector<FileEntry> FileSystemApiImpl::SearchEntriesRecursive(const std::string& directoryPath, const std::string& query, bool includeHidden) const {
        std::vector<FileEntry> results;
        std::error_code ec;

        if (query.empty() || !std::filesystem::exists(directoryPath, ec) || !std::filesystem::is_directory(directoryPath, ec)) {
            return results;
        }

        const std::string lowerQuery = ToLowerCopy(query);
        constexpr size_t kMaxResults = 512;

        std::filesystem::recursive_directory_iterator it(
            directoryPath,
            std::filesystem::directory_options::skip_permission_denied,
            ec
        );
        std::filesystem::recursive_directory_iterator end;

        for (; it != end && results.size() < kMaxResults; it.increment(ec)) {
            if (ec) {
                ec.clear();
                continue;
            }
            const std::string name = it->path().filename().string();
            const bool hidden = IsHiddenName(name);
            if (!includeHidden && hidden) {
                std::error_code dirEc;
                if (it->is_directory(dirEc) && !dirEc) {
                    it.disable_recursion_pending();
                }
                continue;
            }

            if (ToLowerCopy(name).find(lowerQuery) != std::string::npos) {
                results.push_back(BuildFileEntry(*it));
            }
        }

        std::sort(results.begin(), results.end(), CompareEntriesDefault);
        return results;
    }

    bool FileSystemApiImpl::CreateDirectory(const std::string& parentPath, const std::string& folderName) const {
        if (parentPath.empty() || folderName.empty()) return false;
        if (folderName.find_first_of("/\\:*?\"<>|") != std::string::npos) return false;

        std::error_code ec;
        const std::filesystem::path target = std::filesystem::path(parentPath) / folderName;
        if (std::filesystem::exists(target, ec)) return false;

        return std::filesystem::create_directory(target, ec) && !ec;
    }

    std::string FileSystemApiImpl::GetParentPath(const std::string& path) const {
        std::filesystem::path p(path);
        if (p.has_filename() && p.filename().empty()) {
            p = p.parent_path();
        }
        std::filesystem::path parent = p.parent_path();
        std::string result = parent.generic_string();
        if (result == p.generic_string()) {
            return "";
        }
        return result;
    }

    bool FileSystemApiImpl::IsValidPath(const std::string& path) const {
        std::error_code ec;
        return std::filesystem::exists(path, ec) && std::filesystem::is_directory(path, ec);
    }
}