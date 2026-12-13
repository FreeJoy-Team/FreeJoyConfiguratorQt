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
}

void PinsBluePill::paintEvent(QPaintEvent *)
{
    const QRect area = ui->boardArea->geometry();
    if (area.isEmpty())
        return;

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.translate(area.topLeft());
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
