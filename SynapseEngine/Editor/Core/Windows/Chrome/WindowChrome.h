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
#include "Editor/Core/Windows/Window.h"
#include <cstdint>
#include <functional>
#include <memory>
#include <utility>

namespace Syn {

    enum class NativeWindowPlatform {
        Unknown,
        Win32,
        X11,
        Wayland,
        Cocoa
    };

    struct NativeWindowHandle {
        NativeWindowPlatform platform = NativeWindowPlatform::Unknown;

        struct {
            void* hwnd = nullptr;
        } win32;

        struct {
            void* display = nullptr;
            uint64_t window = 0;
        } x11;
    };

    struct WindowChromeHost {
        std::function<bool(int clientX, int clientY)> isTitlebarHit;
        std::function<bool()> isMaximized;
        std::function<bool()> isResizable;
        std::function<std::pair<int, int>()> getWindowSize;
        std::function<void()> toggleMaximize;
        std::function<void(WindowResizeEdge)> onResizeEdgeChanged;
    };

    class WindowChrome {
    public:
        virtual ~WindowChrome() = default;

        virtual bool OnMouseMove(double xPos, double yPos) { return false; }
        virtual bool OnPrimaryMouseButton(bool pressed, double xPos, double yPos) { return false; }
        virtual void OnCursorEnter(bool entered) {}
        virtual void OnFocusChanged(bool focused) {}
        virtual WindowResizeEdge GetHoveredResizeEdge() const { return WindowResizeEdge::None; }

        static bool RequiresBorderlessHint();
        static WindowResizeEdge HitTestResizeEdge(double xPos, double yPos, int width, int height, int borderThickness = 6);
        static std::unique_ptr<WindowChrome> Create(const NativeWindowHandle& nativeHandle, WindowChromeHost host);
    };
}
