#include "help.h"

#include <QAbstractButton>
#include <QAbstractItemView>
#include <QApplication>
#include <QBasicTimer>
#include <QComboBox>
#include <QGroupBox>
#include <QHelpEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPointer>
#include <QScreen>
#include <QSvgRenderer>
#include <QTimerEvent>
#include <QToolTip>

namespace {
// Qt delivers ordinary tooltips and help cards through the same event.
// The delayed combo-box previews also need to respect this preference.
class ToolTipBlocker final : public QObject
{
public:
    using QObject::QObject;
    bool eventFilter(QObject *, QEvent *event) override
    {
        return event->type() == QEvent::ToolTip;
    }
};
QPointer<ToolTipBlocker> blocker;

class HelpCard final : public QWidget
{
    Q_OBJECT
public:
    explicit HelpCard(QWidget *parent)
        : QWidget(parent, Qt::ToolTip | Qt::FramelessWindowHint | Qt::WindowTransparentForInput)
    {
        setAttribute(Qt::WA_ShowWithoutActivating);
        setAttribute(Qt::WA_TranslucentBackground);
        setAttribute(Qt::WA_TransparentForMouseEvents);
        connect(qApp, &QApplication::applicationStateChanged, this, &QWidget::hide);
    }

    void present(const QRect &anchor, Help::Content content);
    QPointer<QObject> owner;

private:
    void paintEvent(QPaintEvent *) override;
    Help::Content m_text;
    QFont m_font;
    QSvgRenderer m_svg;
    QRect m_header, m_meaning, m_drawing, m_caption, m_next;
};

void HelpCard::present(const QRect &anchor, Help::Content content)
{
    m_text = std::move(content);
    m_font = QApplication::font();
    const QFontMetrics fm(m_font);
    auto *display = QGuiApplication::screenAt(anchor.center());
    const QRect bounds = (display ? display : screen())->availableGeometry().adjusted(6, 6, -6, -6);
    const int width = qMin(qBound(334, 21 * fm.height(), 428), bounds.width() - 32);
    const auto textHeight = [&](const QString &text, int indent = 0) {
        return fm.boundingRect(0, 0, width - indent, 0, Qt::TextWordWrap, text).height();
    };

    m_header = QRect(16, 14, width, fm.height() + 8);
    m_meaning = QRect(16, m_header.bottom() + 10, width, textHeight(m_text.meaning));
    int y = m_meaning.bottom() + 13;
    m_drawing = {};
    if (!m_text.svg.isEmpty() && m_svg.load(m_text.svg)) {
        const auto box = m_svg.viewBoxF();
        const int h = qRound(width * box.height() / box.width());
        m_drawing = QRect(16, y, width, h);
        y += h + 12;
    }
    if (!m_text.caption.isEmpty()) {
        const int h = fm.boundingRect(0, 0, width, 0, Qt::TextWrapAnywhere, m_text.caption).height();
        m_caption = QRect(16, y - 6, width, h);
        y = m_caption.bottom() + 12;
    }
    m_next = QRect(38, y, width - 22, textHeight(m_text.next, 22));
    const QSize size(width + 32, m_next.bottom() + 16);
    const int right = anchor.right() + 12;
    const int left = anchor.left() - size.width() - 12;
    const QRect windowBounds = parentWidget()->window()->geometry().intersected(bounds);
    const bool preferLeft = right + size.width() > windowBounds.right() && left >= windowBounds.left();
    int x = preferLeft || right + size.width() > bounds.right() ? left : right;
    y = anchor.center().y() - size.height() / 2;
    if (x < bounds.left()) {
        x = anchor.center().x() - size.width() / 2;
        y = anchor.bottom() + 8 + size.height() <= bounds.bottom()
                ? anchor.bottom() + 8 : anchor.top() - size.height() - 8;
    }
    const auto vertical = windowBounds.height() >= size.height() && windowBounds.contains(anchor.center())
            ? windowBounds : bounds;
    setGeometry(QRect(QPoint(qBound(bounds.left(), x, bounds.right() - size.width() + 1),
                             qBound(vertical.top(), y, qMax(vertical.top(), vertical.bottom() - size.height() + 1))), size));
    update();
    show();
}

void HelpCard::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const auto pal = QApplication::palette();
    const auto accent = pal.link().color();
    painter.setBrush(pal.base());
    painter.setPen(pal.mid().color());
    painter.drawRoundedRect(QRectF(rect()).adjusted(.5, .5, -.5, -.5), 10, 10);

