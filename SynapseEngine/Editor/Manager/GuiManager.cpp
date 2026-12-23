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
#include "Editor/Localization/LanguageManager.h"
#include "Editor/Style/EditorTheme.h"
#include "Editor/Widgets/SurfaceWidgets.h"
#include "Editor/Widgets/TitlebarWidget.h"
#include "EditorIcons.h"
#include <algorithm>

namespace Syn {
    namespace {
        GuiManager* s_activeGuiManager = nullptr;
    }

    GuiManager::~GuiManager() {
        Shutdown();
    }

    void GuiManager::Init(GLFWwindow* window, VkInstance instance, VkPhysicalDevice physicalDevice, VkDevice device, VkQueue graphicsQueue, uint32_t graphicsQueueFamily, uint32_t imageCount, VkFormat colorFormat) {
        _instance = instance;
        _physicalDevice = physicalDevice;
        _device = device;
        _graphicsQueue = graphicsQueue;
        _graphicsQueueFamily = graphicsQueueFamily;
        _imageCount = imageCount;
        _windowHandle = window;
        _colorFormat = colorFormat;
        s_activeGuiManager = this;

        _vkCmdBeginRendering = reinterpret_cast<PFN_vkCmdBeginRendering>(vkGetDeviceProcAddr(device, "vkCmdBeginRendering"));
        if (!_vkCmdBeginRendering) {
            _vkCmdBeginRendering = reinterpret_cast<PFN_vkCmdBeginRendering>(vkGetDeviceProcAddr(device, "vkCmdBeginRenderingKHR"));
        }
        _vkCmdEndRendering = reinterpret_cast<PFN_vkCmdEndRendering>(vkGetDeviceProcAddr(device, "vkCmdEndRendering"));
        if (!_vkCmdEndRendering) {
            _vkCmdEndRendering = reinterpret_cast<PFN_vkCmdEndRendering>(vkGetDeviceProcAddr(device, "vkCmdEndRenderingKHR"));
        }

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

        if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable) {
            SetupSecondaryViewportWorkaround();
        }

        const auto localizationDir = (std::filesystem::path(SYN_PROJECT_ROOT) / "Editor" / "Localization" / "Languages").lexically_normal();
        LanguageManager::Instance().Initialize(localizationDir);

