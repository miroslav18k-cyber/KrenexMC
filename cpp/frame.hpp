#pragma once
#include <windows.h>
#include <dwmapi.h>
#include <algorithm>
#include <optional>

namespace km {

// Keep the resize frame and system commands in Win32. The WebView starts
// below this strip, so its content and dialogs cannot cover window controls.
class WindowFrame {
    int hot = HTNOWHERE;
    int pressed = HTNOWHERE;
    UINT dpi = 96;
    HICON icon = nullptr;
    WINDOWPLACEMENT saved{sizeof(WINDOWPLACEMENT)};
    bool fullscreen = false;

    int px(int logical) const { return MulDiv(logical, dpi, 96); }
    static bool isButton(int hit) {
        return hit == HTMINBUTTON || hit == HTMAXBUTTON || hit == HTCLOSE;
    }
    static POINT point(LPARAM l) { return {short(LOWORD(l)), short(HIWORD(l))}; }

    RECT strip(HWND hwnd) const {
        RECT r{};
        GetClientRect(hwnd, &r);
        r.bottom = height();
        return r;
    }
    void redraw(HWND hwnd) const {
        RECT r = strip(hwnd);
        InvalidateRect(hwnd, &r, FALSE);
    }
    void setHot(HWND hwnd, int value) {
        if (!isButton(value)) value = HTNOWHERE;
        if (hot == value) return;
        hot = value;
        if (isButton(hot) && !isButton(pressed)) {
            TRACKMOUSEEVENT track{sizeof(track), TME_LEAVE | TME_NONCLIENT, hwnd, 0};
            TrackMouseEvent(&track);
        }
        redraw(hwnd);
    }
    void refreshIcons(HWND hwnd) {
        dpi = GetDpiForWindow(hwnd);
        auto load = [&](int size) {
            return static_cast<HICON>(LoadImageW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(1),
                                                IMAGE_ICON, size, size, LR_SHARED));
        };
        icon = load(px(24));
        SendMessageW(hwnd, WM_SETICON, ICON_SMALL, LPARAM(load(GetSystemMetricsForDpi(SM_CXSMICON, dpi))));
        SendMessageW(hwnd, WM_SETICON, ICON_BIG, LPARAM(load(GetSystemMetricsForDpi(SM_CXICON, dpi))));
    }

    int hitTest(HWND hwnd, POINT p) const {
        ScreenToClient(hwnd, &p);
        RECT client{};
        GetClientRect(hwnd, &client);
        if (!IsZoomed(hwnd)) {
            const bool left = p.x < 0, right = p.x >= client.right;
            const int corner = px(10);
            if (p.y < px(5))
                return p.x < corner ? HTTOPLEFT : p.x >= client.right - corner ? HTTOPRIGHT : HTTOP;
            if (p.y >= client.bottom)
                return p.x < corner ? HTBOTTOMLEFT : p.x >= client.right - corner ? HTBOTTOMRIGHT : HTBOTTOM;
            if (left || right) {
                if (p.y < corner) return left ? HTTOPLEFT : HTTOPRIGHT;
                if (p.y >= client.bottom - corner) return left ? HTBOTTOMLEFT : HTBOTTOMRIGHT;
                return left ? HTLEFT : HTRIGHT;
            }
        }
        if (p.y >= height()) return HTCLIENT;
        const int fromRight = client.right - p.x;
        if (fromRight <= px(46)) return HTCLOSE;
        if (fromRight <= px(92)) return HTMAXBUTTON;
        if (fromRight <= px(138)) return HTMINBUTTON;
        if (p.x < px(44)) return HTSYSMENU;
        return HTCAPTION;
    }

