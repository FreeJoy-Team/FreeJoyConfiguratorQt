#include "windowbar.h"

#include <QAbstractButton>
#include <QHBoxLayout>
#include <QLabel>
#include <QApplication>
#include <QFileDialog>
#include <QHeaderView>
#include <QTreeView>
#include <QTimer>
#include <QMessageBox>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QShortcut>
#include <QWindow>

namespace {
#ifndef Q_OS_MACOS
class CaptionButton final : public QAbstractButton
{
public:
    enum Action { Minimize, Maximize, Close };

    CaptionButton(Action action, QWidget *parent) : QAbstractButton(parent), m_action(action)
    {
        setFixedWidth(46);
        setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
        setFocusPolicy(Qt::NoFocus);
        setAttribute(Qt::WA_Hover);
    }

    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const auto pal = palette();
        QColor ink = window()->isActiveWindow() ? pal.windowText().color()
                                               : pal.color(QPalette::Disabled, QPalette::WindowText);
        if (underMouse() || isDown()) {
            if (m_action == Close) {
                p.fillRect(rect(), isDown() ? QColor("#aa2847") : QColor("#d63854"));
                ink = Qt::white;
            } else {
                p.fillRect(rect(), isDown() ? pal.highlight() : pal.button());
                ink = isDown() ? pal.highlightedText().color() : pal.accent().color();
            }
        }
        p.translate(width() / 2.0, height() / 2.0);
        p.setPen(QPen(ink, 1.3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        if (m_action == Minimize) {
            p.drawLine(-5, 0, 5, 0);
        } else if (m_action == Close) {
            p.drawLine(-5, -5, 5, 5);
            p.drawLine(5, -5, -5, 5);
        } else if (window()->isMaximized()) {
            p.drawRoundedRect(QRectF(-5, -3, 8, 8), 1, 1);
            p.drawPolyline(QPolygonF{{-3, -3}, {-3, -5}, {5, -5}, {5, 3}, {3, 3}});
        } else {
            p.drawRoundedRect(QRectF(-5, -5, 10, 10), 1.5, 1.5);
        }
    }

private:
    Action m_action;
};
#endif

#if !defined(Q_OS_WIN) && !defined(Q_OS_MACOS)
// Overlay only the outer padding. The compositor owns the actual resize,
// including grab, constraints, snapping and multi-monitor coordinates.
class ResizeHandle final : public QWidget
{
public:
    ResizeHandle(QWidget *owner, Qt::Edges edges) : QWidget(owner), m_edges(edges)
    {
        const bool horizontal = edges & (Qt::LeftEdge | Qt::RightEdge);
        const bool vertical = edges & (Qt::TopEdge | Qt::BottomEdge);
        if (horizontal && vertical)
            setCursor(edges.testFlag(Qt::LeftEdge) == edges.testFlag(Qt::TopEdge)
                      ? Qt::SizeFDiagCursor : Qt::SizeBDiagCursor);
        else
            setCursor(horizontal ? Qt::SizeHorCursor : Qt::SizeVerCursor);
        owner->installEventFilter(this);
    }

    bool eventFilter(QObject *owner, QEvent *event) override
    {
        if (event->type() == QEvent::Resize || event->type() == QEvent::WindowStateChange
            || event->type() == QEvent::Show) {
            auto *w = static_cast<QWidget *>(owner);
            setVisible(!w->isMaximized() && !w->isFullScreen());
            const int grip = 6;
            const int x = m_edges & Qt::LeftEdge ? 0 : m_edges & Qt::RightEdge ? w->width()-grip : grip;
            const int y = m_edges & Qt::TopEdge ? 0 : m_edges & Qt::BottomEdge ? w->height()-grip : grip;
            setGeometry(x, y, m_edges & (Qt::LeftEdge|Qt::RightEdge) ? grip : w->width()-2*grip,
                              m_edges & (Qt::TopEdge|Qt::BottomEdge) ? grip : w->height()-2*grip);
            raise();
        }
        return false;
    }

    void mousePressEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::LeftButton)
            window()->windowHandle()->startSystemResize(m_edges);
    }

private:
    Qt::Edges m_edges;
};
#endif
}

