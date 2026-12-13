#include "help.h"
#include <QStringList>

namespace {
using Help::Diagram;

// Diagrams are examples, independent of the current values. Coordinates use
// a 340 x 100 view box. Blue is the source, teal is the result.
const QString blue = "#86baff";
const QString teal = "#42ecd3";
const QString muted = "#70859e";

QString line(const QString &path, const QString &color = teal, int width = 2)
{
    return QString("<path d='%1' stroke='%2' stroke-width='%3'/>").arg(path, color).arg(width);
}

QString label(int x, int y, const QString &text, const QString &color = "#e3ecff")
{
    return QString("<text x='%1' y='%2' fill='%3' font-size='13' font-weight='600' "
                   "text-anchor='middle'>%4</text>").arg(x).arg(y).arg(color, text);
}

QString dot(int x, int y, const QString &color, int r = 5)
{
    return QString("<circle cx='%1' cy='%2' r='%3' fill='%4'/>").arg(x).arg(y).arg(r).arg(color);
}

QString box(int x, int y, int w, int h, const QString &color = "#24334a")
{
    return QString("<rect x='%1' y='%2' width='%3' height='%4' rx='5' fill='%5'/>")
            .arg(x).arg(y).arg(w).arg(h).arg(color);
}

QString waveforms(const QString &output, const QString &input = "M62 36H104V14H164V36H216V14H276V36H318",
                const QString &a = "IN", const QString &b = "OUT")
{
    QString grid;
    for (int x : {104, 164, 216, 276})
        grid += line(QString("M%1 9v82").arg(x), "#2c394f", 1);
    return grid + label(31, 30, a, blue) + label(31, 78, b, teal) + line(input, blue) + line(output);
}

QString graph(const QString &path)
{
    QString grid;
    for (int i = 0; i <= 8; ++i)
        grid += line(QString("M%1 12V84").arg(42 + i * 33), "#26354b", 1);
    for (int i = 0; i <= 4; ++i)
        grid += line(QString("M42 %1h264").arg(12 + i * 18), "#26354b", 1);
    return grid + line("M42 84L306 12", muted, 1) + line(path)
            + label(22, 18, "+") + label(22, 53, "0") + label(22, 87, "−");
}

QString leds(Diagram type)
{
    const QStringList rainbow = {"#ff636a", "#ffae58", "#ffe072", "#8af58d",
                                 "#3de6dd", "#61adff", "#9284ff", "#ee84ff"};
    QString strip;
    for (int i = 0; i < 8; ++i) {
        const int x = 30 + 40 * i;
        strip += box(x - 15, 15, 30, 30);
        strip += dot(x, 30, type == Diagram::Rainbow ? rainbow[i] : rainbow[(i / 2) * 2], 9);
        if (type == Diagram::Flow) {
            strip += box(x - 15, 60, 30, 30) + dot(x, 75, rainbow[((i + 7) % 8 / 2) * 2], 9);
            if (i < 7)
                strip += line(QString("M%1 44l22 16h-7m7 0v-7").arg(x + 9), muted, 1);
        } else {
            strip += label(x, 70, QString::number(i + 1));
        }
    }
    return strip;
}

QString transfer(Diagram type)
{
    const bool device = type == Diagram::Read || type == Diagram::Write;
    const bool intoApp = type == Diagram::Read || type == Diagram::Open;
    QString drawing = box(215, 15, 104, 70) + label(267, 73, "FreeJoy");
    drawing += line("M241 29h52M241 40h52M241 51h52", muted);
    drawing += dot(253, 29, teal, 4) + dot(281, 40, teal, 4) + dot(264, 51, teal, 4);
    if (device) {
        drawing += box(21, 15, 104, 70) + label(73, 73, "USB");
        drawing += line("M58 25h30v28H58zM47 29h7m-7 10h7m-7 10h7M92 29h7m-7 10h7m-7 10h7", blue);
        drawing += box(66, 32, 14, 14, blue);
    } else {
        drawing += box(21, 15, 104, 70) + label(73, 73, ".cfg");
        drawing += line("M61 24h15l9 9v21H61zM76 24v9h9M67 40h12m-12 7h8", blue);
    }
    return drawing + line(intoApp ? "M140 50H200l-9 -9m9 9l-9 9" : "M200 50H140l9 -9m-9 9l9 9", teal, 3);
}

QString draw(Diagram type)
{
    switch (type) {
    case Diagram::Normal: return waveforms("M62 84H104V62H164V84H216V62H276V84H318");
    case Diagram::Inverse: return waveforms("M62 62H104V84H164V62H216V84H276V62H318");
    case Diagram::Toggle: return waveforms("M62 84H104V62H216V84H318");
    case Diagram::On: return waveforms("M62 84H104V62h20V84H216V62h20V84H318");
    case Diagram::Off: return waveforms("M62 84H164V62h20V84H276V62h20V84H318");
    case Diagram::Both: return waveforms("M62 84H104V62h20V84H164V62h20V84H216V62h20V84H276V62h20V84H318");
    case Diagram::Delay:
        return waveforms("M62 84H136V62H276V84H318", "M62 36H104V14H276V36H318")
                + line("M104 50h32m-6 -4l6 4 -6 4", "#ffc470");
    case Diagram::Pulse:
        return waveforms("M62 84H104V62H141V84H318", "M62 36H104V14H276V36H318");
    case Diagram::Blink:
        return waveforms("M62 84H104V62h30V84h30V62h30V84h30V62h30V84H318", "M62 36H104V14H276V36H318");
    case Diagram::Debounce:
        return waveforms("M62 84H143V62H298V84H318", "M62 36H104V14h6V36h7V14h6V36h5V14H276V36h6V14h6V36H318");
    case Diagram::Encoder:
        return waveforms("M62 84H134V62H194V84H246V62H306V84H318",
                       "M62 36H104V14H164V36H216V14H276V36H318", "A", "B");
    case Diagram::Pwm:
        return waveforms("M62 84H70V62h48V84h16V62h48V84h16V62h48V84h16V62h48V84H318",
                       "M62 36H70V14h16V36h48V14h16V36h48V14h16V36h48V14h16V36H318", "25%", "75%");
    case Diagram::Range:
        return line("M26 50H314", muted, 6) + line("M65 50H283", teal, 6)
                + dot(65, 50, blue, 8) + dot(165, 50, teal, 8) + dot(283, 50, blue, 8)
                + label(65, 30, "MIN") + label(165, 30, "0") + label(283, 30, "MAX")
                + label(65, 80, "−100%") + label(283, 80, "+100%");
    case Diagram::Zones:
        return box(20, 32, 76, 36) + box(100, 32, 123, 36, "#15504e") + box(227, 32, 93, 36)
                + label(58, 55, "1") + label(161, 55, "2", teal) + label(273, 55, "3")
                + line("M98 22v56M225 22v56", blue) + dot(98, 22, blue) + dot(225, 22, blue);
    case Diagram::Axis: return graph("M42 84L306 12") + dot(207, 39, teal);
    case Diagram::Reverse: return graph("M42 12L306 84");
    case Diagram::Curve: return graph("M42 84Q86 50 174 48T306 12")
                + dot(42, 84, teal) + dot(174, 48, teal) + dot(306, 12, teal);
    case Diagram::Dead: return box(143, 12, 62, 72, "#173a43") + graph("M42 84L143 48H205L306 12");
    case Diagram::Scale: return graph("M42 66L306 30") + label(269, 59, "50%", teal);
    case Diagram::Offset: return graph("M42 72L306 24") + line("M42 36L173 12V84L306 60", blue);
    case Diagram::Steps: return graph("M42 84h33v-9h33v-9h33v-9h33v-9h33v-9h33v-9h33v-9h33v-9");
    case Diagram::Filter:
        return line("M24 72l18 -9 14 14 12 -23 10 16 15 -13 14 9 10 -16 16 17 20 -25 12 9 15 -23 14 7 11 -14 15 13 13 -15 12 15 12 -8 16 5 17 -13 12 13 16 -9", blue, 1)
                + line("M24 70C145 70 115 61 176 41S262 26 318 26", teal, 3);
    case Diagram::Plus: case Diagram::Minus: case Diagram::Equal: case Diagram::Mix: {
        const QString op = type == Diagram::Plus ? "+" : type == Diagram::Minus ? "−" :
                           type == Diagram::Equal ? "= Y" : "ƒ";
        return box(30, 12, 65, 32) + box(30, 56, 65, 32) + box(240, 33, 72, 34, "#15504e")
                + label(62, 33, "X", blue) + label(62, 77, "Y", blue)
                + line("M95 28H125L151 50M95 72H125L151 50", blue)
                + dot(170, 50, "#26394e", 20) + label(170, 55, op)
                + line("M190 50H231l-6 -5m6 5l-6 5") + label(276, 55, "OUT", teal);
    }
    case Diagram::Pov:
        return box(151, 6, 38, 88) + box(124, 32, 92, 36) + dot(170, 50, teal, 7)
                + line("M164 23l6 -6 6 6M164 77l6 6 6 -6M142 44l-6 6 6 6M198 44l6 6 -6 6", blue);
    case Diagram::Radio: case Diagram::Cycle:
        return dot(74, 50, "#273750", 19) + dot(170, 50, "#15504e", 19) + dot(266, 50, "#273750", 19)
                + label(74, 55, "1") + label(170, 55, "2", teal) + label(266, 55, "3")
                + (type == Diagram::Cycle ? line("M100 50h44l-6 -5m6 5l-6 5M196 50h44l-6 -5m6 5l-6 5M266 75v11H74V75l-5 5m5 -5l5 5", blue) : QString());
    case Diagram::Mapping: case Diagram::Shift:
        return dot(59, 50, "#26394e", 21) + label(59, 55, "1", blue)
                + line("M80 50H132L161 27H236l-6 -5m6 5l-6 5M132 50L161 73H236l-6 -5m6 5l-6 5")
                + box(244, 12, 69, 30) + box(244, 58, 69, 30)
                + label(278, 32, "№ 5") + label(278, 78, "№ 6")
                + (type == Diagram::Shift ? label(107, 82, "+ Shift 1", blue) : QString());
    case Diagram::Indicator:
        return box(27, 30, 80, 40) + label(67, 55, "№ 5", blue)
                + line("M119 50H216l-7 -7m7 7l-7 7")
                + dot(247, 50, "#15504e", 20) + dot(247, 50, teal, 10)
                + label(294, 55, "LED");
    case Diagram::Chain:
        return box(12, 35, 75, 38) + box(135, 35, 70, 38) + box(253, 35, 70, 38)
                + label(50, 59, "MCU") + label(170, 59, "1 – 8", blue) + label(288, 59, "9 – 16", blue)
                + line("M135 54H91l6 -5m-6 5l6 5M253 54H209l6 -5m-6 5l6 5")
                + line("M50 35V20H288V35M170 20V35", blue) + label(111, 44, "DATA", teal);
    case Diagram::Down: case Diagram::Up: {
        const bool up = type == Diagram::Up;
        return label(45, 54, up ? "3.3 V" : "GND") + label(295, 54, up ? "GND" : "3.3 V")
                + line("M73 50H98M146 50H206M240 50H263M170 50V77", blue)
                + box(98, 39, 48, 22) + label(122, 55, "R") + dot(170, 50, blue, 4)
                + dot(206, 50, teal, 4) + dot(240, 50, teal, 4) + line("M206 50L235 31") + label(170, 91, "IN");
    }
    case Diagram::Matrix:
        return line("M56 34H284M56 66H284", muted) + line("M100 12V88M170 12V88M240 12V88", blue)
                + dot(100, 34, teal) + dot(170, 34, teal) + dot(240, 34, teal)
                + dot(100, 66, teal) + dot(170, 66, teal) + dot(240, 66, teal);
    case Diagram::Strip: case Diagram::Rainbow: case Diagram::Flow:
        return leds(type);
    case Diagram::Read: case Diagram::Write: case Diagram::Open: case Diagram::Save:
        return transfer(type);
    }
    return {};
}
} // namespace

QByteArray Help::illustration(Diagram diagram)
{
    return ("<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 340 100' fill='none' "
            "stroke-linecap='round' stroke-linejoin='round'>" + draw(diagram) + "</svg>").toUtf8();
}
