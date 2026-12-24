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

#include "GuiManager.h"
#include <vulkan/vulkan.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_vulkan.h>
#include <ImGuizmo.h>
#include <print>
#include <filesystem>
#include "GuiTextureManager.h"
#include "Engine/ServiceLocator.h"
#include "Engine/FrameContext.h"
#include "Editor/FileDialog/ImGuiFileDialogImpl.h"
#include "Editor/Localization/Generated/Keys.h"
#include "Editor/Localization/LanguageManager.h"
#include "Editor/Widgets/Style/EditorTheme.h"
#include "Editor/Widgets/Layout/Titlebar.h"
#include <algorithm>
#include <array>

namespace Syn {
    GuiManager::~GuiManager() {
        Shutdown();
    }

    void GuiManager::Init(GLFWwindow* window, VkInstance instance, VkPhysicalDevice physicalDevice, VkDevice device, VkQueue graphicsQueue, uint32_t graphicsQueueFamily, uint32_t imageCount, VkFormat colorFormat) {
        _device = device;
        _windowHandle = window;
        _colorFormat = colorFormat;

		_textureManager = std::make_unique<GuiTextureManager>();
        _fileDialog = std::make_unique<ImGuiFileDialogImpl>();

        static const std::string iniFilePath = (std::filesystem::path(SYN_PROJECT_ROOT) / "imgui.ini").lexically_normal().string();

        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
        io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;
        io.IniFilename = iniFilePath.c_str();

        ImGui_ImplGlfw_InitForVulkan(window, false);

        VkDescriptorPoolSize poolSizes[] =
        {
            { VK_DESCRIPTOR_TYPE_SAMPLER, 1000 },
            { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1000 },
            { VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 1000 },
            { VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1000 },
            { VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER, 1000 },
            { VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER, 1000 },
            { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1000 },
            { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1000 },
            { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, 1000 },
            { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC, 1000 },
            { VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, 1000 }
        };

        VkDescriptorPoolCreateInfo poolInfo = { .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO };
        poolInfo.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
        poolInfo.maxSets = 1000 * IM_ARRAYSIZE(poolSizes);
        poolInfo.poolSizeCount = (uint32_t)IM_ARRAYSIZE(poolSizes);
        poolInfo.pPoolSizes = poolSizes;
        vkCreateDescriptorPool(device, &poolInfo, nullptr, &_imguiPool);

        ImGui_ImplVulkan_InitInfo init_info = {};
        init_info.Instance = instance;
        init_info.PhysicalDevice = physicalDevice;
        init_info.Device = device;
        init_info.Queue = graphicsQueue;
        init_info.QueueFamily = graphicsQueueFamily;
        init_info.DescriptorPool = _imguiPool;
        init_info.MinImageCount = imageCount;
        init_info.ImageCount = imageCount;
        init_info.UseDynamicRendering = true;
        init_info.PipelineInfoMain.MSAASamples = VK_SAMPLE_COUNT_1_BIT;
        init_info.PipelineInfoMain.PipelineRenderingCreateInfo = { .sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO };
        init_info.PipelineInfoMain.PipelineRenderingCreateInfo.colorAttachmentCount = 1;
        init_info.PipelineInfoMain.PipelineRenderingCreateInfo.pColorAttachmentFormats = &_colorFormat;

        init_info.PipelineInfoForViewports.MSAASamples = VK_SAMPLE_COUNT_1_BIT;
        init_info.PipelineInfoForViewports.PipelineRenderingCreateInfo = { .sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO };
        init_info.PipelineInfoForViewports.PipelineRenderingCreateInfo.colorAttachmentCount = 1;
        init_info.PipelineInfoForViewports.PipelineRenderingCreateInfo.pColorAttachmentFormats = &_colorFormat;

        ImGui_ImplVulkan_LoadFunctions(VK_API_VERSION_1_4, [](const char* function_name, void* user_data) {
            return vkGetInstanceProcAddr(reinterpret_cast<VkInstance>(user_data), function_name);
            }, instance);

        ImGui_ImplVulkan_Init(&init_info);

        const auto localizationDir = (std::filesystem::path(SYN_PROJECT_ROOT) / "Editor" / "Localization" / "Languages").lexically_normal();
        LanguageManager::Instance().Initialize(localizationDir);

        SetStyle();
    }

