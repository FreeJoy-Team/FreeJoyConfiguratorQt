#pragma once

#include <QFrame>
#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

class QLabel;
class QAbstractButton;
class QDialog;

class WindowBar final : public QFrame
{
    Q_OBJECT

public:
    explicit WindowBar(QWidget *owner);
#ifdef Q_OS_WIN
    ~WindowBar() override;
#endif
    void setTheme(bool dark, const QPixmap &logo);
    void retranslateUi();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;

private:
    void toggleMaximize();
    void syncState();
    void decorateDialog(QDialog *dialog);
    QWidget *m_owner;
    const bool m_dialog;
    const bool m_resizable;
#ifdef Q_OS_WIN
    static LRESULT CALLBACK frameProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam,
                                      UINT_PTR id, DWORD_PTR data);
    HWND m_frameWindow = nullptr;
    void updateOutline();
    QWidget *m_outline = nullptr;
#endif
    QLabel *m_logo;
    QAbstractButton *m_minimize = nullptr;
    QAbstractButton *m_maximize = nullptr;
    QAbstractButton *m_close = nullptr;
#if defined(Q_OS_WIN) || defined(Q_OS_MACOS)
    void styleNativeFrame(bool dark);
#else
    void showWindowMenu(const QPoint &position);
#endif
};
