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

#include "GlfwWindow.h"
#include <algorithm>
#include <print>

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#ifdef _WIN32
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>
#undef IsMaximized
#undef IsMinimized
#elif defined(__linux__)
#define GLFW_EXPOSE_NATIVE_X11
#include <GLFW/glfw3native.h>
#undef None
#undef Bool
#undef Status
#undef Success
#undef Always
#endif

#include <vulkan/vulkan.h>

namespace Syn {

    static void GLFWErrorCallback(int error, const char* description) {
        std::println(stderr, "GLFW Error ({}): {}", error, description);
    }

    GlfwWindow::GlfwWindow(const WindowConfig& config) {
        Init(config);
    }

    GlfwWindow::~GlfwWindow() {
        Shutdown();
    }

    void GlfwWindow::Init(const WindowConfig& config)
    {
        _data.config = config;

        glfwSetErrorCallback(GLFWErrorCallback);

        SYN_ASSERT(glfwInit(), "Failed to initialize GLFW!");

        GLFWmonitor* primaryMonitor = glfwGetPrimaryMonitor();
        const GLFWvidmode* videoMode = glfwGetVideoMode(primaryMonitor);
        const int32_t width = static_cast<int32_t>(videoMode->width * 0.9f);
        const int32_t height = static_cast<int32_t>(videoMode->height * 0.9f);

        glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
        glfwWindowHint(GLFW_RESIZABLE, config.resizable ? GLFW_TRUE : GLFW_FALSE);
        if (WindowChrome::RequiresBorderlessHint()) {
            glfwWindowHint(GLFW_DECORATED, GLFW_FALSE);
        }

        _window = glfwCreateWindow(
            width,
            height,
            config.title.c_str(),
            nullptr,
            nullptr
        );

        SYN_ASSERT(_window, "Failed to create GLFW window!");

        glfwSetWindowUserPointer(_window, this);

        glfwSetWindowCloseCallback(_window, [](GLFWwindow* window) {
            auto* self = static_cast<GlfwWindow*>(glfwGetWindowUserPointer(window));
            if (self->_data.callbacks.OnClose) {
                self->_data.callbacks.OnClose();
            }
            });

        glfwSetKeyCallback(_window, [](GLFWwindow* window, int key, int scancode, int action, int mods) {
            auto* self = static_cast<GlfwWindow*>(glfwGetWindowUserPointer(window));
            if (self->_data.callbacks.OnKey) {
                self->_data.callbacks.OnKey(key, scancode, action, mods);
            }
            });

        glfwSetCursorPosCallback(_window, [](GLFWwindow* window, double xPos, double yPos) {
            auto* self = static_cast<GlfwWindow*>(glfwGetWindowUserPointer(window));
            if (self->_chrome && self->_chrome->OnMouseMove(xPos, yPos)) {
                return;
            }
            if (self->_data.callbacks.OnMouseMove) {
                self->_data.callbacks.OnMouseMove((float)xPos, (float)yPos);
            }
            });

        glfwSetMouseButtonCallback(_window, [](GLFWwindow* window, int button, int action, int mods) {
            auto* self = static_cast<GlfwWindow*>(glfwGetWindowUserPointer(window));
            if (self->_chrome && button == GLFW_MOUSE_BUTTON_LEFT) {
                double xPos = 0.0;
                double yPos = 0.0;
                glfwGetCursorPos(window, &xPos, &yPos);
                if (self->_chrome->OnPrimaryMouseButton(action == GLFW_PRESS, xPos, yPos)) {
                    return;
                }
            }
            if (self->_data.callbacks.OnMouseButton) {
                self->_data.callbacks.OnMouseButton(button, action, mods);
            }
            });

        glfwSetCursorEnterCallback(_window, [](GLFWwindow* window, int entered) {
            auto* self = static_cast<GlfwWindow*>(glfwGetWindowUserPointer(window));
            if (self->_chrome) {
                self->_chrome->OnCursorEnter(entered == GLFW_TRUE);
            }
            });

        glfwSetWindowFocusCallback(_window, [](GLFWwindow* window, int focused) {
            auto* self = static_cast<GlfwWindow*>(glfwGetWindowUserPointer(window));
            if (self->_chrome) {
                self->_chrome->OnFocusChanged(focused == GLFW_TRUE);
            }
            });

        glfwSetScrollCallback(_window, [](GLFWwindow* window, double xOffset, double yOffset) {
            auto* self = static_cast<GlfwWindow*>(glfwGetWindowUserPointer(window));
            if (self->_data.callbacks.OnScroll) {
                self->_data.callbacks.OnScroll((float)xOffset, (float)yOffset);
            }
            });

        glfwSetFramebufferSizeCallback(_window, [](GLFWwindow* window, int fbWidth, int fbHeight) {
            auto* self = static_cast<GlfwWindow*>(glfwGetWindowUserPointer(window));
            self->_data.config.width = static_cast<uint32_t>(std::max(0, fbWidth));
            self->_data.config.height = static_cast<uint32_t>(std::max(0, fbHeight));

            if (self->_data.callbacks.OnResize) {
                self->_data.callbacks.OnResize(self->_data.config.width, self->_data.config.height);
            }
            });

        glfwSetCharCallback(_window, [](GLFWwindow* window, unsigned int codepoint) {
            auto* self = static_cast<GlfwWindow*>(glfwGetWindowUserPointer(window));
            if (self->_data.callbacks.OnChar) {
                self->_data.callbacks.OnChar(codepoint);
            }
            });

        WindowChromeHost chromeHost{
            .isTitlebarHit       = [this](int x, int y) { return IsTitlebarHit(x, y); },
            .isMaximized         = [this]() { return IsMaximized(); },
            .isResizable         = [this]() { return _data.config.resizable; },
            .getWindowSize       = [this]() -> std::pair<int, int> {
                int w = 0;
                int h = 0;
                if (_window) glfwGetWindowSize(_window, &w, &h);
                return { w, h };
            },
            .toggleMaximize      = [this]() { ToggleMaximize(); },
            .onResizeEdgeChanged = [this](WindowResizeEdge edge) { ApplyResizeCursor(edge); }
        };

        _chrome = WindowChrome::Create(GetNativeWindowHandle(), std::move(chromeHost));

        const int32_t windowLeft = videoMode->width / 2 - width / 2;
        const int32_t windowTop = videoMode->height / 2 - height / 2;
        glfwSetWindowPos(_window, windowLeft, windowTop);

        int fbWidth = 0;
        int fbHeight = 0;
        glfwGetFramebufferSize(_window, &fbWidth, &fbHeight);
        _data.config.width = static_cast<uint32_t>(std::max(0, fbWidth));
        _data.config.height = static_cast<uint32_t>(std::max(0, fbHeight));
    }