    QFont bold = m_font;
    bold.setWeight(QFont::DemiBold);
    painter.setFont(bold);
    if (!m_text.badge.isEmpty()) {
        const QRect badge(m_header.topLeft(), QSize(52, m_header.height()));
        QColor tint = accent;
        tint.setAlpha(30);
        painter.setPen(Qt::NoPen);
        painter.setBrush(tint);
        painter.drawRoundedRect(badge, 6, 6);
        painter.setPen(accent);
        painter.drawText(badge, Qt::AlignCenter, m_text.badge);
    }
    bold.setPointSizeF(bold.pointSizeF() + 1);
    painter.setFont(bold);
    painter.setPen(pal.text().color());
    const QRect title = m_header.adjusted(m_text.badge.isEmpty() ? 0 : 63, 0, 0, 0);
    painter.drawText(title, Qt::AlignVCenter, painter.fontMetrics().elidedText(m_text.title, Qt::ElideMiddle, title.width()));
    painter.setFont(m_font);
    painter.drawText(m_meaning, Qt::TextWordWrap, m_text.meaning);

    if (!m_drawing.isEmpty()) {
        painter.setPen(Qt::NoPen);
        painter.setBrush(pal.window().color().lightness() < 128 ? pal.window().color() : QColor("#101724"));
        painter.drawRoundedRect(m_drawing, 7, 7);
        m_svg.render(&painter, m_drawing);
    }
    if (!m_text.caption.isEmpty()) {
        painter.setPen(pal.placeholderText().color());
        painter.drawText(m_caption, Qt::TextWrapAnywhere | Qt::AlignCenter, m_text.caption);
    }
    painter.setPen(QPen(accent, 1.8, Qt::SolidLine, Qt::RoundCap));
    const QPoint tip(29, m_next.y() + QFontMetrics(m_font).height() / 2);
    painter.drawLine(tip - QPoint(11, 0), tip);
    painter.drawLine(tip - QPoint(4, 4), tip);
    painter.drawLine(tip - QPoint(4, -4), tip);
    painter.setPen(pal.placeholderText().color());
    painter.drawText(m_next, Qt::TextWordWrap, m_text.next);
}

// All controls in the same window share one card, even when a group title
// and its children receive tooltip events without an intervening Leave.
class HelpFilter final : public QObject
{
public:
    HelpFilter(QWidget *widget, std::function<Help::Content(int)> content, QComboBox *popup = nullptr)
        : QObject(widget), target(widget), describe(std::move(content)), combo(popup)
    {
        target->installEventFilter(this);
        if (!combo)
            return;
        auto *viewport = combo->view()->viewport();
        viewport->installEventFilter(this);
        connect(combo, &QComboBox::currentIndexChanged, this, [this] { dismiss(); });
    }

private:
    void dismiss()
    {
        preview.stop();
        if (card && card->owner == this)
            card->hide();
    }

    void present(int row, QWidget *origin, const QRect &area)
    {
        preview.stop();
        if (area.isEmpty() || (combo && (row < 0 || row >= combo->count()))) {
            dismiss();
            return;
        }
        if (card && card->owner == this && card->isVisible() && row == currentRow && origin == currentOrigin)
            return;
        QToolTip::hideText();
        auto *window = target->window();
        if (!card || card->parentWidget() != window) {
            card = window->findChild<HelpCard *>({}, Qt::FindDirectChildrenOnly);
            if (!card)
                card = new HelpCard(window);
        }
        card->owner = this;
        currentRow = row;
        currentOrigin = origin;
        card->present(QRect(origin->mapToGlobal(area.topLeft()), area.size()), describe(row));
    }