    void GuiManager::Shutdown() {
        if (_editorWindow) {
            _editorWindow->SetTitlebarHitTestCallback(nullptr);
            _editorWindow = nullptr;
        }

        if (_device != VK_NULL_HANDLE) {
            vkDeviceWaitIdle(_device);
        }

        _fileDialog.reset();
        _textureManager.reset();

        ImGui_ImplVulkan_Shutdown();

        if (_imguiPool != VK_NULL_HANDLE) {
            vkDestroyDescriptorPool(_device, _imguiPool, nullptr);
            _imguiPool = VK_NULL_HANDLE;
        }

        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();

        _device = VK_NULL_HANDLE;
    }

    void GuiManager::BeginFrame() {
        
        if (auto frameCtx = ServiceLocator::Get<FrameContext>())
            _textureManager->SetCurrentFrame(frameCtx->currentFrameIndex);

        ImGui_ImplVulkan_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
        ImGuizmo::BeginFrame();
    }

    void GuiManager::SetWindow(Window* window) {
        _editorWindow = window;
        if (_editorWindow) {
            _editorWindow->SetTitlebarHitTestCallback([this](int clientX, int clientY) {
                return _titlebarHitTest.IsDragArea(clientX, clientY);
            });
        }
    }

    void GuiManager::SwitchWorkspace(EditorWorkspace workspace) {
        if (_currentWorkspace == workspace) return;

        if (_workspaces.contains(_currentWorkspace)) _workspaces[_currentWorkspace]->OnDeactivate();
        _currentWorkspace = workspace;
        if (_workspaces.contains(_currentWorkspace)) _workspaces[_currentWorkspace]->OnActivate();
    }

