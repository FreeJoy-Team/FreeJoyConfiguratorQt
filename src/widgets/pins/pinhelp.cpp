#include "pincombobox.h"
#include "pinwiring.h"
#include "ui_pincombobox.h"
#include "help.h"

#include <QCoreApplication>

class PinHelp
{
    Q_DECLARE_TR_FUNCTIONS(PinHelp)
public:
    struct Text { QString meaning, next; };
    static Text describe(int type);
    static Help::Content content(int type, const QString &pin, const QString &title);
};

// Adapted from FreeJoyWiki (buttons, axes, LEDs and Bluetooth).
PinHelp::Text PinHelp::describe(int type)
{
    switch (type) {
    case NOT_USED:
        return {tr("FreeJoy has no function assigned to this pin."),
                tr("Open the list and hover over a function to see its wiring before you select it.")};
    case BUTTON_GND:
        return {tr("A button or switch is active when it connects the pin to ground (GND)."),
                tr("In Button Config, press the button to find its physical number and assign a logical button.")};
    case BUTTON_VCC:
        return {tr("A button or switch is active when it connects the pin to 3.3 V. Use the 3.3 V terminal, never 5 V."),
                tr("In Button Config, press the button to find its physical number and assign a logical button.")};
    case BUTTON_ROW:
        return {tr("One row connects to several columns through separate buttons. Two rows and three columns give six buttons."),
                tr("Assign a column (COL) on another pin. Fit one diode per button with the band facing the row (ROW).")};
    case BUTTON_COLUMN:
        return {tr("A column connects one button in each row. Each row and column pair identifies one physical button."),
                tr("Assign a row (ROW) on another pin. Point the diode band towards the row to prevent false presses.")};
    case SHIFT_REG_LATCH:
        return {tr("LATCH captures the state of all eight inputs at once. Connect to SH/LD on a 74HC165 or PAR/SER on a CD4021."),
                tr("Also assign CLK and DATA. In Shift Registers, select the chip and set the button count.")};
    case SHIFT_REG_DATA:
        return {tr("DATA reads the buttons in sequence. Connect to output QH on a 74HC165 or Q8 on a CD4021."),
                tr("Use a separate DATA pin for each chain. Two registers in one chain provide 16 inputs.")};
    case SHIFT_REG_CLK:
        return {tr("Each clock pulse shifts the next button state onto DATA. Connect to CLK on a 74HC165 or CLOCK on a CD4021."),
                tr("Several chains can share CLK. Assign LATCH and DATA as well, then open Shift Registers.")};
    case AXIS_ANALOG:
        return {tr("Reads a voltage from 0 to 3.3 V as an axis position. Connect the middle terminal of a 10 kΩ potentiometer to this pin."),
                tr("In Axes Config, select this pin as the source and calibrate the full travel.")};
    case FAST_ENCODER:
        return {tr("A8 and A9 read the two signals of one fast encoder. For open-collector outputs, pull each line up to 3.3 V through 10 kΩ."),
                tr("Assign both pins. In Axes Config, select encoder 0. This encoder works only as an axis.")};
    case LED_SINGLE:
        return {tr("One indicator follows a logical button. Connect its anode (+) to the pin and its cathode (−) to GND through a resistor."),
                tr("Choose R to limit the LED current. In LED/PWM, select the button that controls it.")};
    case LED_ROW:
        return {tr("A row supplies the anodes (+) of several LEDs. Each cathode (−) goes to a different column (COL)."),
                tr("Use a resistor per column. Keep the total row current within 20 mA.")};
    case LED_COLUMN:
        return {tr("A column connects the cathodes (−) of LEDs from different rows. Connect the anodes (+) to row pins (ROW)."),
                tr("Use a resistor per column. Keep the total row current within 20 mA.")};
    case LED_PWM:
        return {tr("Controls LED brightness by varying the pulse width. A8, B0, B1 and B4 support PWM. A8 is unavailable with SPI."),
                tr("Set brightness in LED/PWM. Use a current-limiting resistor for an indicator or a driver for power LEDs.")};
    case LED_RGB_WS2812B:
        return {tr("A10 sends colors to a WS2812B strip. Connect DIN on the first LED. Its DOUT feeds the next DIN."),
                tr("Set the count and effect in LED/PWM. A10 needs A8 free of PWM and fast encoder functions.")};
    case LED_RGB_PL9823:
        return {tr("A10 controls a chain of PL9823 LEDs. Connect A10 to the first DIN, then each DOUT to the next DIN."),
                tr("Set the count and effect in LED/PWM. A10 needs A8 free of PWM and fast encoder functions.")};
    case I2C_SCL:
        return {tr("B10 supplies the shared I²C clock for AS5600 sensors and ADS1115 converters. B11 carries the data."),
                tr("Assigning one line also assigns the other. In Axes Config, choose the I²C device and channel.")};
    case I2C_SDA:
        return {tr("B11 exchanges data with I²C devices. Connect all SDA pins together and all SCL pins to B10."),
                tr("Each device needs a unique address. Use one AS5600 and up to four ADS1115 modules with different ADDR settings.")};
    case UART_TX:
        return {tr("A9 sends joystick data to a Bluetooth adapter. With FreeJoyBluetooth on an ESP32-C3, connect TX to GPIO20 (RX)."),
                tr("Connect both grounds. Use USB to change the FreeJoy configuration.")};
    case TLE5011_CS:
        return {tr("Selects one TLE5010 or TLE5011 angle sensor. Each needs its own CS. B3, B5 and the B6 clock are shared."),
                tr("Pull the shared DATA line up to 3.3 V with one 1 kΩ resistor. Select the sensor in Axes Config.")};
    case TLE5012_CS:
        return {tr("Selects one TLE5012B angle sensor. B3 carries the clock. B5 sends commands and reads the measured angle."),
                tr("Pull the shared DATA line up to 3.3 V with one 1 kΩ resistor. Select the sensor in Axes Config.")};
    case TLE5011_GEN:
        return {tr("B6 supplies a 4 MHz clock to TLE5010 and TLE5011 sensors. It runs the sensor independently of the SPI clock on B3."),
                tr("Connect CLK/GEN on all TLE5011 modules to B6. Give each sensor a separate CS pin.")};
    case MCP3201_CS:
        return {tr("Selects a single-channel external ADC. Its digital output goes to B4. The MCP3201 has no DIN input."),
                tr("Connect the analog signal to the converter. Select this CS pin as the axis source in Axes Config.")};
    case MCP3202_CS:
        return {tr("Selects an external ADC for two analog inputs. Both channels share this CS pin."),
                tr("In Axes Config, select the CS pin and the converter channel wired to your sensor.")};
    case MCP3204_CS:
        return {tr("Selects a four-channel external ADC. It can read four potentiometers over one SPI bus."),
                tr("In Axes Config, select the CS pin and the converter channel wired to your sensor.")};
    case MCP3208_CS:
        return {tr("Selects an eight-channel external ADC. Place it close to the analog sensors to shorten their signal wires."),
                tr("In Axes Config, select the CS pin and the converter channel wired to your sensor.")};
    case MLX90393_CS:
        return {tr("Selects one MLX90393 magnetic sensor in SPI mode. It measures the magnetic field along X, Y and Z."),
                tr("In Axes Config, choose this CS pin and the measurement channel for each axis.")};
    case MLX90363_CS:
        return {tr("Selects one MLX90363 magnetic position sensor. B5 sends commands and B4 receives measurements."),
                tr("Give each sensor its own CS. Select this pin as the source in Axes Config.")};
    case AS5048A_CS:
        return {tr("Selects an AS5048A angle sensor. It reads the rotation of a magnet over SPI. Connect CS to CSn on the sensor."),
                tr("Give each sensor its own CS. Select this pin as the source in Axes Config.")};
    case SPI_SCK:
        return {tr("B3 sets the timing for SPI transfers. Connect it to SCK or CLK on each SPI device."),
                tr("Start by selecting a device-specific CS pin. FreeJoy assigns the shared SPI lines automatically.")};
    case SPI_MISO:
        return {tr("B4 receives measurements from an SPI device. Connect to MISO, SDO or DOUT on the module."),
                tr("TLE501x sensors use B5 for both directions. Leave B4 out of their data connection.")};
    case SPI_MOSI:
        return {tr("B5 sends commands over SPI. Connect to MOSI, SDI or DIN on the module."),
                tr("For TLE501x sensors, use B5 for DATA. The MCP3201 needs no MOSI wire.")};
    default:
        return {};
    }
}

Help::Content PinHelp::content(int type, const QString &pin, const QString &title)
{
    auto text = describe(type);
    if (type == TLE5011_CS && pin == "B6")
        text.next = tr("B6 supplies the sensor clock. Choose another pin for CS.");
    const auto wiring = pinWiring(type, pin);
    return {title, text.meaning, text.next, wiring.svg, pin,
            wiring.separatePower ? tr("Signal lines only. Connect power separately.") : QString()};
}

void PinComboBox::setupHelp()
{
    Help::options(ui->comboBox_PinsType, [this](int row) {
        return PinHelp::content(m_enumIndex.value(row), objectName(), ui->comboBox_PinsType->itemText(row));
    });
}
