#include "ledrgb.h"
#include "common_types.h"

#include <QPainter>
#include <iterator>

namespace {
const QColor spectrum[] = {
    {255, 0, 0}, {255, 165, 0}, {255, 255, 0}, {0, 255, 0},
    {0, 255, 255}, {0, 0, 255}, {255, 0, 255}
};
constexpr int colorCount = std::size(spectrum);
}

LedStripDelegate::LedStripDelegate(const LedStrip &leds, QObject *parent)
    : QStyledItemDelegate(parent), m_leds(leds)
{
}

QSize LedStripDelegate::sizeHint(const QStyleOptionViewItem &option, const QModelIndex &) const
{
    return QSize(44, 44 + option.fontMetrics.height());
}

void LedStripDelegate::setPreview(int effect, int brightness, int count)
{
    if (m_effect != effect || m_count != count)
        m_frame = effect == WS2812B_RAINBOW ? count : 0;
    m_effect = effect;
    m_count = count;
    m_brightness = brightness;
    // Use the same seven stops and one-LED shift per tick as EvilRacing.
    // Even a single LED should have a visible fade between full colours.
    m_stepsPerColor = qMax(5, count / 2 + 1);
}

void LedStripDelegate::advanceFrame()
{
    const int period = m_effect == WS2812B_FLOW ? m_count : colorCount * m_stepsPerColor;
    if (period > 0)
        m_frame = (m_frame + 1) % period;
}

void LedStripDelegate::resetFlow()
{
    if (m_effect == WS2812B_FLOW)
        m_frame = 0;
}

QColor LedStripDelegate::rainbowColor(int row) const
{
    // Each LED shows the preceding LED's colour from one tick earlier.
    // Deriving it from the phase keeps the strip full without editing saved RGB.
    const int period = colorCount * m_stepsPerColor;
    const int phase = (m_frame - row + period) % period;
    const int stop = phase / m_stepsPerColor;
    const auto &from = spectrum[stop];
    const auto &to = spectrum[(stop + 1) % colorCount];
    const qreal fraction = qreal(phase % m_stepsPerColor) / m_stepsPerColor;
    const auto fade = [this, fraction](int a, int b) {
        return qRound((a + (b - a) * fraction) * m_brightness / 255);
    };
    return QColor(fade(from.red(), to.red()), fade(from.green(), to.green()), fade(from.blue(), to.blue()));
}

void LedStripDelegate::paint(QPainter *p, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    const LedRGB &led = m_leds[index.row()];
    const auto &palette = option.palette;
    const bool dark = palette.window().color().lightness() < 128;
    const bool rainbow = m_effect == WS2812B_RAINBOW;
    const bool editable = option.state.testFlag(QStyle::State_Enabled) && !rainbow;
    const bool selected = editable && option.state.testFlag(QStyle::State_Selected);
    const bool hover = editable && option.state.testFlag(QStyle::State_MouseOver);
    const QColor accent = palette.link().color();
    const QRectF tile(option.rect.center().x() - 15, option.rect.top() + 4, 32, 32);
    const auto center = tile.center();

    // Flow moves only the colours. Selection and button bindings stay on their physical LEDs.
    QColor color = led.color;
    if (rainbow)
        color = rainbowColor(index.row());
    else if (m_effect == WS2812B_FLOW && m_count > 1)
        color = m_leds[(index.row() + m_count - m_frame) % m_count].color;
    p->save();
    p->setRenderHint(QPainter::Antialiasing);
    p->setPen(Qt::NoPen);
    p->setBrush(dark ? QColor("#243249") : QColor("#dae4f1"));
    p->drawRoundedRect(tile, 6, 6);
    if (selected || hover) {
        p->setBrush(Qt::NoBrush);
        p->setPen(QPen(selected ? accent : palette.placeholderText().color(), selected ? 2 : 1));
        p->drawRoundedRect(tile, 6, 6);
    }

    const bool linked = led.button > 0;
    const bool active = !linked || led.pressed != led.inverted;
    p->setPen(Qt::NoPen);
    p->setBrush(color);
    if (!active && !rainbow)
        p->setOpacity(0.5);
    p->drawEllipse(center, 10, 10);
    p->setOpacity(1);
    if (linked) {
        QFont badge = option.font;
        badge.setBold(true);
        badge.setPixelSize(10);
        p->setFont(badge);
        p->setPen(qGray(color.rgb()) > 145 && (active || rainbow) ? Qt::black : Qt::white);
        p->drawText(tile, Qt::AlignCenter, QString::number(led.button));
    }

    p->setFont(option.font);
    p->setPen(selected ? accent : palette.text().color());
    p->drawText(option.rect.adjusted(0, 39, 0, -2), Qt::AlignCenter, index.data().toString());
    p->restore();
}