WindowBar::WindowBar(QWidget *owner)
    : QFrame(owner), m_owner(owner), m_dialog(qobject_cast<QDialog *>(owner)),
      m_resizable(!m_dialog || qobject_cast<QFileDialog *>(owner))
{
    setObjectName("windowBar");
    setFixedHeight(40);
    auto *row = new QHBoxLayout(this);
    row->setSpacing(0);
    row->setContentsMargins(0, 0, 0, 0);
    if (m_dialog) {
        owner->setWindowFlag(Qt::WindowContextHelpButtonHint, false);
        owner->setWindowFlag(Qt::WindowMaximizeButtonHint, m_resizable);
        owner->setWindowFlag(Qt::WindowMinimizeButtonHint, false);
    }
#if defined(Q_OS_MACOS)
    owner->setWindowFlags(owner->windowFlags() | Qt::ExpandedClientAreaHint
                          | Qt::NoTitleBarBackgroundHint);
    owner->setWindowFlag(Qt::WindowFullscreenButtonHint, m_resizable);
    owner->setAttribute(Qt::WA_ContentsMarginsRespectsSafeArea, false);
    row->addStretch();
    new QShortcut(QKeySequence::Close, owner, owner, &QWidget::close);
#elif defined(Q_OS_WIN)
    owner->setWindowFlag(Qt::FramelessWindowHint);
#elif defined(Q_OS_LINUX)
    owner->setWindowFlag(Qt::FramelessWindowHint);
    if (m_resizable) {
        for (Qt::Edge side : {Qt::LeftEdge, Qt::RightEdge}) {
            new ResizeHandle(owner, side);
            new ResizeHandle(owner, side | Qt::TopEdge);
            new ResizeHandle(owner, side | Qt::BottomEdge);
        }
        new ResizeHandle(owner, Qt::TopEdge);
        new ResizeHandle(owner, Qt::BottomEdge);
    }
    new QShortcut(QKeySequence(Qt::ALT | Qt::Key_Space), this, [this] {
        showWindowMenu(mapToGlobal(QPoint(0, height())));
    });
#endif
#ifndef Q_OS_MACOS
    row->addSpacing(16);
#endif
    m_logo = new QLabel(this);
    m_logo->setObjectName("brandIcon");
    row->addWidget(m_logo);
    row->addSpacing(8);
    m_logo->setAttribute(Qt::WA_TransparentForMouseEvents);
    if (m_dialog) {
        auto *title = new QLabel(owner->windowTitle(), this);
        title->setObjectName("dialogTitle");
        title->setTextFormat(Qt::PlainText);
        title->setAttribute(Qt::WA_TransparentForMouseEvents);
        row->addWidget(title);
        connect(owner, &QWidget::windowTitleChanged, title, &QLabel::setText);
#ifdef Q_OS_MACOS
        row->setContentsMargins(80, 0, 80, 0);
#endif
    } else {
        auto *name = new QLabel(QStringLiteral("FREEJOY"), this);
        name->setObjectName("brand");
        row->addWidget(name);
        row->addSpacing(10);
        auto *caption = new QLabel(QStringLiteral("CONFIGURATOR"), this);
        caption->setObjectName("brandCaption");
        row->addWidget(caption);
        for (auto *label : {name, caption})
            label->setAttribute(Qt::WA_TransparentForMouseEvents);
    }
    row->addStretch();
#ifndef Q_OS_MACOS
    if (!m_dialog) {
        m_minimize = new CaptionButton(CaptionButton::Minimize, this);
        row->addWidget(m_minimize);
        connect(m_minimize, &QAbstractButton::clicked, owner, &QWidget::showMinimized);
    }
    if (m_resizable) {
        m_maximize = new CaptionButton(CaptionButton::Maximize, this);
        row->addWidget(m_maximize);
        connect(m_maximize, &QAbstractButton::clicked, this, &WindowBar::toggleMaximize);
    }
    m_close = new CaptionButton(CaptionButton::Close, this);
    row->addWidget(m_close);
    connect(m_close, &QAbstractButton::clicked, owner, &QWidget::close);
#endif
    if (m_dialog)
        owner->installEventFilter(this);
    else
        qApp->installEventFilter(this);
    syncState();
}

void WindowBar::setTheme(bool dark, const QPixmap &logo)
{
    m_logo->setPixmap(logo);
#ifdef Q_OS_WIN
    // Let Qt create the final HWND at show time, after restoring geometry.
    if (m_owner->isVisible())
        styleNativeFrame(dark);
#elif defined(Q_OS_MACOS)
    styleNativeFrame(dark);
#else
    Q_UNUSED(dark);
#endif
}

void WindowBar::retranslateUi()
{
    auto describe = [](QAbstractButton *button, const QString &text) {
        if (!button)
            return;
        button->setAccessibleName(text);
        button->setToolTip(text);
    };
    describe(m_minimize, tr("Minimize"));
    describe(m_maximize, m_owner->isMaximized() ? tr("Restore") : tr("Maximize"));
    describe(m_close, tr("Close"));
}

