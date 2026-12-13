// Built only with CONFIG+=wiki_screenshots. No device discovery or transfers.
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "axes.h"
#include "deviceconfig.h"
#include "global.h"
#include "infolabel.h"
#include "ledfunction.h"
#include "ledrgbconfig.h"

#include <QApplication>
#include <QCheckBox>
#include <QDir>
#include <QGroupBox>
#include <QListWidget>
#include <QSignalSpy>
#include <QStyleFactory>
#include <QTemporaryDir>
#include <QTest>
#include <QTextBrowser>

GlobalEnvironment gEnv;

template<class T>
static T *requiredChild(QWidget *parent, const char *name)
{
    auto *child = parent->findChild<T *>(QString::fromLatin1(name));
    if (!child)
        qFatal("Missing control: %s", name);
    return child;
}

class WikiScreenshots
{
    MainWindow window;
    Ui::MainWindow &ui = *window.ui;
    QDir output;
    DeviceConfig &device = *gEnv.pDeviceConfig;
    dev_config_t &cfg = device.config;

    void reset()
    {
        device.resetConfig();
        device.paramsReport = {};
        device.paramsReport.firmware_version = cfg.firmware_version;
    }

    void pin(Pin id, pin_t type) { cfg.pins[id - 1] = type; }

    void buttons(int count)
    {
        for (int i = 0; i < count; ++i)
            cfg.buttons[i].physical_num = i;
    }

    void load(QWidget *page)
    {
        ui.tabWidget->setCurrentWidget(page);
        window.UiReadFromConfig();
        window.getParamsPacket(true);
    }

    void save(const QString &name, QWidget *widget, QWidget *lastRow = nullptr)
    {
        if (window.focusWidget())
            window.focusWidget()->clearFocus();
        QTest::qWait(60); // Deferred layouts and the 40 ms write indicator.
        if (!widget || !widget->isVisible() || widget->size().isEmpty())
            qFatal("Missing widget for %s", qPrintable(name));
        const auto path = output.filePath(name + ".png");
        QRect area = widget->rect();
        if (lastRow)
            area.setBottom(lastRow->mapTo(widget, lastRow->rect().bottomLeft()).y());
        if (!widget->grab(area).save(path))
            qFatal("Cannot write %s", qPrintable(path));
        qInfo().noquote() << path;
    }

    void overview()
    {
        reset();
        window.hidDeviceList({{false, "FreeJoy"}});
        window.showConnectDeviceInfo();
        window.getParamsPacket(true);
        window.m_deviceSettings = window.settingsSnapshot();
        const QSignalBlocker block(ui.comboBox_Configs);
        ui.comboBox_Configs->addItem("Flight Stick");
        ui.comboBox_Configs->setCurrentIndex(ui.comboBox_Configs->count() - 1);
        for (Pin id : {PB_12, PB_13, PB_14, PB_15}) pin(id, BUTTON_COLUMN);
        for (Pin id : {PB_3, PB_4, PB_5, PB_6, PB_7}) pin(id, BUTTON_ROW);
        for (Pin id : {PA_0, PA_1, PA_2, PA_3}) pin(id, AXIS_ANALOG);
        for (Pin id : {PB_10, PB_11, PA_7, PA_6, PA_5, PA_4}) pin(id, BUTTON_GND);
        for (Pin id : {PA_8, PA_9}) pin(id, FAST_ENCODER);
        for (Pin id : {PC_13, PC_14, PC_15}) pin(id, LED_SINGLE);
        for (Pin id : {PB_0, PB_1}) pin(id, LED_PWM);
        buttons(26);
        load(ui.tab_PinConfig);
        save("main", &window);
        window.forgetDeviceSettings();
        ui.comboBox_Configs->clear();
        load(ui.tab_ButtonConfig);
        save("matrix", window.m_buttonConfig);
    }