    void GuiManager::UpdateAndDraw() {
        ImGuiViewport* viewport = ImGui::GetMainViewport();

        for (auto& window : _globalWindows) {
            window->UpdateAndDraw();
        }

        static constexpr std::array<EditorWorkspace, 7> workspaceOrder{{
            EditorWorkspace::Scene,
            EditorWorkspace::Animation,
            EditorWorkspace::Model,
            EditorWorkspace::Material,
            EditorWorkspace::Texture,
            EditorWorkspace::Audio,
            EditorWorkspace::Video,
        }};

        const std::array<UI::TitlebarWorkspaceItem, 7> workspaceItems{{
            { keys.titlebar.scene,     UI::Icon::Globe,       _currentWorkspace == EditorWorkspace::Scene     },
            { keys.titlebar.animation, UI::Icon::Running,     _currentWorkspace == EditorWorkspace::Animation },
            { keys.titlebar.model,     UI::Icon::DrawPolygon, _currentWorkspace == EditorWorkspace::Model     },
            { keys.titlebar.material,  UI::Icon::Magic,       _currentWorkspace == EditorWorkspace::Material  },
            { keys.titlebar.texture,   UI::Icon::Image,       _currentWorkspace == EditorWorkspace::Texture   },
            { keys.titlebar.audio,     UI::Icon::Audio,       _currentWorkspace == EditorWorkspace::Audio     },
            { keys.titlebar.video,     UI::Icon::Video,       _currentWorkspace == EditorWorkspace::Video     },
        }};

        const float titlebarHeight = UI::Titlebar({
            .height            = 44.0f,
            .brandPrimary      = "SYNAPSE",
            .logoTexture       = _logoTexture,
            .isMaximized       = _editorWindow ? _editorWindow->IsMaximized() : false,
            .workspaces        = workspaceItems,
            .onDrawMenus       = [this] { if (_mainMenuWindow) _mainMenuWindow->UpdateAndDraw(); },
            .onSelectWorkspace = [this](size_t index) { SwitchWorkspace(workspaceOrder[index]); },
            .onMinimize        = [this] { if (_editorWindow) _editorWindow->Minimize(); },
            .onToggleMaximize  = [this] { if (_editorWindow) _editorWindow->ToggleMaximize(); },
            .onClose           = [this] { if (_editorWindow) _editorWindow->RequestClose(); },
        }, _titlebarHitTest);

        if (_fileDialog) {
            _fileDialog->Draw();
        }

        ImGui::SetNextWindowPos(ImVec2(viewport->Pos.x, viewport->Pos.y + titlebarHeight));
        ImGui::SetNextWindowSize(ImVec2(viewport->Size.x, std::max(1.0f, viewport->Size.y - titlebarHeight)));
        ImGui::SetNextWindowViewport(viewport->ID);

        ImGuiWindowFlags hostWindowFlags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                                           ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
                                           ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus |
                                           ImGuiWindowFlags_NoBackground;

        std::string hostWindowName = "";
        ImGuiID subDockspaceId = 0;

        switch (_currentWorkspace) {
            case EditorWorkspace::Scene:    hostWindowName = "HostWindow_Scene";    subDockspaceId = ImGui::GetID("DockSpace_Scene"); break;
            case EditorWorkspace::Texture:  hostWindowName = "HostWindow_Texture";  subDockspaceId = ImGui::GetID("DockSpace_Texture"); break;
            case EditorWorkspace::Material: hostWindowName = "HostWindow_Material"; subDockspaceId = ImGui::GetID("DockSpace_Material"); break;
            case EditorWorkspace::Model:    hostWindowName = "HostWindow_Model";    subDockspaceId = ImGui::GetID("DockSpace_Model"); break;
            case EditorWorkspace::Animation:hostWindowName = "HostWindow_Animation"; subDockspaceId = ImGui::GetID("DockSpace_Animation"); break;
            case EditorWorkspace::Audio:    hostWindowName = "HostWindow_Audio";    subDockspaceId = ImGui::GetID("DockSpace_Audio"); break;
            case EditorWorkspace::Video:    hostWindowName = "HostWindow_Video";    subDockspaceId = ImGui::GetID("DockSpace_Video"); break;
            default:                        hostWindowName = "HostWindow_Default";  subDockspaceId = ImGui::GetID("DockSpace_Default"); break;
        }

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));

        if (ImGui::Begin(hostWindowName.c_str(), nullptr, hostWindowFlags)) {

            ImGui::DockSpace(subDockspaceId, ImVec2(0, 0), ImGuiDockNodeFlags_None);

            if (_workspaces.contains(_currentWorkspace)) {
                _workspaces[_currentWorkspace]->UpdateAndDraw();
            }
        }

        ImGui::End();
        ImGui::PopStyleVar();

        if (_editorWindow) {
            switch (_editorWindow->GetHoveredResizeEdge()) {
                case WindowResizeEdge::Top:
                case WindowResizeEdge::Bottom:
                    ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeNS);
                    break;
                case WindowResizeEdge::Left:
                case WindowResizeEdge::Right:
                    ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
                    break;
                case WindowResizeEdge::TopLeft:
                case WindowResizeEdge::BottomRight:
                    ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeNWSE);
                    break;
                case WindowResizeEdge::TopRight:
                case WindowResizeEdge::BottomLeft:
                    ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeNESW);
                    break;
                case WindowResizeEdge::None:
                default:
                    break;
            }
        }
    }

    void GuiManager::EndFrame() {
        ImGui::Render();

        ImGuiIO& io = ImGui::GetIO();
        if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable) {
            ImGui::UpdatePlatformWindows();
            ImGui::RenderPlatformWindowsDefault();
        }
    }

    void GuiManager::Render(VkCommandBuffer commandBuffer) {
        ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), commandBuffer);
    }

    void GuiManager::OnKey(int key, int scancode, int action, int mods) {
        ImGui_ImplGlfw_KeyCallback(_windowHandle, key, scancode, action, mods);
    }

    void GuiManager::OnMouseButton(int button, int action, int mods) {
        ImGui_ImplGlfw_MouseButtonCallback(_windowHandle, button, action, mods);
    }

    void GuiManager::OnMouseMove(float x, float y) {
        ImGui_ImplGlfw_CursorPosCallback(_windowHandle, x, y);
    }

    void GuiManager::OnScroll(float xOffset, float yOffset) {
        ImGui_ImplGlfw_ScrollCallback(_windowHandle, xOffset, yOffset);
    }

    void GuiManager::OnChar(unsigned int codepoint) {
        ImGui_ImplGlfw_CharCallback(_windowHandle, codepoint);
    }

    bool GuiManager::WantsCaptureKeyboard() const {
        return ImGui::GetCurrentContext() ? ImGui::GetIO().WantCaptureKeyboard : false;
    }

    bool GuiManager::WantsCaptureMouse() const {
        return ImGui::GetCurrentContext() ? ImGui::GetIO().WantCaptureMouse : false;
    }

    void GuiManager::SetStyle() {
        Syn::UI::ApplyImGuiTheme();
    }
}