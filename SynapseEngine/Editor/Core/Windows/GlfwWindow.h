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
#include "Window.h"
#include "Chrome/WindowChrome.h"
#include "Engine/SynMacro.h"
#include <memory>

struct GLFWwindow;
struct GLFWcursor;

namespace Syn {

    class GlfwWindow : public Window {
    public:
        GlfwWindow(const WindowConfig& config);
        ~GlfwWindow() override;

        void Update() override;
        bool ShouldClose() const override;

        uint32_t GetWidth() const override;
        uint32_t GetHeight() const override;
        std::pair<uint32_t, uint32_t> GetSize() const override;

        std::vector<const char*> GetRequiredExtensions() const override;

        void CreateSurface(VkInstance instance, VkSurfaceKHR* surface) override;
        void SetCallbacks(const WindowCallbacks& callbacks) override;
        void SetIcon(uint32_t width, uint32_t height, const uint8_t* pixels) override;
        void* GetNativePointer() const override { return _window; }

        void Minimize() override;
        void ToggleMaximize() override;
        bool IsMaximized() const override;
        void RequestClose() override;
        void SetTitlebarHitTestCallback(std::function<bool(int, int)> callback) override;
        WindowResizeEdge GetHoveredResizeEdge() const override;

    private:
        void Init(const WindowConfig& config);
        void Shutdown();
        NativeWindowHandle GetNativeWindowHandle() const;
        void ApplyResizeCursor(WindowResizeEdge edge);
        bool IsTitlebarHit(int clientX, int clientY) const;

    private:
        GLFWwindow* _window = nullptr;
        std::unique_ptr<WindowChrome> _chrome;
        std::function<bool(int, int)> _titlebarHitTestCallback;

        GLFWcursor* _cursorResizeNS = nullptr;
        GLFWcursor* _cursorResizeEW = nullptr;
        GLFWcursor* _cursorResizeNWSE = nullptr;
        GLFWcursor* _cursorResizeNESW = nullptr;
    };
}