    void previewAt(const QPoint &pos)
    {
        if (blocker)
            return;
        auto *view = combo->view();
        if (!view->isVisible())
            return;
        const auto index = view->indexAt(pos);
        present(index.row(), view->viewport(), view->visualRect(index).intersected(view->viewport()->rect()));
    }

    void timerEvent(QTimerEvent *) override
    {
        preview.stop();
        previewAt(lastPos);
    }

    bool eventFilter(QObject *watched, QEvent *event) override
    {
        const bool list = watched != target;
        switch (event->type()) {
        case QEvent::ToolTip:
            if (QApplication::mouseButtons() != Qt::NoButton)
                return true;
            if (list)
                previewAt(static_cast<QHelpEvent *>(event)->pos());
            else if (!combo || !combo->view()->isVisible()) {
                QRect area = target->rect();
                if (qobject_cast<QGroupBox *>(target)) {
                    area.setHeight(target->fontMetrics().height() + 16);
                    if (!area.contains(static_cast<QHelpEvent *>(event)->pos()))
                        return false;
                }
                present(combo ? combo->currentIndex() : 0, target, area);
            }
            return true;
        case QEvent::MouseMove:
            if (list && !blocker) {
                lastPos = static_cast<QMouseEvent *>(event)->position().toPoint();
                if (card && card->owner == this && card->isVisible())
                    previewAt(lastPos);
                else
                    preview.start(450, this);
            }
            break;
        case QEvent::Leave:
        case QEvent::Hide:
        case QEvent::MouseButtonPress:
        case QEvent::Wheel:
        case QEvent::KeyPress:
        case QEvent::WindowDeactivate:
        case QEvent::LanguageChange:
            dismiss();
            break;
        default:
            break;
        }
        return false;
    }

    QWidget *target;
    std::function<Help::Content(int)> describe;
    QComboBox *combo;
    QPointer<HelpCard> card;
    QBasicTimer preview;
    QPoint lastPos;
    int currentRow = -1;
    QWidget *currentOrigin = nullptr;
};
} // namespace

void Help::setToolTipsEnabled(bool enabled)
{
    if (enabled) {
        delete blocker.data();
    } else if (!blocker) {
        blocker = new ToolTipBlocker(qApp);
        qApp->installEventFilter(blocker);
        QToolTip::hideText();
        for (auto *window : QApplication::topLevelWidgets()) {
            if (auto *card = qobject_cast<HelpCard *>(window))
                card->hide();
        }
    }
}

void Help::attach(Topic topic, std::initializer_list<QWidget *> targets)
{
    for (auto *target : targets)
        new HelpFilter(target, [topic, target](int) {
            auto content = describe(topic);
            if (qobject_cast<QComboBox *>(target) && !target->toolTip().isEmpty())
                content.caption = target->toolTip();
            if (topic == Topic::ResetCurve && !target->toolTip().isEmpty())
                content.title = target->toolTip();
            if (auto *button = qobject_cast<QAbstractButton *>(target); button && !button->shortcut().isEmpty())
                content.title += "  ·  " + button->shortcut().toString(QKeySequence::NativeText);
            return content;
        });
}

void Help::options(QComboBox *combo, std::function<Content(int)> content)
{
    new HelpFilter(combo, std::move(content), combo);
}

void Help::choices(QComboBox *combo, std::initializer_list<Topic> topics)
{
    options(combo, [combo, items = QList<Topic>(topics)](int row) {
        auto content = describe(items.value(row, items.first()));
        content.title = combo->itemText(row);
        return content;
    });
}

#include "help.moc"
