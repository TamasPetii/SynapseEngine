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
#include <windowsx.h>
#include <dwmapi.h>
#pragma comment(lib, "Dwmapi.lib")
#undef IsMaximized
#undef IsMinimized
#endif

#include <vulkan/vulkan.h>

namespace Syn {

    static void GLFWErrorCallback(int error, const char* description) {
        std::println(stderr, "GLFW Error ({}): {}", error, description);
    }

#ifdef _WIN32
    namespace {
        constexpr const wchar_t* kPropWindowPtr   = L"SynGlfwWindowPtr";
        constexpr const wchar_t* kPropOrigWndProc = L"SynOrigWndProc";

        LRESULT CALLBACK CustomTitlebarWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
            auto* origProc = reinterpret_cast<WNDPROC>(GetPropW(hwnd, kPropOrigWndProc));
            auto* self = reinterpret_cast<GlfwWindow*>(GetPropW(hwnd, kPropWindowPtr));

            if (msg == WM_NCCALCSIZE && wParam == TRUE) {
                if (IsZoomed(hwnd)) {
                    auto* params = reinterpret_cast<NCCALCSIZE_PARAMS*>(lParam);
                    const int frameX = GetSystemMetrics(SM_CXSIZEFRAME) + GetSystemMetrics(SM_CXPADDEDBORDER);
                    const int frameY = GetSystemMetrics(SM_CYSIZEFRAME) + GetSystemMetrics(SM_CXPADDEDBORDER);
                    params->rgrc[0].left   += frameX;
                    params->rgrc[0].right  -= frameX;
                    params->rgrc[0].top    += frameY;
                    params->rgrc[0].bottom -= frameY;
                }
                return 0;
            }

            if (msg == WM_NCHITTEST && self) {
                POINT pt{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
                ScreenToClient(hwnd, &pt);

                RECT rc{};
                GetClientRect(hwnd, &rc);

                if (!IsZoomed(hwnd)) {
                    constexpr int kBorder = 6;
                    const bool left   = pt.x < kBorder;
                    const bool right  = pt.x >= rc.right - kBorder;
                    const bool top    = pt.y < kBorder;
                    const bool bottom = pt.y >= rc.bottom - kBorder;

                    if (top && left)     return HTTOPLEFT;
                    if (top && right)    return HTTOPRIGHT;
                    if (bottom && left)  return HTBOTTOMLEFT;
                    if (bottom && right) return HTBOTTOMRIGHT;
                    if (left)            return HTLEFT;
                    if (right)           return HTRIGHT;
                    if (top)             return HTTOP;
                    if (bottom)          return HTBOTTOM;
                }

                if (self->IsTitlebarHit(pt.x, pt.y)) {
                    return HTCAPTION;
                }

                return HTCLIENT;
            }

            if (msg == WM_NCDESTROY) {
                RemovePropW(hwnd, kPropWindowPtr);
                RemovePropW(hwnd, kPropOrigWndProc);
                if (origProc) {
                    SetWindowLongPtrW(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(origProc));
                }
            }

            return origProc ? CallWindowProcW(origProc, hwnd, msg, wParam, lParam)
                            : DefWindowProcW(hwnd, msg, wParam, lParam);
        }
    }
#endif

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
#ifndef _WIN32
        glfwWindowHint(GLFW_DECORATED, GLFW_FALSE);
#endif

        _window = glfwCreateWindow(
            width,
            height,
            config.title.c_str(),
            nullptr,
            nullptr
        );

        SYN_ASSERT(_window, "Failed to create GLFW window!");

        glfwSetWindowUserPointer(_window, &_data);

        glfwSetWindowCloseCallback(_window, [](GLFWwindow* window) {
            WindowData& data = *(WindowData*)glfwGetWindowUserPointer(window);
            if (data.callbacks.OnClose) {
                data.callbacks.OnClose();
            }
            });

        glfwSetKeyCallback(_window, [](GLFWwindow* window, int key, int scancode, int action, int mods) {
            WindowData& data = *(WindowData*)glfwGetWindowUserPointer(window);
            if (data.callbacks.OnKey) {
                data.callbacks.OnKey(key, scancode, action, mods);
            }
            });

        glfwSetCursorPosCallback(_window, [](GLFWwindow* window, double xPos, double yPos) {
            WindowData& data = *(WindowData*)glfwGetWindowUserPointer(window);
            if (data.callbacks.OnMouseMove) {
                data.callbacks.OnMouseMove((float)xPos, (float)yPos);
            }
            });

        glfwSetMouseButtonCallback(_window, [](GLFWwindow* window, int button, int action, int mods) {
            WindowData& data = *(WindowData*)glfwGetWindowUserPointer(window);
            if (data.callbacks.OnMouseButton) {
                data.callbacks.OnMouseButton(button, action, mods);
            }
            });

        glfwSetScrollCallback(_window, [](GLFWwindow* window, double xOffset, double yOffset) {
            WindowData& data = *(WindowData*)glfwGetWindowUserPointer(window);
            if (data.callbacks.OnScroll) {
                data.callbacks.OnScroll((float)xOffset, (float)yOffset);
            }
            });

        glfwSetFramebufferSizeCallback(_window, [](GLFWwindow* window, int width, int height) {
            WindowData& data = *(WindowData*)glfwGetWindowUserPointer(window);
            data.config.width = static_cast<uint32_t>(std::max(0, width));
            data.config.height = static_cast<uint32_t>(std::max(0, height));

            if (data.callbacks.OnResize) {
                data.callbacks.OnResize(data.config.width, data.config.height);
            }
            });

        glfwSetCharCallback(_window, [](GLFWwindow* window, unsigned int codepoint) {
            WindowData& data = *(WindowData*)glfwGetWindowUserPointer(window);
            if (data.callbacks.OnChar) {
                data.callbacks.OnChar(codepoint);
            }
            });

#ifdef _WIN32
        HWND hwnd = glfwGetWin32Window(_window);

        // Preserve Windows 11 native shadow & subtle rounded corners while removing the native titlebar
        const MARGINS shadowMargins = { 0, 0, 1, 0 };
        DwmExtendFrameIntoClientArea(hwnd, &shadowMargins);

        const BOOL darkMode = TRUE;
        constexpr DWORD kDwmwaUseImmersiveDarkMode = 20;
        DwmSetWindowAttribute(hwnd, kDwmwaUseImmersiveDarkMode, &darkMode, sizeof(darkMode));

        WNDPROC origProc = reinterpret_cast<WNDPROC>(
            SetWindowLongPtrW(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(CustomTitlebarWndProc))
        );
        SetPropW(hwnd, kPropWindowPtr, this);
        SetPropW(hwnd, kPropOrigWndProc, origProc);

        SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
            SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
#endif

        const int32_t windowLeft = videoMode->width / 2 - width / 2;
        const int32_t windowTop = videoMode->height / 2 - height / 2;
        glfwSetWindowPos(_window, windowLeft, windowTop);

        int fbWidth = 0;
        int fbHeight = 0;
        glfwGetFramebufferSize(_window, &fbWidth, &fbHeight);
        _data.config.width = static_cast<uint32_t>(std::max(0, fbWidth));
        _data.config.height = static_cast<uint32_t>(std::max(0, fbHeight));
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

    bool GlfwWindow::IsTitlebarHit(int clientX, int clientY) const {
        return _titlebarHitTestCallback ? _titlebarHitTestCallback(clientX, clientY) : false;
    }
}