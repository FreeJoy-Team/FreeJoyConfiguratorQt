#include "windowbar.h"

#include <QAbstractButton>
#include <QLabel>
#include <QPainter>
#include <commctrl.h>
#include <windowsx.h>
#include <dwmapi.h>

WindowBar::~WindowBar()
{
    if (m_frameWindow)
        RemoveWindowSubclass(m_frameWindow, frameProc, reinterpret_cast<UINT_PTR>(this));
}

namespace {
// Draw one physical pixel over the caption, sidebar and content. Restrict
// painting to the perimeter so log and controller updates skip the overlay.
class WindowOutline final : public QWidget
{
public:
    using QWidget::QWidget;

    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        const qreal scale = devicePixelRatioF();
        p.scale(1 / scale, 1 / scale);
        p.setPen(palette().mid().color());
        p.drawRect(0, 0, qRound(width() * scale) - 1, qRound(height() * scale) - 1);
    }
};
}

void WindowBar::updateOutline()
{
    m_outline->setGeometry(m_owner->rect());
    m_outline->setMask(QRegion(m_owner->rect()) - m_owner->rect().adjusted(1, 1, -1, -1));
    m_outline->setVisible(!m_owner->isMaximized() && !m_owner->isFullScreen());
    m_outline->raise();
}

void WindowBar::styleNativeFrame(bool dark)
{
    const HWND hwnd = reinterpret_cast<HWND>(m_owner->winId());
    // Subclass only our own HWND. Qt's application filter does not receive
    // every non-client mouse message needed for native Snap Layouts.
    const auto id = reinterpret_cast<UINT_PTR>(this);
    if (m_frameWindow != hwnd) {
        if (m_frameWindow)
            RemoveWindowSubclass(m_frameWindow, frameProc, id);
        if (!SetWindowSubclass(hwnd, frameProc, id, 0))
            return;
        m_frameWindow = hwnd;
    }
    if (!m_outline) {
        m_outline = new WindowOutline(m_owner);
        m_outline->setAttribute(Qt::WA_TransparentForMouseEvents);
        updateOutline();
    }
    // Retain shell commands, drag-to-snap and native resize behavior.
    if (!m_owner->isFullScreen()) {
        auto style = GetWindowLongPtr(hwnd, GWL_STYLE);
        style |= WS_CAPTION | WS_SYSMENU;
        if (m_resizable)
            style |= WS_THICKFRAME | WS_MAXIMIZEBOX;
        if (m_minimize)
            style |= WS_MINIMIZEBOX;
        SetWindowLongPtr(hwnd, GWL_STYLE, style & ~WS_POPUP);
    }
    const COLORREF border = 0xfffffffe; // DWMWA_COLOR_NONE
    DwmSetWindowAttribute(hwnd, 34, &border, sizeof(border));
    const MARGINS shadow{0, 0, 1, 0};
    DwmExtendFrameIntoClientArea(hwnd, &shadow);
    const BOOL useDark = dark;
    if (FAILED(DwmSetWindowAttribute(hwnd, 20, &useDark, sizeof(useDark))))
        DwmSetWindowAttribute(hwnd, 19, &useDark, sizeof(useDark));
    SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
                 SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
}

LRESULT CALLBACK WindowBar::frameProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam,
                                       UINT_PTR id, DWORD_PTR)
{
    auto *bar = reinterpret_cast<WindowBar *>(id);
    if (message == WM_NCDESTROY) {
        RemoveWindowSubclass(hwnd, frameProc, id);
        bar->m_frameWindow = nullptr;
        return DefSubclassProc(hwnd, message, wParam, lParam);
    }
    auto *maximize = bar->m_maximize;

    // Use the entire window for painting. Only maximized windows need
    // system insets, to stay within the work area of the current monitor.
    if (message == WM_NCCALCSIZE && !bar->m_owner->isFullScreen()) {
        if (IsZoomed(hwnd)) {
            auto &area = wParam ? reinterpret_cast<NCCALCSIZE_PARAMS *>(lParam)->rgrc[0]
                                : *reinterpret_cast<RECT *>(lParam);
            const RECT outer = area;
            DefWindowProc(hwnd, message, wParam, lParam);
            area.top = outer.top + outer.bottom - area.bottom;
        }
        return 0;
    }
    // Keep HTMAXBUTTON for shell hover, but give Qt the press and mouse
    // capture so releasing outside the custom button cancels the action.
    if (maximize && (message == WM_NCLBUTTONDOWN || message == WM_NCLBUTTONDBLCLK)
        && wParam == HTMAXBUTTON) {
        POINT press{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
        ScreenToClient(hwnd, &press);
        return SendMessage(hwnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(press.x, press.y));
    }
    if (maximize && message == WM_NCMOUSEMOVE && wParam == HTMAXBUTTON) {
        if (!maximize->underMouse()) {
            TRACKMOUSEEVENT track{sizeof(track), TME_LEAVE | TME_NONCLIENT, hwnd, 0};
            TrackMouseEvent(&track);
            maximize->setAttribute(Qt::WA_UnderMouse);
            maximize->update();
        }
    } else if (message == WM_NCMOUSELEAVE || message == WM_NCMOUSEMOVE
               || message == WM_MOUSEMOVE) {
        if (maximize && maximize->underMouse()) {
            maximize->setAttribute(Qt::WA_UnderMouse, false);
            maximize->update();
        }
    }
    if (message != WM_NCHITTEST || !bar->isVisible())
        return DefSubclassProc(hwnd, message, wParam, lParam);

    // Windows sends physical screen coordinates, including negative values
    // on monitors to the left of the primary display.
    POINT pt{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
    ScreenToClient(hwnd, &pt);
    RECT client;
    GetClientRect(hwnd, &client);
    if (bar->m_resizable && !IsZoomed(hwnd)) {
        const int grip = qRound(6 * bar->m_owner->devicePixelRatioF());
        const bool left = pt.x < grip;
        const bool right = pt.x >= client.right - grip;
        if (pt.y < grip)
            return left ? HTTOPLEFT : right ? HTTOPRIGHT : HTTOP;
        else if (pt.y >= client.bottom - grip)
            return left ? HTBOTTOMLEFT : right ? HTBOTTOMRIGHT : HTBOTTOM;
        else if (left || right)
            return left ? HTLEFT : HTRIGHT;
    }
    const auto scale = bar->m_owner->devicePixelRatioF();
    const QPoint local = bar->mapFrom(bar->m_owner, QPoint(int(pt.x / scale), int(pt.y / scale)));
    if (!bar->rect().contains(local))
        return DefSubclassProc(hwnd, message, wParam, lParam);
    if (maximize && maximize->geometry().contains(local))
        return HTMAXBUTTON; // native maximize/restore and Windows 11 Snap Layouts
    else if ((bar->m_minimize && bar->m_minimize->geometry().contains(local)) || bar->m_close->geometry().contains(local))
        return HTCLIENT;
    else if (bar->m_logo->geometry().contains(local))
        return HTSYSMENU;
    else
        return HTCAPTION;
}
