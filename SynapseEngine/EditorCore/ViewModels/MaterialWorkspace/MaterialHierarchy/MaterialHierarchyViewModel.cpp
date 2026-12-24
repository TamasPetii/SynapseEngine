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

#include "MaterialHierarchyViewModel.h"
#include <algorithm>
#include <cctype>
#include <unordered_set>

namespace Syn {
    namespace {
        std::string ToLowerStr(const std::string& s) {
            std::string out = s;
            std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) {
                return static_cast<char>(std::tolower(c));
            });
            return out;
        }
    }

    MaterialHierarchyViewModel::MaterialHierarchyViewModel(IMaterialApi* materialApi, IPreviewApi* previewApi)
        : _materialApi(materialApi), _previewApi(previewApi)
    {}

    void MaterialHierarchyViewModel::SyncWithEngine() {
        if (!_materialApi) return;

        const uint64_t currentVersion = _materialApi->GetVersion();
        const uint32_t currentSelection = _materialApi->GetSelectedMaterial();

        if (currentVersion != _lastEngineVersion || _isDirty) {
            RebuildList();
            _lastEngineVersion = currentVersion;
            _isDirty = false;
        }

        if (_state.selectedMaterial != currentSelection) {
            _state.selectedMaterial = currentSelection;
        }

        if (_previewApi) {
            _state.atlasHandle = _previewApi->GetAtlasHandle();

            for (auto& node : _state.filteredNodes) {
                if (!node.hasPreview) {
                    if (_previewApi->GetPreviewUVs(PreviewResourceType::Material, node.id, node.uv0, node.uv1)) {
                        node.hasPreview = true;
                    }
                }
            }
        }
    }

    void MaterialHierarchyViewModel::Dispatch(const MaterialHierarchyIntent& intent) {
        std::visit([this](auto&& arg) {
            using T = std::decay_t<decltype(arg)>;

            if constexpr (std::is_same_v<T, MaterialSelectIntent>) {
                if (_materialApi) {
                    _materialApi->SetSelectedMaterial(arg.materialId);
                    _materialApi->ApplyMaterialToPreviewObjects(arg.materialId);
                }
            }
            else if constexpr (std::is_same_v<T, MaterialSetSearchQueryIntent>) {
                if (_state.searchQuery != arg.query) {
                    _state.searchQuery = arg.query;
                    _isDirty = true;
                }
            }
            else if constexpr (std::is_same_v<T, MaterialSetThumbnailSizeIntent>) {
                _state.thumbnailSize = std::clamp(arg.thumbnailSize, 56.0f, 160.0f);
            }
            else if constexpr (std::is_same_v<T, MaterialSetViewModeIntent>) {
                _state.viewMode = arg.mode;
            }
            else if constexpr (std::is_same_v<T, MaterialSetSortModeIntent>) {
                if (_state.sortMode != arg.mode) {
                    _state.sortMode = arg.mode;
                    _isDirty = true;
                }
            }
            else if constexpr (std::is_same_v<T, MaterialCreateIntent>) {
                if (_materialApi) {
                    const std::string uniqueName = MakeUniqueMaterialName(arg.name.empty() ? "NewMaterial" : arg.name);
                    _materialApi->CreateMaterial(uniqueName, Material{});
                    _isDirty = true;
                }
            }
            else if constexpr (std::is_same_v<T, MaterialDuplicateIntent>) {
                if (_materialApi && arg.sourceMaterialId != INVALID_MATERIAL_ID) {
                    Material copyData{};
                    if (_materialApi->GetMaterialData(arg.sourceMaterialId, copyData)) {
                        const std::string srcName = _materialApi->GetMaterialName(arg.sourceMaterialId);
                        const std::string uniqueName = MakeUniqueMaterialName(srcName + "_Copy");
                        _materialApi->CreateMaterial(uniqueName, copyData);
                        _isDirty = true;
                    }
                }
            }
            else if constexpr (std::is_same_v<T, MaterialRefreshIntent>) {
                _isDirty = true;
            }
        }, intent);
    }

    void MaterialHierarchyViewModel::RebuildList() {
        if (!_materialApi) return;

        _state.filteredNodes.clear();
        const auto allMaterials = _materialApi->GetAllMaterials();
        _state.totalMaterialCount = static_cast<uint32_t>(allMaterials.size());

        const std::string searchLower = ToLowerStr(_state.searchQuery);
        _state.filteredNodes.reserve(allMaterials.size());

        for (const auto& mat : allMaterials) {
            if (!searchLower.empty()) {
                const std::string nameLower = ToLowerStr(mat.name);
                const std::string pathLower = ToLowerStr(mat.path);
                if (nameLower.find(searchLower) == std::string::npos &&
                    pathLower.find(searchLower) == std::string::npos) {
                    continue;
                }
            }

            MaterialNode node;
            node.id = mat.id;
            node.name = mat.name;
            node.path = mat.path;

            if (_previewApi) {
                if (_previewApi->GetPreviewUVs(PreviewResourceType::Material, mat.id, node.uv0, node.uv1)) {
                    node.hasPreview = true;
                } else {
                    node.hasPreview = false;
                    _previewApi->RequestPreview(PreviewResourceType::Material, mat.id);
                }
            }

            _state.filteredNodes.push_back(std::move(node));
        }

        std::sort(_state.filteredNodes.begin(), _state.filteredNodes.end(), [this](const MaterialNode& a, const MaterialNode& b) {
            switch (_state.sortMode) {
                case MaterialSortMode::NameAsc: {
                    const std::string la = ToLowerStr(a.name);
                    const std::string lb = ToLowerStr(b.name);
                    return (la != lb) ? (la < lb) : (a.id < b.id);
                }
                case MaterialSortMode::NameDesc: {
                    const std::string la = ToLowerStr(a.name);
                    const std::string lb = ToLowerStr(b.name);
                    return (la != lb) ? (la > lb) : (a.id > b.id);
                }
                case MaterialSortMode::IdAsc:
                    return a.id < b.id;
                case MaterialSortMode::IdDesc:
                    return a.id > b.id;
                default:
                    return a.id < b.id;
            }
        });
    }

    std::string MaterialHierarchyViewModel::MakeUniqueMaterialName(const std::string& baseName) const {
        if (!_materialApi) return baseName;

        std::unordered_set<std::string> existing;
        const auto all = _materialApi->GetAllMaterials();
        for (const auto& m : all) {
            existing.insert(m.name);
            existing.insert(m.path);
        }

        if (!existing.contains(baseName)) return baseName;

        for (int suffix = 1; suffix < 10000; ++suffix) {
            const std::string candidate = baseName + "_" + std::to_string(suffix);
            if (!existing.contains(candidate)) {
                return candidate;
            }
        }
        return baseName + "_New";
    }
}
