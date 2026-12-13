#include "pinwiring.h"
#include "common_types.h"
#include <QList>

namespace {
// Label the selected signal with its board pin and unassigned companions by role.
const QString active = "#46efd2";
const QString signalColor = "#98bfff";
const QString supply = "#ffbc70";
const QString ground = "#b1bdcf";

QString label(int x, int y, const QString &text, const QString &color)
{
    return QStringLiteral("<text x='%1' y='%2' fill='%3'>%4</text>")
        .arg(x).arg(y + 5).arg(color, text.toHtmlEscaped());
}

QString terminal(int x, int y, const QString &name, const QString &color)
{
    return QStringLiteral("<rect x='%1' y='%2' width='62' height='26' rx='6' "
                          "fill='#192538' stroke='%3'/>")
        .arg(x - 31).arg(y - 13).arg(color) + label(x, y, name, color);
}

QString wire(int x, int y, int end, const QString &color)
{
    return QStringLiteral("<path d='M%1 %2H%3' stroke='%4' stroke-width='2'/>")
        .arg(x).arg(y).arg(end).arg(color);
}

struct Line {
    QString from, to;
    QString color = signalColor;
};

// Keep modules on the right, with the same orientation as the simple circuits.
struct Drawing {
    QString body;
    int height;
    bool separatePower = false;
};

enum class Power { Separate, Shown };

Drawing module(const QString &name, const QList<Line> &lines, Power power = Power::Separate)
{
    int y = 44;
    QString result = QStringLiteral(
        "<rect x='14' y='7' width='98' height='%1' rx='8' fill='#172539' stroke='#364960'/>"
        "<rect x='224' y='7' width='102' height='%1' rx='8' fill='#172539' stroke='#364960'/>")
        .arg(37 + lines.size() * 22);
    result += label(63, 23, "FreeJoy", "#e7edf7") + label(275, 23, name, "#e7edf7");
    for (const auto &line : lines) {
        result += label(63, y, line.from, line.color) + label(275, y, line.to, line.color);
        result += wire(112, y, 224, line.color);
        for (int x : {112, 224})
            result += QStringLiteral("<circle cx='%1' cy='%2' r='3.5' fill='%3'/>")
                          .arg(x).arg(y).arg(line.color);
        y += 22;
    }
    return {result, 51 + 22 * int(lines.size()), power == Power::Separate};
}

Drawing circuit(int type, const QString &pin)
{
    const Line gnd{"GND", "GND", ground};
    const Line vcc{"3.3 V", "VCC", supply};
    const Line cs{pin, "CS", active};
    const Line clock{"B3", "SCK"};
    const Line data{"B5", "DATA"};
    const Line gen{"B6", "CLK / GEN"};
    const Line mosi{"B5", "MOSI"};
    const Line miso{"B4", "MISO"};

    switch (type) {
    case BUTTON_GND:
    case BUTTON_VCC:
    case BUTTON_ROW:
    case BUTTON_COLUMN: {
        const bool matrix = type == BUTTON_ROW || type == BUTTON_COLUMN;
        const QString end = type == BUTTON_VCC ? supply : matrix ? signalColor : ground;
        const QString name = type == BUTTON_VCC ? "3.3 V" : matrix ? "COL" : "GND";
        return {terminal(46, 49, type == BUTTON_COLUMN ? "ROW" : pin,
                        type == BUTTON_COLUMN ? signalColor : active)
             + terminal(294, 49, type == BUTTON_COLUMN ? pin : name,
                        type == BUTTON_COLUMN ? active : end)
             + wire(77, 49, 119, ground) + wire(165, 49, 263, ground)
             + "<g stroke='#edf4ff' stroke-width='3' stroke-linecap='round' fill='#101724'>"
               "<path d='M119 49L159 27'/><circle cx='119' cy='49' r='4'/>"
               "<circle cx='165' cy='49' r='4'/></g>"
             + (matrix ? "<path fill='#ffbc70' d='M224 38V60L204 49Z'/>"
                         "<path stroke='#ffbc70' stroke-width='3' d='M204 37V61'/>"
                       : ""), 92};
    }
    case AXIS_ANALOG:
        return {terminal(46, 60, pin, active)
             + terminal(294, 22, "3.3 V", supply) + terminal(294, 98, "GND", ground)
             + "<g stroke-width='2' fill='none'>"
               "<path stroke='#ffbc70' d='M263 22H175V32'/>"
               "<path stroke='#b1bdcf' d='M263 98H175V88'/>"
               "<rect x='166' y='32' width='18' height='56' stroke='#e7edf7'/>"
               "<path stroke='#46efd2' d='M77 60H156'/></g>"
               "<path fill='#46efd2' d='M166 60L152 53V67Z'/>"
             + label(219, 60, "10 kΩ", ground), 120};
    case LED_ROW:
    case LED_COLUMN:
    case LED_SINGLE:
    case LED_PWM: {
        const bool column = type == LED_COLUMN;
        const bool row = type == LED_ROW;
        return {terminal(46, 51, column ? "ROW" : pin, column ? signalColor : active)
             + terminal(294, 51, row ? QString("COL") : column ? pin : QString("GND"),
                        row ? signalColor : column ? active : ground)
             + wire(77, 51, 263, ground)
             + "<path fill='#46efd2' d='M123 39V63L145 51Z'/>"
               "<path stroke='#46efd2' stroke-width='3' d='M145 38V64'/>"
               "<path stroke='#46efd2' stroke-width='1.8' fill='none' "
               "d='M132 34l11 -11h-6m6 0v6M144 34l11 -11h-6m6 0v6'/>"
               "<rect x='182' y='43' width='42' height='16' stroke='#ffbc70' "
               "stroke-width='2' fill='#101724'/>"
             + label(203, 29, "R", supply) + label(117, 72, "+", active)
             + label(151, 72, "−", ground), 92};
    }
    case LED_RGB_WS2812B:
    case LED_RGB_PL9823: {
        Drawing strip = module(type == LED_RGB_WS2812B ? "WS2812B" : "PL9823",
                      {{"5 V", "5 V", supply}, {pin, "DIN", active}, gnd}, Power::Shown);
        strip.body += "<path stroke='#ffbc70' stroke-width='2' d='M157 44V66'/>"
               "<circle cx='157' cy='44' r='3' fill='#ffbc70'/>"
               "<circle cx='157' cy='66' r='3' fill='#46efd2'/>"
               "<rect x='151' y='48' width='12' height='14' fill='#101724' stroke='#ffbc70'/>"
             + label(190, 54, "1 kΩ", supply);
        return strip;
    }
    case SHIFT_REG_LATCH:
    case SHIFT_REG_CLK:
    case SHIFT_REG_DATA:
        return module("74HC165", {vcc,
            {type == SHIFT_REG_LATCH ? pin : QString("LATCH"), "SH/LD", type == SHIFT_REG_LATCH ? active : signalColor},
            {type == SHIFT_REG_CLK ? pin : QString("CLK"), "CLK", type == SHIFT_REG_CLK ? active : signalColor},
            {type == SHIFT_REG_DATA ? pin : QString("DATA"), "QH", type == SHIFT_REG_DATA ? active : signalColor}, gnd}, Power::Shown);
    case MCP3201_CS:
        return module("MCP3201", {cs, {"B3", "CLK"}, {"B4", "DOUT"}, gnd});
    case MCP3202_CS:
    case MCP3204_CS:
    case MCP3208_CS:
        return module(type == MCP3202_CS ? "MCP3202" : type == MCP3204_CS ? "MCP3204" : "MCP3208",
                      {cs, {"B3", "CLK"}, {"B4", "DOUT"}, {"B5", "DIN"}, gnd});
    case MLX90363_CS:
    case MLX90393_CS:
    case AS5048A_CS:
        return module(type == AS5048A_CS ? "AS5048A" : type == MLX90363_CS ? "MLX90363" : "MLX90393",
                      {cs, clock, miso, mosi, gnd});
    case TLE5011_CS:
        if (pin == "B6")
            return module("TLE5011", {{"CS", "CS"}, clock, data, {pin, "CLK / GEN", active}, gnd});
        return module("TLE5011", {cs, clock, data, gen, gnd});
    case TLE5012_CS:
        return module("TLE5012B", {cs, clock, data, gnd});
    case TLE5011_GEN:
        return module("TLE5011", {{"CS", "CS"}, clock, data, {pin, "CLK / GEN", active}, gnd});
    case SPI_SCK:
    case SPI_MOSI:
    case SPI_MISO:
        return module("SPI", {{"CS", "CS"},
            {"B3", "SCK", type == SPI_SCK ? active : signalColor},
            {"B4", "MISO", type == SPI_MISO ? active : signalColor},
            {"B5", "MOSI", type == SPI_MOSI ? active : signalColor}, gnd});
    case I2C_SCL:
    case I2C_SDA:
        return module("AS5600", {vcc, {"B10", "SCL", type == I2C_SCL ? active : signalColor},
                                  {"B11", "SDA", type == I2C_SDA ? active : signalColor}, gnd}, Power::Shown);
    case FAST_ENCODER:
        return module("A / B", {{"A8", "A", pin == "A8" ? active : signalColor},
                                {"A9", "B", pin == "A9" ? active : signalColor}, gnd});
    case UART_TX:
        return module("ESP32-C3", {{"A9 · TX", "GPIO20 · RX", active}, gnd});
    default:
        return {};
    }
}
} // namespace

PinWiring pinWiring(int type, const QString &pin)
{
    const auto [body, height, separatePower] = circuit(type, pin);
    if (body.isEmpty())
        return {};

    const auto svg = QStringLiteral("<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 340 %1' "
                          "font-size='13' font-weight='600' text-anchor='middle'>%2</svg>")
        .arg(height).arg(body).toUtf8();
    return {svg, separatePower};
}