    static void tile(HDC dc, RECT r, COLORREF color, int radius = 0) {
        SetDCBrushColor(dc, color);
        if (radius) RoundRect(dc, r.left, r.top, r.right, r.bottom, radius, radius);
        else FillRect(dc, &r, static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
    }
    void paint(HWND hwnd, HDC dest) const {
        RECT bar = strip(hwnd);
        if (bar.right <= 0 || !bar.bottom) return;
        HDC dc = CreateCompatibleDC(dest);
        HBITMAP buffer = CreateCompatibleBitmap(dest, bar.right, bar.bottom);
        auto old = SelectObject(dc, buffer);
        SelectObject(dc, GetStockObject(DC_BRUSH));
        SelectObject(dc, GetStockObject(NULL_PEN));
        SetBkMode(dc, TRANSPARENT);
        const bool active = GetActiveWindow() == hwnd;
        const int mid = bar.bottom / 2;
        tile(dc, bar, RGB(17,18,25));
        tile(dc, {0, bar.bottom-1, bar.right, bar.bottom}, RGB(37,39,49));
        DrawIconEx(dc, px(12), mid-px(12), icon, px(24), px(24), 0, nullptr, DI_NORMAL);

        auto label = [&](const wchar_t* text, int x, int size, COLORREF color) {
            HFONT font = CreateFontW(-px(size), 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                DEFAULT_PITCH, L"Segoe UI");
            auto prev = SelectObject(dc, font);
            SetTextColor(dc, color);
            RECT r{x, 0, bar.right, bar.bottom};
            DrawTextW(dc, text, -1, &r, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
            SIZE extent{};
            GetTextExtentPoint32W(dc, text, lstrlenW(text), &extent);
            SelectObject(dc, prev);
            DeleteObject(font);
            return x + extent.cx;
        };
        const COLORREF mint = RGB(82,237,178), muted = RGB(164,168,186);
        int x = label(L"Krenex", px(44), 14, active ? RGB(244,245,251) : muted);
        x = label(L"MC", x, 14, active ? mint : muted) + px(11);
        tile(dc, {x, mid-px(10), x+px(34), mid+px(10)}, RGB(24,49,45), px(11));
        label(L"1.0", x+px(9), 11, mint);

        HFONT symbols = CreateFontW(-px(11), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
            DEFAULT_PITCH, L"Segoe MDL2 Assets");
        auto prev = SelectObject(dc, symbols);
        auto button = [&](int hit, int offset, const wchar_t* symbol) {
            RECT r{bar.right-px(offset+46), 0, bar.right-px(offset), bar.bottom};
            const bool hover = hot == hit && (!isButton(pressed) || pressed == hit);
            const bool close = hit == HTCLOSE;
            if (hover) {
                RECT box = r;
                InflateRect(&box, -px(3), -px(5));
                const bool down = pressed == hit;
                tile(dc, box, close ? (down ? RGB(177,46,68) : RGB(220,63,83))
                                    : (down ? RGB(30,80,65) : RGB(27,55,50)), px(14));
            }
            SetTextColor(dc, hover ? (close ? RGB(255,255,255) : mint)
                                   : (active ? RGB(205,209,224) : muted));
            DrawTextW(dc, symbol, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        };
        button(HTMINBUTTON, 92, L"\uE921");
        button(HTMAXBUTTON, 46, IsZoomed(hwnd) ? L"\uE923" : L"\uE922");
        button(HTCLOSE, 0, L"\uE8BB");
        SelectObject(dc, prev);
        DeleteObject(symbols);
        BitBlt(dest, 0, 0, bar.right, bar.bottom, dc, 0, 0, SRCCOPY);
        SelectObject(dc, old);
        DeleteObject(buffer);
        DeleteDC(dc);
    }

public:
    int height() const { return fullscreen ? 0 : px(40); }

    void toggleScreen(HWND hwnd) {
        if (!fullscreen) {
            MONITORINFO info{sizeof(MONITORINFO)};
            if (!GetWindowPlacement(hwnd, &saved) ||
                !GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &info)) return;
            fullscreen = true;
            const RECT& r = info.rcMonitor;
            SetWindowLongPtrW(hwnd, GWL_STYLE, WS_POPUP | WS_VISIBLE | WS_CLIPCHILDREN);
            SetWindowPos(hwnd, HWND_TOP, r.left, r.top, r.right-r.left, r.bottom-r.top, SWP_FRAMECHANGED);
        } else {
            fullscreen = false;
            SetWindowLongPtrW(hwnd, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE | WS_CLIPCHILDREN);
            SetWindowPlacement(hwnd, &saved);
            SetWindowPos(hwnd, nullptr, 0, 0, 0, 0, SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER);
        }
        redraw(hwnd);
    }

    std::optional<LRESULT> handle(HWND hwnd, UINT msg, WPARAM w, LPARAM l) {
        switch (msg) {
        case WM_CREATE: {
            refreshIcons(hwnd);
            BOOL dark = TRUE;
            if (FAILED(DwmSetWindowAttribute(hwnd, 20, &dark, sizeof(dark))))
                DwmSetWindowAttribute(hwnd, 19, &dark, sizeof(dark));
            break;
        }
        case WM_NCCALCSIZE:
            if (w && !fullscreen) {
                RECT& r = reinterpret_cast<NCCALCSIZE_PARAMS*>(l)->rgrc[0];
                const LONG top = r.top;
                DefWindowProcW(hwnd, msg, w, l);
                // Keep the native side/bottom borders. The maximized window's
                // invisible resize margins extend outside the work area.
                r.top = top + (IsZoomed(hwnd) ? GetSystemMetricsForDpi(SM_CYSIZEFRAME, dpi)
                        + GetSystemMetricsForDpi(SM_CXPADDEDBORDER, dpi) : 0);
                return 0;
            }
            break;
        case WM_DPICHANGED:
            refreshIcons(hwnd);
            break;
        case WM_ACTIVATE:
        case WM_SIZE:
            redraw(hwnd);
            break;
        case WM_PAINT: {
            PAINTSTRUCT ps{};
            HDC dc = BeginPaint(hwnd, &ps);
            if (ps.rcPaint.top < height()) paint(hwnd, dc);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_NCHITTEST:
            if (!fullscreen) return hitTest(hwnd, point(l));
            break;
        case WM_NCMOUSEMOVE:
            setHot(hwnd, int(w));
            if (isButton(int(w))) return 0;
            break;
        case WM_NCMOUSELEAVE:
            setHot(hwnd, HTNOWHERE);
            break;
        case WM_NCLBUTTONDBLCLK:
        case WM_NCLBUTTONDOWN:
            if (isButton(int(w))) {
                SetCapture(hwnd);
                pressed = int(w);
                setHot(hwnd, pressed);
                redraw(hwnd);
                return 0;
            }
            break;
        case WM_MOUSEMOVE:
        case WM_LBUTTONUP:
            if (isButton(pressed)) {
                POINT p = point(l);
                ClientToScreen(hwnd, &p);
                const int hit = hitTest(hwnd, p);
                setHot(hwnd, hit);
                if (msg == WM_LBUTTONUP) {
                    const bool click = pressed == hit;
                    ReleaseCapture();
                    if (click) {
                        const WPARAM action = hit == HTCLOSE ? SC_CLOSE : hit == HTMINBUTTON ? SC_MINIMIZE
                                              : IsZoomed(hwnd) ? SC_RESTORE : SC_MAXIMIZE;
                        PostMessageW(hwnd, WM_SYSCOMMAND, action, 0);
                    }
                }
                return 0;
            }
            break;
        case WM_CAPTURECHANGED:
            pressed = hot = HTNOWHERE;
            redraw(hwnd);
            break;
        }
        return std::nullopt;
    }
};
} // namespace km
