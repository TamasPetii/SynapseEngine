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

#include "WindowChrome.h"
#ifdef _WIN32
#include "Win32WindowChrome.h"
#elif defined(__linux__)
#include "X11WindowChrome.h"
#endif

namespace Syn {

    bool WindowChrome::RequiresBorderlessHint() {
#ifdef _WIN32
        return false;
#else
        return true;
#endif
    }

    WindowResizeEdge WindowChrome::HitTestResizeEdge(double xPos, double yPos, int width, int height, int borderThickness) 
    {
        if (width <= 0 || height <= 0 || borderThickness <= 0) {
            return WindowResizeEdge::None;
        }

        const double border = static_cast<double>(borderThickness);
        const bool left   = xPos >= 0.0 && xPos < border;
        const bool right  = xPos <= static_cast<double>(width) && xPos >= static_cast<double>(width) - border;
        const bool top    = yPos >= 0.0 && yPos < border;
        const bool bottom = yPos <= static_cast<double>(height) && yPos >= static_cast<double>(height) - border;

        if (top && left)     return WindowResizeEdge::TopLeft;
        if (top && right)    return WindowResizeEdge::TopRight;
        if (bottom && left)  return WindowResizeEdge::BottomLeft;
        if (bottom && right) return WindowResizeEdge::BottomRight;
        if (left)            return WindowResizeEdge::Left;
        if (right)           return WindowResizeEdge::Right;
        if (top)             return WindowResizeEdge::Top;
        if (bottom)          return WindowResizeEdge::Bottom;
        return WindowResizeEdge::None;
    }

    std::unique_ptr<WindowChrome> WindowChrome::Create(
        const NativeWindowHandle& nativeHandle,
        WindowChromeHost host
    ) {
#ifdef _WIN32
        if (nativeHandle.platform == NativeWindowPlatform::Win32 && nativeHandle.win32.hwnd) {
            return std::make_unique<Win32WindowChrome>(nativeHandle.win32.hwnd, std::move(host));
        }
#elif defined(__linux__)
        if (nativeHandle.platform == NativeWindowPlatform::X11 &&
            nativeHandle.x11.display &&
            nativeHandle.x11.window != 0) {
            return std::make_unique<X11WindowChrome>(nativeHandle.x11.display, nativeHandle.x11.window, std::move(host));
        }
#else
        (void)nativeHandle;
        (void)host;
#endif
        return nullptr;
    }
}
