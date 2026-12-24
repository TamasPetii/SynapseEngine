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

#include "Win32WindowChrome.h"

#ifdef _WIN32

#include <windows.h>
#include <windowsx.h>
#include <dwmapi.h>
#pragma comment(lib, "Dwmapi.lib")

namespace Syn {

    namespace {
        constexpr const wchar_t* kPropChromePtr   = L"SynWindowChromePtr";
        constexpr const wchar_t* kPropOrigWndProc = L"SynWindowChromeOrigWndProc";

        LRESULT ToWin32HitTest(WindowResizeEdge edge) {
            switch (edge) {
                case WindowResizeEdge::TopLeft:     return HTTOPLEFT;
                case WindowResizeEdge::Top:         return HTTOP;
                case WindowResizeEdge::TopRight:    return HTTOPRIGHT;
                case WindowResizeEdge::Right:       return HTRIGHT;
                case WindowResizeEdge::BottomRight: return HTBOTTOMRIGHT;
                case WindowResizeEdge::Bottom:      return HTBOTTOM;
                case WindowResizeEdge::BottomLeft:  return HTBOTTOMLEFT;
                case WindowResizeEdge::Left:        return HTLEFT;
                case WindowResizeEdge::None:
                default:                            return HTCLIENT;
            }
        }

        LRESULT CALLBACK CustomTitlebarWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
            auto* origProc = reinterpret_cast<WNDPROC>(GetPropW(hwnd, kPropOrigWndProc));
            auto* chrome = reinterpret_cast<Win32WindowChrome*>(GetPropW(hwnd, kPropChromePtr));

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

            if (msg == WM_NCHITTEST && chrome) {
                POINT pt{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
                ScreenToClient(hwnd, &pt);

                RECT rc{};
                GetClientRect(hwnd, &rc);

                const auto& host = chrome->GetHost();
                const bool resizable = !host.isResizable || host.isResizable();

                if (!IsZoomed(hwnd) && resizable) {
                    const WindowResizeEdge edge = WindowChrome::HitTestResizeEdge(pt.x, pt.y, rc.right, rc.bottom);
                    if (edge != WindowResizeEdge::None) {
                        return ToWin32HitTest(edge);
                    }
                }

                if (host.isTitlebarHit && host.isTitlebarHit(pt.x, pt.y)) {
                    return HTCAPTION;
                }

                return HTCLIENT;
            }

            if (msg == WM_NCDESTROY) {
                RemovePropW(hwnd, kPropChromePtr);
                RemovePropW(hwnd, kPropOrigWndProc);
                if (origProc) {
                    SetWindowLongPtrW(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(origProc));
                }
                if (chrome) {
                    chrome->OnWindowDestroyed();
                }
            }

            return origProc ? CallWindowProcW(origProc, hwnd, msg, wParam, lParam)
                            : DefWindowProcW(hwnd, msg, wParam, lParam);
        }
    }

    Win32WindowChrome::Win32WindowChrome(void* hwnd, WindowChromeHost host)
        : _hwnd(hwnd)
        , _host(std::move(host))
    {
        Attach();
    }

    Win32WindowChrome::~Win32WindowChrome() {
        Detach();
    }

    void Win32WindowChrome::OnWindowDestroyed() {
        _hwnd = nullptr;
        _origWndProc = nullptr;
    }

    void Win32WindowChrome::Attach() {
        if (!_hwnd) return;

        HWND hwnd = static_cast<HWND>(_hwnd);

        // Preserve Windows 11 native shadow & subtle rounded corners while removing the native titlebar
        const MARGINS shadowMargins = { 0, 0, 1, 0 };
        DwmExtendFrameIntoClientArea(hwnd, &shadowMargins);

        const BOOL darkMode = TRUE;
        constexpr DWORD kDwmwaUseImmersiveDarkMode = 20;
        DwmSetWindowAttribute(hwnd, kDwmwaUseImmersiveDarkMode, &darkMode, sizeof(darkMode));

        WNDPROC origProc = reinterpret_cast<WNDPROC>(
            SetWindowLongPtrW(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(CustomTitlebarWndProc))
        );
        _origWndProc = reinterpret_cast<void*>(origProc);

        SetPropW(hwnd, kPropChromePtr, this);
        SetPropW(hwnd, kPropOrigWndProc, origProc);

        SetWindowPos(
            hwnd,
            nullptr,
            0,
            0,
            0,
            0,
            SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE
        );
    }

    void Win32WindowChrome::Detach() {
        if (!_hwnd) return;

        HWND hwnd = static_cast<HWND>(_hwnd);
        if (IsWindow(hwnd)) {
            RemovePropW(hwnd, kPropChromePtr);
            RemovePropW(hwnd, kPropOrigWndProc);
            if (_origWndProc) {
                SetWindowLongPtrW(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(_origWndProc));
            }
        }

        _hwnd = nullptr;
        _origWndProc = nullptr;
    }
}

#endif