        SetStyle();
    }

    void GuiManager::SetupSecondaryViewportWorkaround() {
        // ImGui v1.93.1 removed initial UNDEFINED -> PRESENT_SRC_KHR swapchain transitions on secondary
        // viewport creation (#9496) but still hardcodes oldLayout = PRESENT_SRC_KHR in the dynamic rendering
        // path of ImGui_ImplVulkan_RenderWindow. Overriding RenderWindow/SwapBuffers uses oldLayout = UNDEFINED
        // (valid with loadOp = CLEAR) for full Vulkan validation compliance on overflowing popups/tooltips.
        if (!_vkCmdBeginRendering || !_vkCmdEndRendering) return;

        ImGuiPlatformIO& platformIO = ImGui::GetPlatformIO();
        _defaultDestroyWindow = platformIO.Renderer_DestroyWindow;

        platformIO.Renderer_DestroyWindow = [](ImGuiViewport* viewport) {
            if (s_activeGuiManager) {
                s_activeGuiManager->DestroySecondaryViewport(viewport);
            }
        };
        platformIO.Renderer_RenderWindow = [](ImGuiViewport* viewport, void*) {
            if (s_activeGuiManager) {
                s_activeGuiManager->RenderSecondaryViewport(viewport);
            }
        };
        platformIO.Renderer_SwapBuffers = [](ImGuiViewport* viewport, void*) {
            if (s_activeGuiManager) {
                s_activeGuiManager->SwapSecondaryViewport(viewport);
            }
        };
    }

    void GuiManager::DestroySecondaryViewport(ImGuiViewport* viewport) {
        if (viewport) {
            _secondaryViewportStates.erase(viewport->ID);
        }
        if (_defaultDestroyWindow) {
            _defaultDestroyWindow(viewport);
        }
    }

    void GuiManager::RenderSecondaryViewport(ImGuiViewport* viewport) {
        if (!viewport) return;

        ImGui_ImplVulkanH_Window* wd = ImGui_ImplVulkanH_GetWindowDataFromViewport(viewport);
        if (!wd) return;

        auto& sync = _secondaryViewportStates[viewport->ID];
        sync.skipPresent = false;

        if (sync.needRebuild) {
            ImGui_ImplVulkanH_CreateOrResizeWindow(
                _instance, _physicalDevice, _device, wd, _graphicsQueueFamily, nullptr,
                static_cast<int>(viewport->Size.x), static_cast<int>(viewport->Size.y),
                _imageCount, 0);
            sync.needRebuild = false;
        }

        if (wd->Swapchain == VK_NULL_HANDLE || wd->Frames.Size == 0 || wd->FrameSemaphores.Size == 0) {
            sync.skipPresent = true;
            return;
        }

        ImGui_ImplVulkanH_FrameSemaphores* fsd = &wd->FrameSemaphores[wd->SemaphoreIndex];
        VkResult err = vkAcquireNextImageKHR(_device, wd->Swapchain, UINT64_MAX, fsd->ImageAcquiredSemaphore, VK_NULL_HANDLE, &wd->FrameIndex);
        if (err == VK_ERROR_OUT_OF_DATE_KHR) {
            sync.needRebuild = true;
            sync.skipPresent = true;
            return;
        }
        if (err == VK_SUBOPTIMAL_KHR) {
            sync.needRebuild = true;
        } else if (err != VK_SUCCESS) {
            sync.skipPresent = true;
            return;
        }

        ImGui_ImplVulkanH_Frame* fd = &wd->Frames[wd->FrameIndex];
        for (;;) {
            err = vkWaitForFences(_device, 1, &fd->Fence, VK_TRUE, 100);
            if (err == VK_SUCCESS) break;
            if (err == VK_TIMEOUT) continue;
            sync.skipPresent = true;
            return;
        }

        vkResetCommandPool(_device, fd->CommandPool, 0);

        VkCommandBufferBeginInfo beginInfo{};
        beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        vkBeginCommandBuffer(fd->CommandBuffer, &beginInfo);

        wd->ClearValue.color.float32[0] = 0.0f;
        wd->ClearValue.color.float32[1] = 0.0f;
        wd->ClearValue.color.float32[2] = 0.0f;
        wd->ClearValue.color.float32[3] = 1.0f;

        // Transition swapchain image from UNDEFINED -> COLOR_ATTACHMENT_OPTIMAL (safe with LOAD_OP_CLEAR)
        VkImageMemoryBarrier toColorBarrier{};
        toColorBarrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        toColorBarrier.srcAccessMask = 0;
        toColorBarrier.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
        toColorBarrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        toColorBarrier.newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        toColorBarrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        toColorBarrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        toColorBarrier.image = fd->Backbuffer;
        toColorBarrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        toColorBarrier.subresourceRange.levelCount = 1;
        toColorBarrier.subresourceRange.layerCount = 1;
        vkCmdPipelineBarrier(
            fd->CommandBuffer,
            VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
            VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
            0, 0, nullptr, 0, nullptr, 1, &toColorBarrier);

        VkRenderingAttachmentInfo attachmentInfo{};
        attachmentInfo.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
        attachmentInfo.imageView = fd->BackbufferView;
        attachmentInfo.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        attachmentInfo.resolveMode = VK_RESOLVE_MODE_NONE;
        attachmentInfo.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        attachmentInfo.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        attachmentInfo.clearValue = wd->ClearValue;

        VkRenderingInfo renderingInfo{};
        renderingInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
        renderingInfo.renderArea.extent.width = static_cast<uint32_t>(wd->Width);
        renderingInfo.renderArea.extent.height = static_cast<uint32_t>(wd->Height);
        renderingInfo.layerCount = 1;
        renderingInfo.colorAttachmentCount = 1;
        renderingInfo.pColorAttachments = &attachmentInfo;

        _vkCmdBeginRendering(fd->CommandBuffer, &renderingInfo);
        ImGui_ImplVulkan_RenderDrawData(viewport->DrawData, fd->CommandBuffer);
        _vkCmdEndRendering(fd->CommandBuffer);

        VkImageMemoryBarrier toPresentBarrier{};
        toPresentBarrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        toPresentBarrier.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
        toPresentBarrier.dstAccessMask = 0;
        toPresentBarrier.oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        toPresentBarrier.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        toPresentBarrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        toPresentBarrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        toPresentBarrier.image = fd->Backbuffer;
        toPresentBarrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        toPresentBarrier.subresourceRange.levelCount = 1;
        toPresentBarrier.subresourceRange.layerCount = 1;
        vkCmdPipelineBarrier(
            fd->CommandBuffer,
            VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
            VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,
            0, 0, nullptr, 0, nullptr, 1, &toPresentBarrier);

        vkEndCommandBuffer(fd->CommandBuffer);
        vkResetFences(_device, 1, &fd->Fence);

        VkPipelineStageFlags waitStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        VkSubmitInfo submitInfo{};
        submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        submitInfo.waitSemaphoreCount = 1;
        submitInfo.pWaitSemaphores = &fsd->ImageAcquiredSemaphore;
        submitInfo.pWaitDstStageMask = &waitStage;
        submitInfo.commandBufferCount = 1;
        submitInfo.pCommandBuffers = &fd->CommandBuffer;
        submitInfo.signalSemaphoreCount = 1;
        submitInfo.pSignalSemaphores = &fsd->RenderCompleteSemaphore;
        vkQueueSubmit(_graphicsQueue, 1, &submitInfo, fd->Fence);
    }

    void GuiManager::SwapSecondaryViewport(ImGuiViewport* viewport) {
        if (!viewport) return;

        ImGui_ImplVulkanH_Window* wd = ImGui_ImplVulkanH_GetWindowDataFromViewport(viewport);
        if (!wd || wd->Swapchain == VK_NULL_HANDLE) return;

        auto& sync = _secondaryViewportStates[viewport->ID];
        if (sync.skipPresent) {
            sync.skipPresent = false;
            return;
        }

        uint32_t presentIndex = wd->FrameIndex;
        ImGui_ImplVulkanH_FrameSemaphores* fsd = &wd->FrameSemaphores[wd->SemaphoreIndex];

        VkPresentInfoKHR presentInfo{};
        presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
        presentInfo.waitSemaphoreCount = 1;
        presentInfo.pWaitSemaphores = &fsd->RenderCompleteSemaphore;
        presentInfo.swapchainCount = 1;
        presentInfo.pSwapchains = &wd->Swapchain;
        presentInfo.pImageIndices = &presentIndex;

        VkResult err = vkQueuePresentKHR(_graphicsQueue, &presentInfo);
        if (err == VK_ERROR_OUT_OF_DATE_KHR || err == VK_SUBOPTIMAL_KHR) {
            sync.needRebuild = true;
            if (err == VK_ERROR_OUT_OF_DATE_KHR) return;
        }

        wd->SemaphoreIndex = (wd->SemaphoreIndex + 1) % wd->SemaphoreCount;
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
        _secondaryViewportStates.clear();

        if (_imguiPool != VK_NULL_HANDLE) {
            vkDestroyDescriptorPool(_device, _imguiPool, nullptr);
            _imguiPool = VK_NULL_HANDLE;
        }

        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();

        if (s_activeGuiManager == this) {
            s_activeGuiManager = nullptr;
        }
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

    void GuiManager::UpdateAndDraw() {
        ImGuiViewport* viewport = ImGui::GetMainViewport();

        for (auto& window : _globalWindows) {
            window->UpdateAndDraw();
        }

        const char* labels[] = {
            SYN_WS_SCENE,
            SYN_WS_ANIMATION,
            SYN_WS_MODEL,
            SYN_WS_MATERIAL,
            SYN_WS_TEXTURE,
            SYN_WS_AUDIO,
            SYN_WS_VIDEO
        };
        const EditorWorkspace workspaces[] = {
            EditorWorkspace::Scene,
            EditorWorkspace::Animation,
            EditorWorkspace::Model,
            EditorWorkspace::Material,
            EditorWorkspace::Texture,
            EditorWorkspace::Audio,
            EditorWorkspace::Video
        };

        Syn::UI::TitlebarDesc titlebarDesc;
        titlebarDesc.height = 44.0f;
        titlebarDesc.brandPrimary = "SYNAPSE";
        titlebarDesc.brandSecondary = nullptr;
        titlebarDesc.logoTexture = _logoTexture;
        titlebarDesc.isMaximized = _editorWindow ? _editorWindow->IsMaximized() : false;

        titlebarDesc.onDrawMenus = [this]() {
            if (_mainMenuWindow) {
                _mainMenuWindow->UpdateAndDraw();
            }
        };

        constexpr int kWorkspaceCount = static_cast<int>(std::size(workspaces));
        titlebarDesc.workspaces.reserve(kWorkspaceCount);
        for (int i = 0; i < kWorkspaceCount; ++i) {
            const EditorWorkspace ws = workspaces[i];
            titlebarDesc.workspaces.push_back(Syn::UI::TitlebarWorkspaceItem{
                .label = labels[i],
                .selected = (_currentWorkspace == ws),
                .onSelect = [this, ws]() {
                    if (_currentWorkspace != ws) {
                        if (_workspaces.contains(_currentWorkspace)) {
                            _workspaces[_currentWorkspace]->OnDeactivate();
                        }

                        _currentWorkspace = ws;

                        if (_workspaces.contains(_currentWorkspace)) {
                            _workspaces[_currentWorkspace]->OnActivate();
                        }
                    }
                }
            });
        }

        titlebarDesc.onMinimize = [this]() {
            if (_editorWindow) _editorWindow->Minimize();
        };
        titlebarDesc.onToggleMaximize = [this]() {
            if (_editorWindow) _editorWindow->ToggleMaximize();
        };
        titlebarDesc.onClose = [this]() {
            if (_editorWindow) _editorWindow->RequestClose();
        };

        const float titlebarHeight = Syn::UI::DrawTitlebar(titlebarDesc, _titlebarHitTest);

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