    void controls()
    {
        reset();
        load(ui.tab_PinConfig);
        save("pins", window.m_pinConfig);

        for (Pin id : {PA_0, PA_1, PA_2, PA_3}) pin(id, BUTTON_GND);
        buttons(4);
        cfg.buttons[1].type = TOGGLE_SWITCH;
        cfg.buttons[2].type = BUTTON_TOGGLE;
        device.paramsReport.phy_button_data[0] = 1;
        device.paramsReport.log_button_data[0] = 1;
        load(ui.tab_ButtonConfig);
        auto *toggle = requiredChild<QToolButton>(window.m_buttonConfig, "timerToggle");
        toggle->setChecked(true);
        save("buttons", window.m_buttonConfig);
        toggle->setChecked(false);

        reset();
        pin(PA_3, SHIFT_REG_CLK);
        pin(PA_4, SHIFT_REG_DATA);
        pin(PA_5, SHIFT_REG_LATCH);
        pin(PA_6, SHIFT_REG_DATA);
        pin(PA_7, SHIFT_REG_LATCH);
        cfg.shift_registers[0] = {HC165_PULL_UP, 24, {}};
        cfg.shift_registers[1] = {HC165_PULL_UP, 8, {}};
        load(ui.tab_ShiftRegisters);
        save("registers", window.m_shiftRegConfig);
    }

    void axes()
    {
        reset();
        pin(PA_7, AXIS_ANALOG);
        pin(PA_15, MLX90393_CS);
        pin(PB_3, SPI_SCK);
        pin(PB_4, SPI_MISO);
        pin(PB_5, SPI_MOSI);
        pin(PB_10, I2C_SCL);
        pin(PB_11, I2C_SDA);
        cfg.axis_config[0].source_main = PA_7 - 1;
        cfg.axis_config[1].source_main = PA_15 - 1;
        cfg.axis_config[1].channel = 1;
        cfg.axis_config[2].source_main = SOURCE_I2C;
        cfg.axis_config[2].i2c_address = 0x49;
        window.resize(1311, 1250);
        load(ui.tab_AxesConfig);
        const auto rows = window.m_axesConfig->findChildren<Axes *>();
        if (rows.size() != MAX_AXIS_NUM) qFatal("Missing axis rows");
        for (int i = 0; i < 3; ++i)
            requiredChild<QCheckBox>(rows[i], "checkBox_ShowExtend")->setChecked(true);
        save("axes", window.m_axesConfig, rows[2]);
        for (int i = 0; i < 3; ++i)
            requiredChild<QCheckBox>(rows[i], "checkBox_ShowExtend")->setChecked(false);
        window.resize(1311, 827);

        reset();
        pin(PA_0, AXIS_ANALOG);
        cfg.axis_config[0].source_main = PA_0 - 1;
        cfg.axes_to_buttons[0] = {{0, 64, 128, 192, 255}, 4};
        buttons(4);
        load(ui.tab_AxesConfig);
        save("zones", rows.first());
        device.paramsReport.phy_button_data[0] = 4;
        device.paramsReport.log_button_data[0] = 4;
        load(ui.tab_ButtonConfig);
        save("zone-buttons", window.m_buttonConfig);

        cfg.axes_to_buttons[0].buttons_cnt = 0;
        for (int i = 0; i <= 10; ++i)
            cfg.axis_config[0].curve_shape[i] = (i - 5) * qAbs(i - 5) * 4;
        load(ui.tab_AxesCurves);
        save("curves", window.m_axesCurvesConfig);

        reset();
        pin(PA_8, FAST_ENCODER);
        pin(PA_9, FAST_ENCODER);
        pin(PB_11, BUTTON_GND);
        buttons(1);
        auto &x = cfg.axis_config[0];
        x.source_main = SOURCE_ENCODER;
        x.is_centered = 1;
        x.calib_min = -750;
        x.calib_max = 750;
        x.button1 = 0;
        x.button1_type = AXIS_BUTTON_CENTER;
        load(ui.tab_AxesConfig);
        requiredChild<QCheckBox>(rows.first(), "checkBox_ShowExtend")->setChecked(true);
        save("encoder-axis", rows.first());
        for (Pin id : {PA_0, PA_1, PA_2}) pin(id, BUTTON_GND);
        buttons(4);
        cfg.buttons[0].type = ENCODER_INPUT_A;
        cfg.buttons[1].type = ENCODER_INPUT_B;
        x.button1 = 3;
        load(ui.tab_ButtonConfig);
        save("encoder-buttons", window.m_buttonConfig);
        ui.tabWidget->setCurrentWidget(ui.tab_Encoders);
        save("encoders", window.m_encoderConfig);
    }