    NativeWindowHandle GlfwWindow::GetNativeWindowHandle() const {
        NativeWindowHandle handle{};
        if (!_window) return handle;

#ifdef _WIN32
        handle.platform = NativeWindowPlatform::Win32;
        handle.win32.hwnd = static_cast<void*>(glfwGetWin32Window(_window));
#elif defined(__linux__)
        if (glfwGetPlatform() == GLFW_PLATFORM_X11) {
            handle.platform = NativeWindowPlatform::X11;
            handle.x11.display = static_cast<void*>(glfwGetX11Display());
            handle.x11.window = static_cast<uint64_t>(glfwGetX11Window(_window));
        }
#endif
        return handle;
    }

    void GlfwWindow::ApplyResizeCursor(WindowResizeEdge edge) {
        if (!_window) return;

        GLFWcursor* cursor = nullptr;
        switch (edge) {
            case WindowResizeEdge::Top:
            case WindowResizeEdge::Bottom:
                if (!_cursorResizeNS) _cursorResizeNS = glfwCreateStandardCursor(GLFW_RESIZE_NS_CURSOR);
                cursor = _cursorResizeNS;
                break;
            case WindowResizeEdge::Left:
            case WindowResizeEdge::Right:
                if (!_cursorResizeEW) _cursorResizeEW = glfwCreateStandardCursor(GLFW_RESIZE_EW_CURSOR);
                cursor = _cursorResizeEW;
                break;
            case WindowResizeEdge::TopLeft:
            case WindowResizeEdge::BottomRight:
                if (!_cursorResizeNWSE) _cursorResizeNWSE = glfwCreateStandardCursor(GLFW_RESIZE_NWSE_CURSOR);
                cursor = _cursorResizeNWSE;
                break;
            case WindowResizeEdge::TopRight:
            case WindowResizeEdge::BottomLeft:
                if (!_cursorResizeNESW) _cursorResizeNESW = glfwCreateStandardCursor(GLFW_RESIZE_NESW_CURSOR);
                cursor = _cursorResizeNESW;
                break;
            case WindowResizeEdge::None:
            default:
                cursor = nullptr;
                break;
        }
        glfwSetCursor(_window, cursor);
    }

