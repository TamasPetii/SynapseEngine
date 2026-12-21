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

#include "ModelViewportViewModel.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <cmath>

namespace Syn {

    ModelViewportViewModel::ModelViewportViewModel(IRenderApi* renderApi, ISelectionApi* selectionApi, ITransformApi* transformApi, ISettingsApi* settingsApi, IModelApi* modelApi)
        : _renderApi(renderApi), _selectionApi(selectionApi), _transformApi(transformApi), _settingsApi(settingsApi), _modelApi(modelApi) {}

    const ModelViewportState& ModelViewportViewModel::GetState() const {
        return _state;
    }

    void ModelViewportViewModel::SyncWithEngine() {
        if (!_renderApi) return;

        if (_settingsApi) {
            SceneSettings settings = _settingsApi->GetSceneSettings();
            _state.enableDebugVisibility = settings.debug.enableDebugVisibility;
            _state.debugVisibilityMode = static_cast<uint32_t>(settings.debug.debugVisibilityMode);
            _state.renderResolution = settings.lighting.renderResolution;
            _state.viewportDisplayMode = settings.lighting.viewportDisplayMode;
            _state.pipelineType = settings.lighting.pipelineType;
            UpdateRenderResolution();
        }

        _state.textureId = _renderApi->GetViewportTexture(_state.currentGroup, _state.currentTarget, _state.currentView);
        _state.cameraView = _renderApi->GetEditorCameraView();
        _state.cameraProj = _renderApi->GetEditorCameraProjection();

        if (_modelApi) {
            const auto [mId, nIdx] = _modelApi->GetSelected();
            _state.activeModelId = mId;
            _state.activeNodeIndex = nIdx;
        }

        _state.activeEntity = _selectionApi ? _selectionApi->GetSelectedEntity() : NULL_ENTITY;
        if (_state.activeEntity != NULL_ENTITY && _transformApi) {
            _state.entityWorldTransform = _transformApi->GetEntityWorldMatrix(_state.activeEntity);
        } else if (_modelApi) {
            _state.entityWorldTransform = _modelApi->GetPreviewEntityWorldMatrix();
        } else {
            _state.entityWorldTransform = glm::mat4(1.0f);
        }

        _state.isEditingNodeTransform = false;
        _state.hasGizmoTarget = false;
        _state.activeNodeLocalPivot = glm::vec3(0.0f);

        // In Mesh mode, place the 3D Gizmo at the selected node's centered pivot in world space
        if (_state.selectionMode == ModelSelectionMode::Mesh &&
            _modelApi && _state.activeModelId != INVALID_MODEL_ID && _state.activeNodeIndex >= 0)
        {
            ModelNodeTransformData nodeXf{};
            if (_modelApi->GetNodeTransform(_state.activeModelId, _state.activeNodeIndex, nodeXf)) {
                _state.isEditingNodeTransform = true;
                _state.hasGizmoTarget = true;
                _state.activeNodeLocalPivot = nodeXf.localPivot;
                _state.activeGizmoTransform = _state.entityWorldTransform * nodeXf.pivotedGlobalMatrix;
            }
        }

        if (!_state.hasGizmoTarget && _state.activeEntity != NULL_ENTITY) {
            _state.hasGizmoTarget = true;
            _state.activeGizmoTransform = _state.entityWorldTransform;
        }
    }

    void ModelViewportViewModel::Dispatch(const ModelViewportIntent& intent) {
        std::visit([this](auto&& arg) {
            using T = std::decay_t<decltype(arg)>;
            if constexpr (std::is_same_v<T, ResizeModelViewportIntent>)            HandleResize(arg);
            else if constexpr (std::is_same_v<T, ChangeModelTargetIntent>)         HandleChangeTarget(arg);
            else if constexpr (std::is_same_v<T, ChangeModelGizmoOperationIntent>) _state.gizmoOperation = arg.op;
            else if constexpr (std::is_same_v<T, ChangeModelGizmoModeIntent>)      _state.gizmoMode = arg.mode;
            else if constexpr (std::is_same_v<T, ToggleModelSnapIntent>)           _state.useSnap = arg.useSnap;
            else if constexpr (std::is_same_v<T, ApplyModelGizmoTransformIntent>)  HandleGizmoTransform(arg);
            else if constexpr (std::is_same_v<T, PickMeshIntent>)                  HandlePickMesh(arg);
            else if constexpr (std::is_same_v<T, ChangeModelSelectionModeIntent>) {
                _state.selectionMode = arg.mode;
                if (arg.mode == ModelSelectionMode::Entity) {
                    if (_selectionApi) _selectionApi->SetSelectedMeshIndex(UINT32_MAX);
                } else if (_modelApi) {
                    const auto [mId, nIdx] = _modelApi->GetSelected();
                    _modelApi->SetSelected(mId, nIdx);
                }
            }
            else if constexpr (std::is_same_v<T, ToggleModelDebugVisibilityIntent>)     HandleToggleDebugVisibility(arg);
            else if constexpr (std::is_same_v<T, ChangeModelDebugVisibilityModeIntent>) HandleChangeDebugVisibilityMode(arg);
            else if constexpr (std::is_same_v<T, ChangeModelViewportDisplayModeIntent>) HandleChangeViewportDisplayMode(arg);
            else if constexpr (std::is_same_v<T, ChangeModelSnapTranslateIntent>) _state.snapTranslate = arg.snap;
            else if constexpr (std::is_same_v<T, ChangeModelSnapRotateIntent>)    _state.snapAngle = arg.angle;
            else if constexpr (std::is_same_v<T, ChangeModelSnapScaleIntent>)     _state.snapScale = arg.scale;
        }, intent);
    }

