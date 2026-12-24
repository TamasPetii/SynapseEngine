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

#include "ViewportViewModel.h"
#include <cmath>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

namespace Syn
{
    ViewportViewModel::ViewportViewModel(ViewportApis apis, ImGuizmo::MODE defaultGizmoMode)
        : _apis(apis)
    {
        _state.gizmoMode = defaultGizmoMode;
        if (!_apis.settingsApi) _state.viewportDisplayMode = ViewportDisplayMode::FillViewport;
    }

    const ViewportState& ViewportViewModel::GetState() const {
        return _state;
    }

    void ViewportViewModel::SyncWithEngine() {
        if (!_apis.renderApi) return;

        if (_apis.settingsApi) {
            const SceneSettings settings = _apis.settingsApi->GetSceneSettings();
            _state.enableDebugVisibility = settings.debug.enableDebugVisibility;
            _state.debugVisibilityMode = static_cast<uint32_t>(settings.debug.debugVisibilityMode);
            _state.renderResolution = settings.lighting.renderResolution;
            _state.viewportDisplayMode = settings.lighting.viewportDisplayMode;
            _state.pipelineType = settings.lighting.pipelineType;
        }

        UpdateRenderResolution();
        _state.textureId = _apis.renderApi->GetViewportTexture(_state.currentGroup, _state.currentTarget, _state.currentView);

        if (!_apis.selectionApi && !_apis.transformApi && !_apis.modelApi && !_apis.animationApi) return;

        _state.cameraView = _apis.renderApi->GetEditorCameraView();
        _state.cameraProj = _apis.renderApi->GetEditorCameraProjection();

        if (_apis.modelApi) {
            const auto [mId, nIdx] = _apis.modelApi->GetSelected();
            _state.activeModelId = mId;
            _state.activeNodeIndex = nIdx;
        }

        if (_apis.animationApi) {
            _state.activeAnimationId = _apis.animationApi->GetSelected();
        }

        _state.activeEntity = _apis.selectionApi ? _apis.selectionApi->GetSelectedEntity() : NULL_ENTITY;
        _state.hasParent = false;
        _state.parentWorldTransform = glm::mat4(1.0f);

        if (_state.activeEntity != NULL_ENTITY && _apis.transformApi) {
            _state.entityWorldTransform = _apis.transformApi->GetEntityWorldMatrix(_state.activeEntity);

            if (_apis.hierarchyApi) {
                const EntityID parentId = _apis.hierarchyApi->GetParent(_state.activeEntity);
                if (parentId != NULL_ENTITY) {
                    _state.hasParent = true;
                    _state.parentWorldTransform = _apis.transformApi->GetEntityWorldMatrix(parentId);
                }
            }
        } else if (_apis.modelApi) {
            _state.entityWorldTransform = _apis.modelApi->GetPreviewEntityWorldMatrix();
        } else {
            _state.entityWorldTransform = glm::mat4(1.0f);
        }

        _state.isEditingNodeTransform = false;
        _state.hasGizmoTarget = false;
        _state.activeNodeLocalPivot = glm::vec3(0.0f);

        if (_apis.modelApi && _state.selectionMode == ViewportSelectionMode::Mesh &&
            _state.activeModelId != INVALID_MODEL_ID && _state.activeNodeIndex >= 0)
        {
            ModelNodeTransformData nodeXf{};
            if (_apis.modelApi->GetNodeTransform(_state.activeModelId, _state.activeNodeIndex, nodeXf)) {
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

    void ViewportViewModel::Dispatch(const ViewportIntent& intent) {
        std::visit([this](auto&& arg) {
            using T = std::decay_t<decltype(arg)>;
            if constexpr (std::is_same_v<T, ResizeViewportIntent>)                  HandleResize(arg);
            else if constexpr (std::is_same_v<T, ChangeTargetIntent>)               HandleChangeTarget(arg);
            else if constexpr (std::is_same_v<T, ChangeGizmoOperationIntent>)       _state.gizmoOperation = arg.op;
            else if constexpr (std::is_same_v<T, ChangeGizmoModeIntent>)            _state.gizmoMode = arg.mode;
            else if constexpr (std::is_same_v<T, ToggleSnapIntent>)                 _state.useSnap = arg.useSnap;
            else if constexpr (std::is_same_v<T, ApplyGizmoTransformIntent>)        HandleGizmoTransform(arg);
            else if constexpr (std::is_same_v<T, PickViewportIntent>)               HandlePick(arg);
            else if constexpr (std::is_same_v<T, ChangeSelectionModeIntent>)        HandleSelectionMode(arg);
            else if constexpr (std::is_same_v<T, ToggleDebugVisibilityIntent>)      HandleToggleDebugVisibility(arg);
            else if constexpr (std::is_same_v<T, ChangeDebugVisibilityModeIntent>)  HandleChangeDebugVisibilityMode(arg);
            else if constexpr (std::is_same_v<T, ChangeViewportDisplayModeIntent>)  HandleChangeViewportDisplayMode(arg);
            else if constexpr (std::is_same_v<T, ChangeSnapTranslateIntent>)        _state.snapTranslate = arg.snap;
            else if constexpr (std::is_same_v<T, ChangeSnapRotateIntent>)           _state.snapAngle = arg.angle;
            else if constexpr (std::is_same_v<T, ChangeSnapScaleIntent>)            _state.snapScale = arg.scale;
            else if constexpr (std::is_same_v<T, PlaySimulationIntent>) {
                _state.simState = SimulationState::Playing;
            } else if constexpr (std::is_same_v<T, PauseSimulationIntent>) {
                if (_state.simState == SimulationState::Playing) _state.simState = SimulationState::Paused;
                else if (_state.simState == SimulationState::Paused) _state.simState = SimulationState::Playing;
            } else if constexpr (std::is_same_v<T, StopSimulationIntent>) {
                _state.simState = SimulationState::Stopped;
            }
        }, intent);
    }

    void ViewportViewModel::HandlePick(const PickViewportIntent& intent) {
        if (!_apis.renderApi) return;

        if (_apis.modelApi) {
            const auto [entityId, gpuMeshIndex] = _apis.renderApi->ReadEntityAndMeshIdAtUV(intent.u, intent.v);
            if (entityId != NULL_ENTITY) {
                if (_apis.selectionApi) _apis.selectionApi->SetSelectedEntity(entityId);

                if (_state.selectionMode == ViewportSelectionMode::Entity) {
                    if (_apis.selectionApi) _apis.selectionApi->SetSelectedMeshIndex(UINT32_MAX);
                    return;
                }

                const auto [currentModel, currentNode] = _apis.modelApi->GetSelected();
                if (currentModel != INVALID_MODEL_ID) {
                    const int32_t descriptorIndex = _apis.modelApi->ResolveDescriptorIndexFromGpuMesh(currentModel, gpuMeshIndex);
                    _apis.modelApi->SetSelected(currentModel, descriptorIndex);
                }
            } else {
                if (_apis.selectionApi) {
                    _apis.selectionApi->SetSelectedMeshIndex(UINT32_MAX);
                    if (_state.selectionMode == ViewportSelectionMode::Entity) _apis.selectionApi->SetSelectedEntity(NULL_ENTITY);
                }

                const auto [currentModel, currentNode] = _apis.modelApi->GetSelected();
                if (currentModel != INVALID_MODEL_ID && currentNode != INVALID_NODE_INDEX) {
                    _apis.modelApi->SetSelected(currentModel, INVALID_NODE_INDEX);
                }
            }
            return;
        }

        if (_apis.animationApi) {
            const auto [entityId, meshIndex] = _apis.renderApi->ReadEntityAndMeshIdAtUV(intent.u, intent.v);
            if (entityId != NULL_ENTITY && _apis.selectionApi) _apis.selectionApi->SetSelectedEntity(entityId);
            return;
        }

        if (_apis.selectionApi) {
            const EntityID clickedEntity = _apis.renderApi->ReadEntityIdAtPixel(intent.pixelX, intent.pixelY);
            _apis.selectionApi->SetSelectedEntity(clickedEntity);
        }
    }

    void ViewportViewModel::UpdateRenderResolution() {
        if (!_apis.renderApi || _state.width == 0 || _state.height == 0) return;

        const auto [targetW, targetH] = ResolveRenderResolution(_state.renderResolution, _state.width, _state.height);
        if (targetW == 0 || targetH == 0) return;

        const auto [engineW, engineH] = _apis.renderApi->GetRenderTargetSize();
        if (engineW != targetW || engineH != targetH) {
            _state.renderWidth = engineW;
            _state.renderHeight = engineH;
            _apis.renderApi->ResizeRenderTargets(targetW, targetH);
        } else {
            _state.renderWidth = targetW;
            _state.renderHeight = targetH;
        }
    }

    void ViewportViewModel::HandleResize(const ResizeViewportIntent& intent) {
        if (intent.width == 0 || intent.height == 0) return;

        _state.width = intent.width;
        _state.height = intent.height;
        UpdateRenderResolution();
    }

    void ViewportViewModel::HandleChangeTarget(const ChangeTargetIntent& intent) {
        _state.currentGroup = intent.currentGroup;
        _state.currentTarget = intent.targetName;
        _state.currentView = intent.viewName;
    }

    void ViewportViewModel::HandleSelectionMode(const ChangeSelectionModeIntent& intent) {
        _state.selectionMode = intent.mode;
        if (intent.mode == ViewportSelectionMode::Entity) {
            if (_apis.selectionApi) _apis.selectionApi->SetSelectedMeshIndex(UINT32_MAX);
        } else if (_apis.modelApi) {
            const auto [mId, nIdx] = _apis.modelApi->GetSelected();
            _apis.modelApi->SetSelected(mId, nIdx);
        }
    }

    void ViewportViewModel::HandleGizmoTransform(const ApplyGizmoTransformIntent& intent) {
        if (_state.isEditingNodeTransform && _apis.modelApi &&
            _state.activeModelId != INVALID_MODEL_ID && _state.activeNodeIndex >= 0)
        {
            const float entityDet = glm::determinant(glm::mat3(_state.entityWorldTransform));
            const glm::mat4 newPivotedGlobal = (std::abs(entityDet) > 1e-8f)
                ? (glm::inverse(_state.entityWorldTransform) * intent.newWorldMatrix)
                : intent.newWorldMatrix;

            const glm::mat4 newNodeGlobal = newPivotedGlobal * glm::translate(glm::mat4(1.0f), -_state.activeNodeLocalPivot);
            _apis.modelApi->SetNodeGlobalTransform(_state.activeModelId, _state.activeNodeIndex, newNodeGlobal);
            _state.activeGizmoTransform = intent.newWorldMatrix;
            return;
        }

        if (_state.activeEntity == NULL_ENTITY || !_apis.transformApi) return;

        glm::mat4 localTransform = intent.newWorldMatrix;
        if (_state.hasParent) localTransform = glm::inverse(_state.parentWorldTransform) * intent.newWorldMatrix;

        glm::vec3 translation{};
        glm::vec3 rotation{};
        glm::vec3 scale{};
        ImGuizmo::DecomposeMatrixToComponents(glm::value_ptr(localTransform), glm::value_ptr(translation), glm::value_ptr(rotation), glm::value_ptr(scale));

        _apis.transformApi->SetEntityPosition(_state.activeEntity, translation);
        _apis.transformApi->SetEntityRotation(_state.activeEntity, rotation);
        _apis.transformApi->SetEntityScale(_state.activeEntity, scale);
    }

    void ViewportViewModel::HandleToggleDebugVisibility(const ToggleDebugVisibilityIntent& intent) {
        _state.enableDebugVisibility = intent.enabled;
        if (_apis.settingsApi) {
            SceneSettings settings = _apis.settingsApi->GetSceneSettings();
            settings.debug.enableDebugVisibility = intent.enabled;
            _apis.settingsApi->SetSceneSettings(settings);
        }
    }

    void ViewportViewModel::HandleChangeDebugVisibilityMode(const ChangeDebugVisibilityModeIntent& intent) {
        _state.debugVisibilityMode = intent.mode;
        if (_apis.settingsApi) {
            SceneSettings settings = _apis.settingsApi->GetSceneSettings();
            settings.debug.debugVisibilityMode = static_cast<DebugVisibilityMode>(intent.mode);
            _apis.settingsApi->SetSceneSettings(settings);
        }
    }

    void ViewportViewModel::HandleChangeViewportDisplayMode(const ChangeViewportDisplayModeIntent& intent) {
        _state.viewportDisplayMode = intent.mode;
        if (_apis.settingsApi) {
            SceneSettings settings = _apis.settingsApi->GetSceneSettings();
            settings.lighting.viewportDisplayMode = intent.mode;
            _apis.settingsApi->SetSceneSettings(settings);
        }
    }
}
