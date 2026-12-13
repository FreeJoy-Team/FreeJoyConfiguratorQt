#include "windowbar.h"


#include <QWindow>
#import <AppKit/AppKit.h>

void WindowBar::styleNativeFrame(bool dark)
{
    NSView *view = reinterpret_cast<NSView *>(m_owner->winId());
    NSWindow *window = view.window;
    window.titleVisibility = NSWindowTitleHidden;
    window.appearance = [NSAppearance appearanceNamed:dark ? NSAppearanceNameDarkAqua : NSAppearanceNameAqua];

    // Keep AppKit's real traffic lights, fullscreen transition and tiling menu.
    const auto adjustHeight = [this](const QMargins &insets) {
        setFixedHeight(qMax(40, insets.top()));
    };
    auto *handle = m_owner->windowHandle();
    adjustHeight(handle->safeAreaMargins());
    disconnect(handle, &QWindow::safeAreaMarginsChanged, this, nullptr);
    connect(handle, &QWindow::safeAreaMarginsChanged, this, adjustHeight);
}