void WindowBar::syncState()
{
    setVisible(!m_owner->isFullScreen());
    retranslateUi();
    if (m_maximize)
        m_maximize->update();
}

void WindowBar::decorateDialog(QDialog *dialog)
{
    // Use the layout's reserved menu area so Qt still sizes the content
    // and routes default buttons, Escape and modal results normally.
    auto *layout = dialog->layout();
    if (!layout || layout->menuBar() || !dialog->isWindow())
        return;

    // QMessageBox ignores its own title on macOS, including nested file prompts.
    if (dialog->windowTitle().isEmpty()) {
        auto *parent = dialog->parentWidget();
        dialog->setWindowTitle(parent ? parent->window()->windowTitle() : m_owner->windowTitle());
    }
    auto *bar = new WindowBar(dialog);
    layout->setMenuBar(bar);
    bar->m_logo->setPixmap(m_logo->pixmap());
    if (qobject_cast<QMessageBox *>(dialog)) {
        layout->setContentsMargins(20, 18, 20, 16);
        layout->setSpacing(14);
    } else if (auto *picker = qobject_cast<QFileDialog *>(dialog)) {
        layout->setContentsMargins(16, 14, 16, 16);
        layout->setSpacing(8);
        picker->setSizeGripEnabled(false);
        // Keep the date legible when the sidebar and translated labels are wide.
        if (auto *tree = picker->findChild<QTreeView *>()) {
            auto *header = tree->header();
            if (header->count() == 4) {
                const int unit = header->fontMetrics().horizontalAdvance(QLatin1Char('0'));
                tree->setMinimumWidth(qBound(540, 78 * unit, 660));
                // QFileDialog restores the previous header state after polish.
                QTimer::singleShot(0, header, [header, unit] {
                    header->setStretchLastSection(false);
                    header->setSectionResizeMode(QHeaderView::Interactive);
                    header->setSectionResizeMode(0, QHeaderView::Stretch);
                    header->resizeSection(1, 11 * unit);
                    header->resizeSection(2, 15 * unit);
                    header->resizeSection(3, 21 * unit);
                });
            }
        }
        // Some Qt catalogs still use the labels without mnemonic markers.
        picker->setLabelText(QFileDialog::LookIn, QFileDialog::tr("Look in:"));
        picker->setLabelText(QFileDialog::FileType, QFileDialog::tr("Files of type:"));
    }
}

bool WindowBar::eventFilter(QObject *watched, QEvent *event)
{
    if (!m_dialog && event->type() == QEvent::Polish) {
        if (auto *dialog = qobject_cast<QDialog *>(watched))
            decorateDialog(dialog);
    }
    if (watched == m_owner) {
        if (event->type() == QEvent::WindowStateChange)
            syncState();
#ifdef Q_OS_WIN
        if (m_outline && (event->type() == QEvent::Resize || event->type() == QEvent::WindowStateChange))
            updateOutline();
        if (event->type() == QEvent::Show ||
            (event->type() == QEvent::WinIdChange && m_owner->isVisible() && m_owner->internalWinId()))
            styleNativeFrame(palette().window().color().lightness() < 128);
#elif defined(Q_OS_MACOS)
        if (m_dialog && event->type() == QEvent::Show)
            styleNativeFrame(palette().window().color().lightness() < 128);
#endif
    }
    return false;
}

void WindowBar::toggleMaximize()
{
    if (!m_resizable)
        return;
    if (m_owner->isMaximized())
        m_owner->showNormal();
    else
        m_owner->showMaximized();
}

void WindowBar::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
        m_owner->windowHandle()->startSystemMove();
#if !defined(Q_OS_WIN) && !defined(Q_OS_MACOS)
    else if (event->button() == Qt::RightButton)
        showWindowMenu(event->globalPosition().toPoint());
#endif
}

void WindowBar::mouseDoubleClickEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
        toggleMaximize();
}

#if !defined(Q_OS_WIN) && !defined(Q_OS_MACOS)
void WindowBar::showWindowMenu(const QPoint &position)
{
    QMenu menu(this);
    if (m_resizable) {
        menu.addAction(tr("Restore"), m_owner, &QWidget::showNormal)->setEnabled(m_owner->isMaximized());
        if (m_minimize)
            menu.addAction(tr("Minimize"), m_owner, &QWidget::showMinimized);
        menu.addAction(tr("Maximize"), m_owner, &QWidget::showMaximized)->setEnabled(!m_owner->isMaximized());
        menu.addSeparator();
    }
    menu.addAction(tr("Close"), QKeySequence(Qt::ALT | Qt::Key_F4), m_owner, &QWidget::close);
    menu.exec(position);
}
#endif
