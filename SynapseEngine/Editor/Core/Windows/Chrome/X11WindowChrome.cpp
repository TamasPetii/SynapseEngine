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

#include "X11WindowChrome.h"

#if defined(__linux__)

#include <X11/Xlib.h>
#include <X11/Xatom.h>
#undef None
#undef Bool
#undef Status
#undef Success
#undef Always

namespace Syn {

    namespace {
        constexpr long kNetWmMoveResizeSizeTopLeft     = 0;
        constexpr long kNetWmMoveResizeSizeTop         = 1;
        constexpr long kNetWmMoveResizeSizeTopRight    = 2;
        constexpr long kNetWmMoveResizeSizeRight       = 3;
        constexpr long kNetWmMoveResizeSizeBottomRight = 4;
        constexpr long kNetWmMoveResizeSizeBottom      = 5;
        constexpr long kNetWmMoveResizeSizeBottomLeft  = 6;
        constexpr long kNetWmMoveResizeSizeLeft        = 7;
        constexpr long kNetWmMoveResizeMove            = 8;

        long ToNetWmMoveResizeDirection(WindowResizeEdge edge) {
            switch (edge) {
                case WindowResizeEdge::TopLeft:     return kNetWmMoveResizeSizeTopLeft;
                case WindowResizeEdge::Top:         return kNetWmMoveResizeSizeTop;
                case WindowResizeEdge::TopRight:    return kNetWmMoveResizeSizeTopRight;
                case WindowResizeEdge::Right:       return kNetWmMoveResizeSizeRight;
                case WindowResizeEdge::BottomRight: return kNetWmMoveResizeSizeBottomRight;
                case WindowResizeEdge::Bottom:      return kNetWmMoveResizeSizeBottom;
                case WindowResizeEdge::BottomLeft:  return kNetWmMoveResizeSizeBottomLeft;
                case WindowResizeEdge::Left:        return kNetWmMoveResizeSizeLeft;
                case WindowResizeEdge::None:
                default:                            return kNetWmMoveResizeMove;
            }
        }
    }

    X11WindowChrome::X11WindowChrome(void* display, uint64_t x11Window, WindowChromeHost host)
        : _display(display)
        , _x11Window(x11Window)
        , _host(std::move(host))
    {
    }

    WindowResizeEdge X11WindowChrome::EvaluateResizeEdge(double xPos, double yPos) const {
        if ((_host.isResizable && !_host.isResizable()) ||
            (_host.isMaximized && _host.isMaximized()) ||
            !_host.getWindowSize) {
            return WindowResizeEdge::None;
        }

        const auto [winW, winH] = _host.getWindowSize();
        return WindowChrome::HitTestResizeEdge(xPos, yPos, winW, winH);
    }

    void X11WindowChrome::SetHoveredResizeEdge(WindowResizeEdge edge) {
        if (_hoveredResizeEdge == edge) return;

        _hoveredResizeEdge = edge;
        if (_host.onResizeEdgeChanged) {
            _host.onResizeEdgeChanged(_hoveredResizeEdge);
        }
    }

    bool X11WindowChrome::BeginMoveResize(long direction) const {
        if (!_display || _x11Window == 0) {
            return false;
        }

        Display* display = static_cast<Display*>(_display);
        const ::Window x11Window = static_cast<::Window>(_x11Window);
        const ::Window rootWindow = DefaultRootWindow(display);

        ::Window rootRet = 0;
        ::Window childRet = 0;
        int rootX = 0;
        int rootY = 0;
        int winX = 0;
        int winY = 0;
        unsigned int maskRet = 0;
        if (!XQueryPointer(display, x11Window, &rootRet, &childRet, &rootX, &rootY, &winX, &winY, &maskRet)) {
            XTranslateCoordinates(
                display,
                x11Window,
                rootWindow,
                static_cast<int>(_lastCursorX),
                static_cast<int>(_lastCursorY),
                &rootX,
                &rootY,
                &childRet
            );
        }

        const Atom moveResizeAtom = XInternAtom(display, "_NET_WM_MOVERESIZE", False);
        if (moveResizeAtom == 0) {
            return false;
        }

        XUngrabPointer(display, CurrentTime);

        XEvent ev{};
        ev.xclient.type = ClientMessage;
        ev.xclient.window = x11Window;
        ev.xclient.message_type = moveResizeAtom;
        ev.xclient.format = 32;
        ev.xclient.data.l[0] = rootX;
        ev.xclient.data.l[1] = rootY;
        ev.xclient.data.l[2] = direction;
        ev.xclient.data.l[3] = Button1;
        ev.xclient.data.l[4] = 1; // Normal application source

        XSendEvent(
            display,
            rootWindow,
            False,
            SubstructureRedirectMask | SubstructureNotifyMask,
            &ev
        );
        XFlush(display);
        return true;
    }