    void ModelViewportViewModel::HandlePickMesh(const PickMeshIntent& intent) {
        if (!_renderApi) return;

        const auto [entityId, gpuMeshIndex] = _renderApi->ReadEntityAndMeshIdAtUV(intent.u, intent.v);

        if (entityId != NULL_ENTITY) {
            if (_selectionApi) {
                _selectionApi->SetSelectedEntity(entityId);
            }

            if (_state.selectionMode == ModelSelectionMode::Entity) {
                if (_selectionApi) _selectionApi->SetSelectedMeshIndex(UINT32_MAX);
                return;
            }

            if (_modelApi) {
                const auto [currentModel, currentNode] = _modelApi->GetSelected();
                if (currentModel != INVALID_MODEL_ID) {
                    const int32_t descriptorIndex = _modelApi->ResolveDescriptorIndexFromGpuMesh(currentModel, gpuMeshIndex);
                    _modelApi->SetSelected(currentModel, descriptorIndex);
                }
            }
        } else {
            if (_selectionApi) {
                _selectionApi->SetSelectedMeshIndex(UINT32_MAX);
                if (_state.selectionMode == ModelSelectionMode::Entity) {
                    _selectionApi->SetSelectedEntity(NULL_ENTITY);
                }
            }
            if (_modelApi) {
                const auto [currentModel, currentNode] = _modelApi->GetSelected();
                if (currentModel != INVALID_MODEL_ID && currentNode != INVALID_NODE_INDEX) {
                    _modelApi->SetSelected(currentModel, INVALID_NODE_INDEX);
                }
            }
        }
    }

    void ModelViewportViewModel::UpdateRenderResolution() {
        if (!_renderApi || _state.width == 0 || _state.height == 0) {
            return;
        }

        auto [targetW, targetH] = ResolveRenderResolution(_state.renderResolution, _state.width, _state.height);
        if (targetW > 0 && targetH > 0 && (_state.renderWidth != targetW || _state.renderHeight != targetH)) {
            _state.renderWidth = targetW;
            _state.renderHeight = targetH;
            _renderApi->ResizeRenderTargets(_state.renderWidth, _state.renderHeight);
        }
    }

    void ModelViewportViewModel::HandleResize(const ResizeModelViewportIntent& intent) {
        if (intent.width > 0 && intent.height > 0 &&
            (_state.width != intent.width || _state.height != intent.height))
        {
            _state.width = intent.width;
            _state.height = intent.height;
            UpdateRenderResolution();
        }
    }

    void ModelViewportViewModel::HandleChangeTarget(const ChangeModelTargetIntent& intent) {
        _state.currentGroup = intent.currentGroup;
        _state.currentTarget = intent.targetName;
        _state.currentView = intent.viewName;
    }

    void ModelViewportViewModel::HandleGizmoTransform(const ApplyModelGizmoTransformIntent& intent) {
        if (_state.isEditingNodeTransform && _modelApi &&
            _state.activeModelId != INVALID_MODEL_ID && _state.activeNodeIndex >= 0)
        {
            const float entityDet = glm::determinant(glm::mat3(_state.entityWorldTransform));
            const glm::mat4 newPivotedGlobal = (std::abs(entityDet) > 1e-8f)
                ? (glm::inverse(_state.entityWorldTransform) * intent.newWorldMatrix)
                : intent.newWorldMatrix;

            const glm::mat4 newNodeGlobal = newPivotedGlobal * glm::translate(glm::mat4(1.0f), -_state.activeNodeLocalPivot);
            _modelApi->SetNodeGlobalTransform(_state.activeModelId, _state.activeNodeIndex, newNodeGlobal);
            _state.activeGizmoTransform = intent.newWorldMatrix;
            return;
        }

        if (_state.activeEntity == NULL_ENTITY || !_transformApi)
            return;

        glm::vec3 translation, rotation, scale;
        ImGuizmo::DecomposeMatrixToComponents(
            glm::value_ptr(intent.newWorldMatrix),
            glm::value_ptr(translation),
            glm::value_ptr(rotation),
            glm::value_ptr(scale)
        );

        _transformApi->SetEntityPosition(_state.activeEntity, translation);
        _transformApi->SetEntityRotation(_state.activeEntity, rotation);
        _transformApi->SetEntityScale(_state.activeEntity, scale);
    }

    void ModelViewportViewModel::HandleToggleDebugVisibility(const ToggleModelDebugVisibilityIntent& intent) {
        _state.enableDebugVisibility = intent.enabled;
        if (_settingsApi) {
            SceneSettings settings = _settingsApi->GetSceneSettings();
            settings.debug.enableDebugVisibility = intent.enabled;
            _settingsApi->SetSceneSettings(settings);
        }
    }

    void ModelViewportViewModel::HandleChangeDebugVisibilityMode(const ChangeModelDebugVisibilityModeIntent& intent) {
        _state.debugVisibilityMode = intent.mode;
        if (_settingsApi) {
            SceneSettings settings = _settingsApi->GetSceneSettings();
            settings.debug.debugVisibilityMode = static_cast<DebugVisibilityMode>(intent.mode);
            _settingsApi->SetSceneSettings(settings);
        }
    }

    void ModelViewportViewModel::HandleChangeViewportDisplayMode(const ChangeModelViewportDisplayModeIntent& intent) {
        _state.viewportDisplayMode = intent.mode;
        if (_settingsApi) {
            SceneSettings settings = _settingsApi->GetSceneSettings();
            settings.lighting.viewportDisplayMode = intent.mode;
            _settingsApi->SetSceneSettings(settings);
        }
    }

}