    void lighting()
    {
        reset();
        for (Pin id : {PA_8, PB_0, PB_1, PB_4}) pin(id, LED_PWM);
        for (Pin id : {PC_13, PC_14, PC_15}) pin(id, LED_SINGLE);
        for (Pin id : {PA_0, PA_1, PA_2}) pin(id, BUTTON_GND);
        buttons(3);
        cfg.led_pwm_config[0].duty_cycle = 80;
        cfg.led_pwm_config[1].duty_cycle = 40;
        cfg.led_pwm_config[2].duty_cycle = 15;
        cfg.led_pwm_config[3].duty_cycle = 60;
        cfg.leds[0].input_num = 0;
        cfg.leds[1].input_num = SOURCE_HOST;
        cfg.leds[2].input_num = 2;
        cfg.leds[2].timer = 0;
        load(ui.tab_LED);
        // A8 PWM and A10 ARGB share a timer. Show the two examples separately.
        save("leds", window.m_ledConfig, requiredChild<QGroupBox>(window.m_ledConfig, "groupBox_2"));
        pin(PA_8, NOT_USED);
        pin(PA_10, LED_RGB_WS2812B);
        const rgb_t colors[] = {{255, 99, 108}, {255, 224, 112}, {55, 227, 216}, {148, 134, 255}};
        cfg.rgb_count = 8;
        cfg.rgb_delay_ms = 200;
        for (int i = 0; i < cfg.rgb_count; ++i) {
            cfg.rgb_leds[i].color = colors[i / 2];
            cfg.rgb_leds[i].input_num = -1;
        }
        load(ui.tab_LED);
        auto *strip = window.m_ledConfig->findChild<LedRGBConfig *>();
        if (!strip || !strip->isEnabled()) qFatal("Inactive LED strip");
        requiredChild<QListWidget>(strip, "listWidget_leds")->setCurrentRow(4);
        save("argb", strip);
        LedFunction editor(&window);
        editor.setLogButton(1);
        editor.adjustSize();
        editor.show();
        save("led-button", &editor);
    }

    void settings()
    {
        reset();
        load(ui.tab_AdvancedSettings);
        save("settings", &window);
        ui.pushButton_ShowDebug->click();
        // Use fixed demo times instead of introducing a diff on every run.
        auto *log = window.m_debugWindow;
        requiredChild<QTextBrowser>(log, "textBrowser_DebugMsg")->setPlainText("12:00:00.000: FreeJoy connected");
        requiredChild<QTextBrowser>(log, "textBrowser_ButtonsPressLog")->setPlainText("12:00:01.100: Logical button 1 pressed");
        requiredChild<QTextBrowser>(log, "textBrowser_ButtonsUnpressLog")->setPlainText("12:00:01.420: Logical button 1 unpressed");
        save("debug", &window);
        ui.pushButton_ShowDebug->click();
        window.hidDeviceList({{false, "FreeJoy Flasher"}});
        window.flasherConnected();
        window.m_advSettings->flasher()->flasherFound(true);
        save("flasher", &window);
    }

public:
    explicit WikiScreenshots(const QString &dir) : output(dir) {}

    void run()
    {
        if (!output.mkpath(".")) qFatal("Cannot create output directory");
        QSignalSpy ready(window.m_buttonConfig, &ButtonConfig::logicalButtonsCreated);
        window.setAttribute(Qt::WA_DontShowOnScreen);
        window.resize(1311, 827);
        window.show();
        window.activateWindow();
        if (ready.isEmpty() && !ready.wait(15000)) qFatal("Button editor did not finish loading");
        overview();
        controls();
        axes();
        lighting();
        settings();
    }
};

int main(int argc, char **argv)
{
#ifdef Q_OS_LINUX
    if (!qEnvironmentVariableIsSet("QT_QPA_PLATFORM"))
        qputenv("QT_QPA_PLATFORM", "offscreen");
#endif
    qputenv("QT_SCALE_FACTOR", "1");
    QApplication::setStyle(QStyleFactory::create("Fusion"));
    QApplication::setStyle(new InfoProxyStyle(qApp->style()));
    QApplication app(argc, argv);
    if (app.arguments().size() != 2) {
        qCritical("Usage: FreeJoyScreenshots OUTPUT_DIRECTORY");
        return 2;
    }
    QTemporaryDir temp;
    if (!temp.isValid()) return 1;
    QSettings settings(temp.filePath("FreeJoySettings.conf"), QSettings::IniFormat);
    QElapsedTimer clock;
    clock.start();
    DeviceConfig device;
    QTranslator translator;
    gEnv.pApp_start_time = &clock;
    gEnv.pDeviceConfig = &device;
    gEnv.pAppSettings = &settings;
    gEnv.pTranslator = &translator;
    auto font = app.font();
    font.setPointSize(10);
    app.setFont(font);
    WikiScreenshots(app.arguments().at(1)).run();
    return 0;
}