    bool X11WindowChrome::OnMouseMove(double xPos, double yPos) {
        _lastCursorX = xPos;
        _lastCursorY = yPos;

        if (_pendingTitlebarDrag) {
            if (!_leftButtonDown) {
                _pendingTitlebarDrag = false;
            } else {
                const double dx = xPos - _dragStartX;
                const double dy = yPos - _dragStartY;
                if (dx * dx + dy * dy >= 9.0) {
                    _pendingTitlebarDrag = false;
                    _leftButtonDown = false;
                    SetHoveredResizeEdge(WindowResizeEdge::None);
                    BeginMoveResize(kNetWmMoveResizeMove);
                    return true;
                }
            }
        }

        SetHoveredResizeEdge(EvaluateResizeEdge(xPos, yPos));
        return false;
    }

    bool X11WindowChrome::OnPrimaryMouseButton(bool pressed, double xPos, double yPos) {
        _lastCursorX = xPos;
        _lastCursorY = yPos;
        _leftButtonDown = pressed;

        if (!pressed) {
            if (_pendingTitlebarDrag) {
                _pendingTitlebarDrag = false;
                return true;
            }
            return false;
        }

        const WindowResizeEdge edge = EvaluateResizeEdge(xPos, yPos);
        if (edge != WindowResizeEdge::None) {
            SetHoveredResizeEdge(edge);
            _pendingTitlebarDrag = false;
            _leftButtonDown = false;
            BeginMoveResize(ToNetWmMoveResizeDirection(edge));
            return true;
        }

        if (_host.isTitlebarHit && _host.isTitlebarHit(static_cast<int>(xPos), static_cast<int>(yPos))) {
            const auto now = std::chrono::steady_clock::now();
            const double dx = xPos - _lastTitlebarClickX;
            const double dy = yPos - _lastTitlebarClickY;
            const bool isDoubleClick =
                _hasLastTitlebarClick &&
                ((now - _lastTitlebarClickTime) <= std::chrono::milliseconds(400)) &&
                (dx * dx + dy * dy <= 36.0);

            if (isDoubleClick) {
                _hasLastTitlebarClick = false;
                _pendingTitlebarDrag = false;
                _leftButtonDown = false;
                if (_host.toggleMaximize) {
                    _host.toggleMaximize();
                }
                return true;
            }

            _hasLastTitlebarClick = true;
            _lastTitlebarClickTime = now;
            _lastTitlebarClickX = xPos;
            _lastTitlebarClickY = yPos;
            _pendingTitlebarDrag = true;
            _dragStartX = xPos;
            _dragStartY = yPos;
            return true;
        }

        return false;
    }

    void X11WindowChrome::OnCursorEnter(bool entered) {
        if (!entered) {
            SetHoveredResizeEdge(WindowResizeEdge::None);
        }
    }

    void X11WindowChrome::OnFocusChanged(bool focused) {
        if (!focused) {
            _pendingTitlebarDrag = false;
            _leftButtonDown = false;
            SetHoveredResizeEdge(WindowResizeEdge::None);
        }
    }
}

#endif
