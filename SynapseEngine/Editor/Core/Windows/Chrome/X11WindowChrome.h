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
#include "WindowChrome.h"
#include <chrono>

namespace Syn {

    class X11WindowChrome final : public WindowChrome {
    public:
        X11WindowChrome(void* display, uint64_t x11Window, WindowChromeHost host);
        ~X11WindowChrome() override = default;

        X11WindowChrome(const X11WindowChrome&) = delete;
        X11WindowChrome& operator=(const X11WindowChrome&) = delete;

        bool OnMouseMove(double xPos, double yPos) override;
        bool OnPrimaryMouseButton(bool pressed, double xPos, double yPos) override;
        void OnCursorEnter(bool entered) override;
        void OnFocusChanged(bool focused) override;

        WindowResizeEdge GetHoveredResizeEdge() const override { return _hoveredResizeEdge; }

    private:
        WindowResizeEdge EvaluateResizeEdge(double xPos, double yPos) const;
        void SetHoveredResizeEdge(WindowResizeEdge edge);
        bool BeginMoveResize(long direction) const;

    private:
        void* _display = nullptr;
        uint64_t _x11Window = 0;
        WindowChromeHost _host;

        WindowResizeEdge _hoveredResizeEdge = WindowResizeEdge::None;
        bool _leftButtonDown = false;
        bool _pendingTitlebarDrag = false;
        double _dragStartX = 0.0;
        double _dragStartY = 0.0;
        double _lastCursorX = 0.0;
        double _lastCursorY = 0.0;

        bool _hasLastTitlebarClick = false;
        std::chrono::steady_clock::time_point _lastTitlebarClickTime{};
        double _lastTitlebarClickX = 0.0;
        double _lastTitlebarClickY = 0.0;
    };
}
