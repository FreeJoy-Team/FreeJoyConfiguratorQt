#include "pinsbluepill.h"
#include "ui_pinsbluepill.h"

#include <QPainter>
#include <QPainterPath>

namespace {
// Design coordinates for the PCB. Pin centres come from the live form below.
constexpr int boardWidth = 210;
constexpr int boardHeight = 600;
const QColor silk("#dbf5ff");
const QColor shadow(3, 12, 27, 140);

QBrush metal(qreal x, qreal y, qreal w, qreal h)
{
    QLinearGradient g(x, y, x + w, y + h);
    g.setColorAt(0, QColor("#687b90"));
    g.setColorAt(.09, QColor("#c0ceda"));
    g.setColorAt(.28, QColor("#edf4fb"));
    g.setColorAt(.72, QColor("#9cacbf"));
    g.setColorAt(.94, QColor("#d7e1ea"));
    g.setColorAt(1, QColor("#8194a9"));
    return g;
}

void mark(QPainter &p, QRectF area, const QString &text, int size, QColor color = silk)
{
    auto font = p.font();
    font.setPixelSize(size);
    font.setWeight(QFont::DemiBold);
    p.setFont(font);
    p.setPen(color);
    p.drawText(area, Qt::AlignCenter, text);
}

void box(QPainter &p, QRectF rect, qreal radius, QBrush fill, QColor line = Qt::transparent)
{
    p.setPen(line.alpha() ? QPen(line, 1) : QPen(Qt::NoPen));
    p.setBrush(fill);
    p.drawRoundedRect(rect, radius, radius);
}

void drawUsb(QPainter &p)
{
    box(p, {68, 3, 76, 52}, 4, shadow);
    for (int i = 0; i < 5; ++i)
        p.fillRect(90 + i * 7, 48, 3, 10, QColor("#e6bc6c"));
    box(p, {68, 0, 74, 51}, 3, metal(68, 0, 74, 0), QColor("#4e6072"));
    box(p, {65, 0, 80, 7}, 2, metal(0, 0, 0, 7));
    p.fillRect(68, 7, 74, 2, shadow);
    for (int x : {79, 125}) {
        box(p, QRectF(x, 15, 6, 16), 1, QColor("#243343"));
        p.fillRect(x, 15, 6, 6, QColor("#728195"));
        p.fillRect(x, 43, 6, 8, shadow);
    }
    mark(p, {87, 15, 36, 20}, "USB", 10, QColor("#516479"));
}

void drawBootAndReset(QPainter &p)
{
    mark(p, {49, 79, 46, 18}, "RESET", 10);
    box(p, {52, 101, 42, 63}, 4, shadow);
    box(p, {51, 99, 42, 62}, 4, metal(51, 99, 42, 0));
    box(p, {56, 106, 32, 48}, 3, QColor("#39445a"));
    box(p, {59, 108, 26, 42}, 4, metal(0, 108, 0, 42));
    mark(p, {102, 63, 54, 17}, "BOOT", 10);
    box(p, {104, 83, 50, 93}, 3, QColor("#0b192c"), silk);
    for (int x : {109, 132}) {
        box(p, QRectF(x, 89, 17, 54), 2, QColor("#d58a15"));
        box(p, QRectF(x + 1, 89, 15, 51), 2, QColor("#ffcf46"), QColor("#ffe989"));
        p.fillRect(x + 3, 96, 11, 37, QColor("#f4ac21"));
        for (int y : {97, 124, 153})
            p.fillRect(x + 5, y, 7, 8, metal(x + 5, y, 7, 8));
    }
    mark(p, {103, 176, 52, 15}, "0      1", 10);
    for (int y : {111, 143})
        for (int x : {49, 90})
            p.fillRect(x, y, 5, 6, metal(0, y, 0, 6));
}

void drawProcessor(QPainter &p)
{
    p.save();
    p.translate(105, 302);
    p.scale(.96, .96);
    p.rotate(-45);
    for (int side = 0; side < 4; ++side) {
        for (int i = 0; i < 12; ++i) {
            const qreal x = -32 + i * 5.6;
            p.fillRect(QRectF(x, 35, 3.2, 13), metal(0, 35, 0, 13));
        }
        p.rotate(90);
    }
    box(p, {-36, -36, 73, 74}, 3, QColor("#080f19"));
    QLinearGradient chip(-36, -36, 36, 36);
    chip.setColorAt(0, QColor("#384251"));
    chip.setColorAt(1, QColor("#121923"));
    box(p, {-36, -36, 72, 72}, 3, chip, QColor("#0b111c"));
    box(p, {-30, -30, 6, 6}, 3, shadow, QColor("#4a5460"));
    mark(p, {-36, -20, 72, 21}, "STM32", 14);
    mark(p, {-36, 0, 72, 15}, "F103C8T6", 10, QColor("#afbfce"));
    p.restore();
}

void drawLowerBoard(QPainter &p)
{
    box(p, {53, 400, 106, 53}, 26, shadow);
    box(p, {52, 397, 106, 52}, 26, metal(0, 397, 0, 52), silk);
    box(p, {56, 401, 98, 44}, 22, metal(56, 401, 85, 44), QColor("#617284"));
    mark(p, {62, 410, 86, 24}, "8.000", 12, QColor("#526378"));
    box(p, {66, 458, 78, 22}, 2, QColor("#15212f"), silk);
    box(p, {70, 461, 70, 16}, 8, QColor("#2c3643"));
    for (int x : {70, 140}) {
        box(p, QRectF(x - 10, 494, 20, 12), 2, metal(x - 10, 494, 20, 0));
        box(p, QRectF(x - 6, 494, 12, 12), 2, x == 70 ? QColor("#42dcaf") : QColor("#ff657e"));
        p.fillRect(x - 4, 495, 8, 2, QColor(255,255,255,150));
    }
    mark(p, {49, 507, 42, 15}, "PC13", 10);
    mark(p, {119, 507, 42, 15}, "PWR", 10);
    const char *names[] = {"3V3", "SWD", "SWC", "GND"};
    for (int i = 0; i < 4; ++i) {
        const int x = 53 + 26 * i;
        box(p, QRectF(x, 537, 26, 26), 4, QColor("#101926"), QColor("#354658"));
        p.fillRect(x + 9, 546, 8, 8, QColor("#efc677"));
        p.fillRect(x + 10, 547, 5, 5, QColor("#fff2c2"));
        mark(p, QRectF(x, 565, 26, 18), names[i], 10);
    }
}

namespace plus {
// WeAct BluePill Plus V1.1. Part positions follow WeAct's board render.
constexpr int boardWidth = 816;
constexpr int boardHeight = 2000;
const QColor capacitor("#c39a62");
const QColor resistor("#1d2b37");

QBrush gold(QRectF r)
{
    QLinearGradient g(r.topLeft(), r.bottomRight());
    g.setColorAt(0, QColor("#fff0b0"));
    g.setColorAt(.45, QColor("#e8bf62"));
    g.setColorAt(1, QColor("#c78d36"));
    return g;
}

void pads(QPainter &p, std::initializer_list<QRectF> rects)
{
    for (const auto &r : rects)
        box(p, r, 5, gold(r));
}

void ring(QPainter &p, QPointF c, qreal radius, bool square)
{
    const QRectF r(c.x() - radius, c.y() - radius, radius * 2, radius * 2);
    box(p, r, square ? 6 : radius, gold(r));
    p.setBrush(QColor("#0a1422"));
    p.drawEllipse(c, radius * .56, radius * .56);
}

//! Silkscreen that reads from top to bottom, starting at the given point
void sideMark(QPainter &p, qreal x, qreal y, const QString &text, int size, Qt::Alignment align = Qt::AlignLeft)
{
    auto font = p.font();
    font.setPixelSize(size);
    font.setWeight(QFont::DemiBold);
    p.setFont(font);
    p.setPen(silk);
    p.save();
    p.translate(x, y);
    p.rotate(90);
    p.drawText(QRectF(align == Qt::AlignHCenter ? -150 : 0, -40, 300, 80), align | Qt::AlignVCenter, text);
    p.restore();
}

void chipPart(QPainter &p, qreal x, qreal y, qreal angle, QColor body)
{
    p.save();
    p.translate(x, y);
    p.rotate(angle);
    box(p, {-29, -11, 60, 27}, 4, shadow);
    box(p, {-29, -13, 58, 26}, 4, metal(-29, -13, 58, 26));
    p.fillRect(QRectF(-15, -13, 30, 26), body);
    p.fillRect(QRectF(-15, -13, 30, 5), QColor(255, 255, 255, 45));
    p.restore();
}

void transistor(QPainter &p, QRectF body, QRectF top, QRectF left, QRectF right)
{
    pads(p, {top, left, right});
    box(p, body.translated(4, 6), 6, shadow);
    QLinearGradient g(body.topLeft(), body.bottomLeft());
    g.setColorAt(0, QColor("#384251"));
    g.setColorAt(1, QColor("#0f151e"));
    box(p, body, 6, g);
}

void button(QPainter &p, qreal x, qreal y)
{
    pads(p, {{x + 6, y - 28, 34, 36}, {x + 95, y - 28, 34, 36}, {x + 6, y + 166, 34, 36}, {x + 95, y + 166, 34, 36}});
    box(p, {x + 4, y + 8, 136, 174}, 10, shadow);
    box(p, {x, y, 135, 173}, 10, metal(x, y, 135, 173));
    box(p, {x + 14, y + 14, 107, 145}, 12, QColor("#b9c6d5"));
    QLinearGradient g(x, y + 26, x, y + 146);
    g.setColorAt(0, QColor("#4a5667"));
    g.setColorAt(1, QColor("#1a222d"));
    box(p, {x + 25, y + 28, 85, 117}, 42, g, QColor("#0b111c"));
}

void led(QPainter &p, qreal x, qreal y, QColor color)
{
    box(p, {x - 17, y - 42, 34, 84}, 5, metal(x - 17, y - 42, 34, 84));
    box(p, {x - 17, y - 25, 34, 50}, 3, color);
    p.fillRect(QRectF(x - 11, y - 20, 8, 36), QColor(255, 255, 255, 110));
    p.setPen(QPen(silk, 9, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(QPointF(x - 11, y - 66), QPointF(x + 11, y - 66));
}

void drawTraces(QPainter &p)
{
    p.setBrush(Qt::NoBrush);
    // the outer two stop short of the BOOT0, NRST, PWR and PB2 legends
    p.setPen(QPen(QColor(119, 207, 240, 38), 5));
    for (int sign : {-1, 1}) {
        for (int i = 0; i < 6; ++i) {
            const qreal x = 408 + sign * (205 - 17 * i);
            const qreal inner = 408 + sign * (150 - 17 * i);
            QPainterPath upper;
            upper.moveTo(x, i < 2 ? 700 : 330 + 30 * i);
            upper.lineTo(x, 780 - 12 * i);
            upper.lineTo(inner, 835 - 12 * i);
            upper.lineTo(inner, 900);
            p.drawPath(upper);
            QPainterPath lower;
            lower.moveTo(inner, 1150);
            lower.lineTo(inner, 1225 + 12 * i);
            lower.lineTo(x, 1280 + 12 * i);
            lower.lineTo(x, i < 2 ? 1420 : 1720 - 30 * i);
            p.drawPath(lower);
        }
    }
}

void drawUsb(QPainter &p)
{
    pads(p, {{214, 62, 40, 74}, {564, 62, 40, 74}, {214, 220, 40, 86}, {564, 220, 40, 86}});
    for (int i = 0; i < 12; ++i)
        pads(p, {QRectF(272 + i * 23, 276, i % 11 ? 15 : 20, 46)});
    box(p, {238, 0, 354, 292}, 14, shadow);
    box(p, {233, -20, 352, 302}, 14, metal(233, 0, 352, 0), QColor("#4e6072"));
    p.fillRect(QRectF(233, 0, 352, 16), shadow);
    for (int x : {290, 452}) {
        box(p, QRectF(x, 200, 78, 82), 8, QColor("#8b9bae"));
        box(p, QRectF(x + 12, 226, 54, 56), 6, QColor("#243343"));
    }
    mark(p, {309, 75, 200, 70}, "USB-C", 40, QColor("#516479"));
}

void drawProcessor(QPainter &p)
{
    p.save();
    p.translate(411, 1030);
    p.rotate(-45);
    for (int side = 0; side < 4; ++side) {
        for (int i = 0; i < 12; ++i) {
            const QRectF pad(-116 + i * 19.6, 128, 13, 46);
            box(p, pad, 4, gold(pad));
            p.fillRect(pad.adjusted(2, 0, -2, -12), metal(0, 128, 0, 34));
        }
        p.rotate(90);
    }
    box(p, {-132, -132, 276, 276}, 10, shadow);
    QLinearGradient chip(-136, -136, 136, 136);
    chip.setColorAt(0, QColor("#414b5a"));
    chip.setColorAt(1, QColor("#161e29"));
    box(p, {-136, -136, 272, 272}, 8, chip, QColor("#0b111c"));
    box(p, {-118, 94, 24, 24}, 12, silk);
    mark(p, {-136, -62, 272, 70}, "STM32", 58);
    mark(p, {-136, 8, 272, 50}, "F103CBT6", 38, QColor("#afbfce"));
    p.restore();
    box(p, {401, 1235, 20, 20}, 10, silk);
}

void drawParts(QPainter &p)
{
    // USB power: regulator and diode
    transistor(p, {388, 380, 113, 52}, {424, 342, 41, 44}, {387, 426, 41, 46}, {461, 426, 41, 46});
    p.setPen(QPen(silk, 6));
    p.drawLine(391, 377, 391, 362);
    p.drawLine(391, 362, 413, 362);
    p.drawLine(498, 377, 498, 362);
    p.drawLine(498, 362, 476, 362);
    pads(p, {{586, 328, 37, 36}, {586, 408, 37, 36}});
    box(p, {580, 352, 49, 68}, 3, resistor, silk);
    p.fillRect(QRectF(580, 400, 49, 18), silk);

    for (QPointF c : {QPointF(296, 380), QPointF(331, 380), QPointF(363, 440), QPointF(357, 754), QPointF(396, 754),
                      QPointF(603, 1230), QPointF(431, 1516)})
        chipPart(p, c.x(), c.y(), 90, resistor);
    for (QPointF c : {QPointF(524, 384), QPointF(555, 440)})
        chipPart(p, c.x(), c.y(), 90, capacitor);
    for (QPointF c : {QPointF(450, 739), QPointF(220, 1703), QPointF(596, 1703)})
        chipPart(p, c.x(), c.y(), 0, resistor);
    for (QPointF c : {QPointF(450, 772), QPointF(527, 739), QPointF(473, 1306), QPointF(540, 1306), QPointF(318, 1336),
                      QPointF(391, 1336), QPointF(501, 1529)})
        chipPart(p, c.x(), c.y(), 0, capacitor);
    chipPart(p, 193, 936, -45, capacitor);
    chipPart(p, 588, 1167, -45, capacitor);
    chipPart(p, 332, 1269, 45, capacitor);

    button(p, 251, 505);
    button(p, 433, 505);
    sideMark(p, 203, 592, "BOOT0", 46, Qt::AlignHCenter);
    sideMark(p, 611, 592, "NRST", 46, Qt::AlignHCenter);

    // crystals
    pads(p, {{285, 1361, 30, 74}, {395, 1361, 30, 74}});
    box(p, {301, 1372, 116, 60}, 6, shadow);
    box(p, {297, 1368, 116, 57}, 6, metal(297, 1368, 116, 57), QColor("#617284"));
    pads(p, {{440, 1328, 46, 42}, {536, 1328, 46, 42}, {440, 1406, 46, 42}, {536, 1406, 46, 42}});
    box(p, {447, 1340, 128, 96}, 10, QColor("#15212f"));
    box(p, {453, 1346, 116, 84}, 14, metal(453, 1346, 116, 84), QColor("#617284"));
    mark(p, {453, 1346, 116, 84}, "8.000", 32, QColor("#526378"));

    // user button and LEDs
    mark(p, {260, 1440, 140, 54}, "KEY", 46);
    button(p, 265, 1520);
    transistor(p, {425, 1590, 121, 56}, {470, 1550, 28, 44}, {433, 1642, 28, 44}, {508, 1642, 28, 44});
    led(p, 215, 1638, QColor("#ff657e"));
    led(p, 603, 1638, QColor("#ff657e"));
    sideMark(p, 213, 1492, "PWR", 46, Qt::AlignHCenter);
    sideMark(p, 603, 1504, "PB2", 46, Qt::AlignHCenter);
}

void drawDebugHeader(QPainter &p)
{
    p.fillRect(QRectF(307, 1751, 206, 94), silk);
    const char *names[] = {"SW", "3V3", "DIO", "SCK", "GND"};
    for (int i = 0; i < 4; ++i) {
        const qreal x = 260 + i * 100;
        ring(p, {x, 1799}, i == 0 || i == 3 ? 34 : 32, i == 0);
        p.setPen(QPen(silk, 7));
        p.setBrush(Qt::NoBrush);
        const QPointF outline[] = {QPointF(x - 19, 1858), QPointF(x - 19, 1960), QPointF(x, 1978),
                                   QPointF(x + 19, 1960), QPointF(x + 19, 1858)};
        p.drawPolyline(outline, 5);
    }
    for (int i = 0; i < 5; ++i)
        sideMark(p, 208 + i * 101, 1858, names[i], 44);
}
}
}

void PinsBluePill::paintEvent(QPaintEvent *)
{
    const QRect area = ui->boardArea->geometry();
    if (area.isEmpty())
        return;

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.translate(area.topLeft());
    if (m_variant == Variant::BluePillPlus)
        paintBluePillPlus(p, area);
    else
        paintBluePill(p, area);
}

void PinsBluePill::paintBluePill(QPainter &p, const QRect &area)
{
    p.scale(qreal(area.width()) / boardWidth, qreal(area.height()) / boardHeight);
    QLinearGradient mask(0, 0, boardWidth, boardHeight);
    mask.setColorAt(0, QColor("#165589"));
    mask.setColorAt(.45, QColor("#123c68"));
    mask.setColorAt(1, QColor("#092843"));
    box(p, {1, 1, 208, 598}, 8, mask, QColor("#397aac"));
    // Copper runs under the solder mask, outside the two columns of legends.
    for (int sign : {-1, 1}) {
        for (int i = 0; i < 4; ++i) {
            const int x = 105 + sign * (15 + 4 * i);
            const int end = x + sign * 18;
            p.setPen(QPen(QColor(119, 207, 240, 38), 1.4));
            p.drawLine(x, 58, x, 232 - 4 * i);
            p.drawLine(x, 232 - 4 * i, end, 250 - 4 * i);
            p.drawLine(end, 250 - 4 * i, end, 356 + 4 * i);
            p.drawLine(end, 356 + 4 * i, x, 374 + 4 * i);
            p.drawLine(x, 374 + 4 * i, x, 545);
        }
    }

    for (bool left : {true, false}) {
        auto *grid = left ? ui->layoutG_pinsLeft : ui->layoutG_pinsRight;
        const int x = left ? 14 : 196;
        box(p, QRectF(x - 11, 5, 22, 590), 6, shadow, QColor("#5188ae"));
        for (int i = 0; i < grid->rowCount(); ++i) {
            auto *item = grid->itemAtPosition(i, left ? 1 : 0);
            auto *label = item ? qobject_cast<QLabel *>(item->widget()) : nullptr;
            if (!label)
                continue;
            const qreal y = (label->geometry().center().y() - area.y() + .5) * boardHeight / area.height();
            const int sign = left ? 1 : -1;
            const int dy = i < 10 ? 1 : -1;
            p.setPen(QPen(QColor(84, 184, 231, 66), 1.4));
            QPainterPath trace;
            trace.moveTo(x + 11 * sign, y + dy * 10);
            trace.lineTo(x + 34 * sign, y + dy * 10);
            trace.lineTo(x + 58 * sign, y + dy * 34);
            trace.lineTo(x + 58 * sign, y + dy * 59);
            p.setBrush(Qt::NoBrush);
            p.drawPath(trace);
            p.setBrush(QColor("#0d2943"));
            p.drawEllipse(trace.currentPosition(), 2.1, 2.1);

            QLinearGradient ring(x - 7, y - 7, x + 7, y + 7);
            ring.setColorAt(0, QColor("#fff0b0"));
            ring.setColorAt(1, QColor("#c78d36"));
            box(p, {x - 7.5, y - 7.5, 15, 15}, i == 0 ? 2 : 7.5, ring);
            box(p, {x - 4.5, y - 4.5, 9, 9}, 4.5, QColor("#0a1422"));
            mark(p, QRectF(left ? 26 : 158, y - 10, 26, 20), label->text(), 11);
        }
    }

    drawUsb(p);
    drawBootAndReset(p);
    for (int y : {199, 215, 381}) {
        for (int x : {60, 85, 110, 135}) {
            p.fillRect(x, y, 15, 7, metal(x, y, 15, 0));
            p.fillRect(x + 3, y, 9, 7, y == 215 ? QColor("#b69976") : QColor("#1d2b37"));
        }
    }
    for (int x : {56, 144}) {
        for (int y : {239, 264, 333, 358}) {
            p.fillRect(x, y, 9, 15, metal(0, y, 0, 15));
            p.fillRect(x, y + 3, 9, 9, QColor("#b39573"));
        }
    }
    drawProcessor(p);
    drawLowerBoard(p);
}

void PinsBluePill::paintBluePillPlus(QPainter &p, const QRect &area)
{
    p.scale(qreal(area.width()) / plus::boardWidth, qreal(area.height()) / plus::boardHeight);
    QLinearGradient mask(0, 0, plus::boardWidth, plus::boardHeight);
    mask.setColorAt(0, QColor("#1b5a92"));
    mask.setColorAt(.45, QColor("#164472"));
    mask.setColorAt(1, QColor("#0d3050"));
    box(p, {3, 3, 810, 1994}, 27, mask);
    p.setPen(QPen(QColor("#397aac"), 4));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(QRectF(3, 3, 810, 1994), 27, 27);
    plus::drawTraces(p);

    // The legends are printed outside the pins on this board.
    for (bool left : {true, false}) {
        auto *grid = left ? ui->layoutG_pinsLeft : ui->layoutG_pinsRight;
        const int x = left ? 114 : 702;
        p.setPen(QPen(silk, 9, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(left ? 161 : 655, 14, left ? 161 : 655, 1986);
        for (int i = 0; i < grid->rowCount(); ++i) {
            auto *item = grid->itemAtPosition(i, left ? 1 : 0);
            auto *label = item ? qobject_cast<QLabel *>(item->widget()) : nullptr;
            if (!label)
                continue;
            const qreal y = (label->geometry().center().y() - area.y() + .5) * plus::boardHeight / area.height();
            plus::ring(p, {qreal(x), y}, 34, i == 0);

            QString text = label->text();
            if (text == "GND")
                text = "G";
            else if (text == "3.3V")
                text = "3V3";
            else if (text == "RST")
                text = "R";
            mark(p, QRectF(left ? 2 : 738, y - 30, 76, 60), text, 35);
        }
    }

    plus::drawUsb(p);
    plus::drawParts(p);
    plus::drawProcessor(p);
    plus::drawDebugHeader(p);
}