    uint32_t GlfwWindow::GetWidth() const {
        return GetSize().first;
    }

    uint32_t GlfwWindow::GetHeight() const {
        return GetSize().second;
    }

    std::pair<uint32_t, uint32_t> GlfwWindow::GetSize() const {
        if (!_window) return { _data.config.width, _data.config.height };

        int fbWidth = 0;
        int fbHeight = 0;
        glfwGetFramebufferSize(_window, &fbWidth, &fbHeight);
        return {
            static_cast<uint32_t>(std::max(0, fbWidth)),
            static_cast<uint32_t>(std::max(0, fbHeight))
        };
    }

    void GlfwWindow::Shutdown() {
        _chrome.reset();

        if (_cursorResizeNS) { glfwDestroyCursor(_cursorResizeNS); _cursorResizeNS = nullptr; }
        if (_cursorResizeEW) { glfwDestroyCursor(_cursorResizeEW); _cursorResizeEW = nullptr; }
        if (_cursorResizeNWSE) { glfwDestroyCursor(_cursorResizeNWSE); _cursorResizeNWSE = nullptr; }
        if (_cursorResizeNESW) { glfwDestroyCursor(_cursorResizeNESW); _cursorResizeNESW = nullptr; }

        if (_window) {
            glfwDestroyWindow(_window);
            _window = nullptr;
        }
        glfwTerminate();
    }

    void GlfwWindow::Update() {
        glfwPollEvents();
    }

    bool GlfwWindow::ShouldClose() const {
        return glfwWindowShouldClose(_window);
    }

    std::vector<const char*> GlfwWindow::GetRequiredExtensions() const {
        uint32_t glfwExtensionCount = 0;
        const char** glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);
        SYN_ASSERT(
            glfwExtensions && glfwExtensionCount > 0,
            "GLFW failed to find required Vulkan surface extensions! Ensure Vulkan loader is built with WSI support (xcb/xlib/wayland)."
        );
        std::vector<const char*> extensions(glfwExtensions, glfwExtensions + glfwExtensionCount);
        return extensions;
    }

    void GlfwWindow::CreateSurface(VkInstance instance, VkSurfaceKHR* surface) {
        SYN_VK_ASSERT_MSG(
            glfwCreateWindowSurface(instance, _window, nullptr, surface),
            "Failed to create Vulkan Window Surface!"
        );
    }

    void GlfwWindow::SetCallbacks(const WindowCallbacks& callbacks) {
        _data.callbacks = callbacks;
    }

    void GlfwWindow::SetIcon(uint32_t width, uint32_t height, const uint8_t* pixels) {
        if (!_window || !pixels) return;

        GLFWimage image;
        image.width = static_cast<int>(width);
        image.height = static_cast<int>(height);
        image.pixels = const_cast<unsigned char*>(pixels);

        glfwSetWindowIcon(_window, 1, &image);
    }

    void GlfwWindow::Minimize() {
        if (_window) {
            glfwIconifyWindow(_window);
        }
    }

    void GlfwWindow::ToggleMaximize() {
        if (!_window) return;
        if (IsMaximized()) {
            glfwRestoreWindow(_window);
        } else {
            glfwMaximizeWindow(_window);
        }
    }

    bool GlfwWindow::IsMaximized() const {
        return _window && glfwGetWindowAttrib(_window, GLFW_MAXIMIZED) == GLFW_TRUE;
    }

    void GlfwWindow::RequestClose() {
        if (_window) {
            glfwSetWindowShouldClose(_window, GLFW_TRUE);
        }
    }

    void GlfwWindow::SetTitlebarHitTestCallback(std::function<bool(int, int)> callback) {
        _titlebarHitTestCallback = std::move(callback);
    }

    WindowResizeEdge GlfwWindow::GetHoveredResizeEdge() const {
        return _chrome ? _chrome->GetHoveredResizeEdge() : WindowResizeEdge::None;
    }

    bool GlfwWindow::IsTitlebarHit(int clientX, int clientY) const {
        return _titlebarHitTestCallback ? _titlebarHitTestCallback(clientX, clientY) : false;
    }
}
