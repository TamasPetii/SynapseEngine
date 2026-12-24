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
#include <vulkan/vulkan.h>
#include <vector>
#include <memory>
#include "GuiTextureManager.h"
#include "EditorCore/Api/IFileDialogApi.h"
#include "Editor/Core/Windows/Window.h"
#include "Editor/Widgets/Layout/Titlebar.h"
#include "Editor/Workspace/IGuiWindow.h"
#include "Editor/Workspace/IWorkspace.h"
#include <unordered_map>

struct GLFWwindow;

namespace Syn {
    class GuiManager {
    public:
        ~GuiManager();

        void Init(GLFWwindow* window, VkInstance instance, VkPhysicalDevice physicalDevice, VkDevice device, VkQueue graphicsQueue, uint32_t graphicsQueueFamily, uint32_t imageCount, VkFormat colorFormat);
        void Shutdown();

        void BeginFrame();
        void UpdateAndDraw();
        void EndFrame();
        void Render(VkCommandBuffer commandBuffer);

        void OnKey(int key, int scancode, int action, int mods);
        void OnMouseButton(int button, int action, int mods);
        void OnMouseMove(float x, float y);
        void OnScroll(float xOffset, float yOffset);
        void OnChar(unsigned int codepoint);

        bool WantsCaptureKeyboard() const;
        bool WantsCaptureMouse() const;


        GuiTextureManager* GetTextureManager() const { return _textureManager.get(); }
        IFileDialogApi* GetFileDialog() const { return _fileDialog.get(); }

        void SetWindow(Window* window);
        void SetLogoTexture(ImTextureID logoTexture) { _logoTexture = logoTexture; }

        void SetWorkspace(EditorWorkspace workspace) { _currentWorkspace = workspace; }
        EditorWorkspace GetWorkspace() const { return _currentWorkspace; }

        template<typename TWindow, typename... Args>
        void SetMainMenuWindow(Args&&... args) {
            _mainMenuWindow = std::make_unique<TWindow>(std::forward<Args>(args)...);
        }

        template<typename TWindow, typename... Args>
        void AddGlobalWindow(Args&&... args) {
            _globalWindows.push_back(std::make_unique<TWindow>(std::forward<Args>(args)...));
        }

        void AddWorkspace(EditorWorkspace type, std::unique_ptr<IWorkspace> workspace) {
            workspace->Initialize();
            _workspaces[type] = std::move(workspace);
        }

    private:
        void SetStyle();
        void SwitchWorkspace(EditorWorkspace workspace);
        void SetupSecondaryViewportWorkaround();
        void RenderSecondaryViewport(ImGuiViewport* viewport);
        void SwapSecondaryViewport(ImGuiViewport* viewport);
        void DestroySecondaryViewport(ImGuiViewport* viewport);

    private:
        struct SecondaryViewportSyncState {
            bool needRebuild = false;
            bool skipPresent = false;
        };

        VkFormat _colorFormat = VK_FORMAT_UNDEFINED;
        GLFWwindow* _windowHandle = nullptr;
        Window* _editorWindow = nullptr;
        ImTextureID _logoTexture = 0;
        VkInstance _instance = VK_NULL_HANDLE;
        VkPhysicalDevice _physicalDevice = VK_NULL_HANDLE;
        VkDevice _device = VK_NULL_HANDLE;
        VkQueue _graphicsQueue = VK_NULL_HANDLE;
        uint32_t _graphicsQueueFamily = 0;
        uint32_t _imageCount = 0;
        VkDescriptorPool _imguiPool = VK_NULL_HANDLE;
        PFN_vkCmdBeginRendering _vkCmdBeginRendering = nullptr;
        PFN_vkCmdEndRendering _vkCmdEndRendering = nullptr;
        void (*_defaultDestroyWindow)(ImGuiViewport*) = nullptr;
        std::unordered_map<ImGuiID, SecondaryViewportSyncState> _secondaryViewportStates;

        std::unique_ptr<GuiTextureManager> _textureManager;
        std::unique_ptr<IFileDialogApi> _fileDialog;
        Syn::UI::TitlebarHitTestState _titlebarHitTest;

        EditorWorkspace _currentWorkspace = EditorWorkspace::Scene;
        std::unique_ptr<IGuiWindow> _mainMenuWindow;
        std::vector<std::unique_ptr<IGuiWindow>> _globalWindows;
        std::unordered_map<EditorWorkspace, std::unique_ptr<IWorkspace>> _workspaces;
    };
}