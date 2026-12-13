#include "help.h"
#include <QThread>
#include <QTimer>
#include <QSettings>
#include <QScreen>
#include <QFileDialog>
#include <QDesktopServices>
#include <QSpinBox>
#include <QLineEdit>
#include <QSlider>
#include <cstring>
#include "axescurvesplot.h"
#include "axestobuttonsslider.h"
#include "ledrgbconfig.h"
#include <QCheckBox>
#include <QKeyEvent>
#include <QMessageBox>

#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "windowbar.h"
#include "mousewheelguard.h"
#include "configtofile.h"
#include "selectfolder.h"

#include "common_types.h"
#include "global.h"
#include "deviceconfig.h"
#include "version.h"

#include <QDebug>
#include <QtEndian>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_deviceChanged(false)
//    , m_thread(new QThread)
//    , m_hidDeviceWorker(new HidDevice())
//    , m_pinConfig(new PinConfig(this))
//    , m_buttonConfig(new ButtonConfig(this))
//    , m_ledConfig(new LedConfig(this))
//    , m_encoderConfig(new EncodersConfig(this))
//    , m_shiftRegConfig(new ShiftRegistersConfig(this))
//    , m_axesConfig(new AxesConfig(this))
//    , m_axesCurvesConfig(new AxesCurvesConfig(this))
//    , m_advSettings(new AdvancedSettings(this))
{
    qDebug()<<"main + member initialize time ="<< gEnv.pApp_start_time->elapsed() << "ms";
    QElapsedTimer timer;
    timer.start();

    ui->setupUi(this);
    using Help::Topic;
    Help::attach(Topic::Device, {ui->comboBox_HidDeviceList});
    Help::attach(Topic::Read, {ui->pushButton_ReadConfig});
    Help::attach(Topic::Write, {ui->pushButton_WriteConfig});
    Help::attach(Topic::Profile, {ui->comboBox_Configs, ui->profileTitle});
    Help::attach(Topic::Folder, {ui->toolButton_ConfigsDir});
    Help::attach(Topic::Open, {ui->pushButton_LoadFromFile});
    Help::attach(Topic::Save, {ui->pushButton_SaveToFile});
    Help::attach(Topic::Clear, {ui->pushButton_ResetAllPins});
    Help::attach(Topic::Debug, {ui->pushButton_ShowDebug});
    Help::attach(Topic::Wiki, {ui->pushButton_Wiki});

    m_windowBar = new WindowBar(this);
    setMenuWidget(m_windowBar);
    translateDialogs();

    QMainWindow::setWindowIcon(QIcon(":/Images/icon-32.png"));

    // firmware version
    setWindowTitle(tr("FreeJoy Configurator") + " v" + APP_VERSION);

    // load application config
    loadAppConfig();

    m_thread = new QThread;
    m_hidDeviceWorker = new HidDevice();

    qDebug()<<"before add widgets ="<< timer.restart() << "ms";
                                            //////////////// ADD WIDGETS ////////////////
    // add pin widget
    m_pinConfig = new PinConfig(this);
    ui->layoutV_tabPinConfig->addWidget(m_pinConfig);
    qDebug()<<"pin config load time ="<< timer.restart() << "ms";
    // add button widget
    m_buttonConfig = new ButtonConfig(this);
    ui->layoutV_tabButtonConfig->addWidget(m_buttonConfig);
    qDebug()<<"button config load time ="<< timer.restart() << "ms";
    // add axes widget
    m_axesConfig = new AxesConfig(this);
    ui->layoutV_tabAxesConfig->addWidget(m_axesConfig);
    qDebug()<<"axes config load time ="<< timer.restart() << "ms";
    // add axes curves widget
    m_axesCurvesConfig = new AxesCurvesConfig(this);
    ui->layoutV_tabAxesCurvesConfig->addWidget(m_axesCurvesConfig);
    qDebug()<<"curves config load time ="<< timer.restart() << "ms";
    // add shift registers widget
    m_shiftRegConfig = new ShiftRegistersConfig(this);
    ui->layoutV_tabShiftRegistersConfig->addWidget(m_shiftRegConfig);
    qDebug()<<"shift config load time ="<< timer.restart() << "ms";
    // add encoders widget
    m_encoderConfig = new EncodersConfig(this);
    ui->layoutV_tabEncodersConfig->addWidget(m_encoderConfig);
    updateSectionTitles();
    qDebug()<<"encoder config load time ="<< timer.restart() << "ms";
    // add led widget
    m_ledConfig = new LedConfig(this);
    ui->layoutV_tabLedConfig->addWidget(m_ledConfig);
    qDebug()<<"led config load time ="<< timer.restart() << "ms";
    // host-controlled LED mask -> HID device
    // Use DirectConnection because HidDevice worker thread has no event loop
    connect(m_ledConfig, &LedConfig::hostLedMaskChanged, m_hidDeviceWorker, &HidDevice::sendLedState, Qt::DirectConnection);
    // add advanced settings widget
    m_advSettings = new AdvancedSettings(this);
    ui->layoutV_tabAdvSettings->addWidget(m_advSettings);
    qDebug()<<"advanced settings load time ="<< timer.restart() << "ms";


    setupNavigation();

    // strong focus for mouse wheel
    // без протекта можно при прокручивании страницы случайно навести на комбобокс и изменить его колесом мыши
    // при установке setFocusPolicy(Qt::StrongFocus) и протекта на комбобокс придётся нажать, для прокручивания колесом
    for (auto &&child: this->findChildren<QSpinBox *>())
    {
        child->setFocusPolicy(Qt::StrongFocus);
        child->installEventFilter(new MouseWheelGuard(child));
    }

    for (auto &&child: this->findChildren<QComboBox *>())
    {
        child->setFocusPolicy(Qt::StrongFocus);
        child->installEventFilter(new MouseWheelGuard(child));
    }
    // хз так или сверху исключать?
    for (auto &&comBox: m_pinConfig->findChildren<QComboBox *>())
    {
            comBox->setFocusPolicy(Qt::WheelFocus);
    }
    for (auto &&comBox: m_axesCurvesConfig->findChildren<QComboBox *>())
    {
        comBox->setFocusPolicy(Qt::WheelFocus);
    }
    for (auto &&comBox: m_ledConfig->findChildren<QComboBox *>())
    {
        comBox->setFocusPolicy(Qt::WheelFocus);
    }

                                            //////////////// SIGNASL-SLOTS ////////////////
    // get/send config
    connect(this, &MainWindow::getConfigDone, this, &MainWindow::configReceived);
    connect(this, &MainWindow::sendConfigDone, this, &MainWindow::configSent);


    // buttons pin changed
    connect(m_pinConfig, &PinConfig::totalButtonsValueChanged, m_buttonConfig, &ButtonConfig::setUiOnOff);
    // LEDs changed
    connect(m_pinConfig, &PinConfig::totalLEDsValueChanged, m_ledConfig, &LedConfig::spawnLeds);
    connect(m_pinConfig, &PinConfig::ledPwmSelected, m_ledConfig, &LedConfig::ledPwmSelected);
    connect(m_pinConfig, &PinConfig::ledRgbSelected, m_ledConfig, &LedConfig::ledRgbSelected);
    // encoder changed
    connect(m_buttonConfig, &ButtonConfig::encoderInputChanged, m_encoderConfig, &EncodersConfig::encoderInputChanged);
    // fast encoder
    connect(m_pinConfig, &PinConfig::fastEncoderSelected, m_encoderConfig, &EncodersConfig::fastEncoderSelected);
    // shift registers
    connect(m_pinConfig, &PinConfig::shiftRegSelected, m_shiftRegConfig, &ShiftRegistersConfig::shiftRegSelected);
    // a2b count
    connect(m_axesConfig, &AxesConfig::a2bCountChanged, m_pinConfig, &PinConfig::a2bCountChanged);
    // shift reg buttons count shiftRegsButtonsCount
    connect(m_shiftRegConfig, &ShiftRegistersConfig::shiftRegButtonsCountChanged,
            m_pinConfig, &PinConfig::shiftRegButtonsCountChanged);
    // buttonts/LEDs limit reached
    connect(m_pinConfig, &PinConfig::limitReached, this, &MainWindow::blockWRConfigToDevice);
    // axes source changed//axesSourceChanged
    connect(m_pinConfig, &PinConfig::axesSourceChanged, m_axesConfig, &AxesConfig::addOrDeleteMainSource);
    // language changed
    connect(m_advSettings, &AdvancedSettings::languageChanged, this, &MainWindow::languageChanged);
    // theme changed
    connect(m_advSettings, &AdvancedSettings::themeChanged, this, &MainWindow::themeChanged);
    // font changed
    connect(m_advSettings, &AdvancedSettings::fontChanged, this, &MainWindow::setFont);


    // enter flash mode clicked
    connect(m_advSettings->flasher(), &Flasher::flashModeClicked, this, &MainWindow::deviceFlasherController);
    // flasher found
    connect(m_hidDeviceWorker, &HidDevice::flasherFound, m_advSettings->flasher(), &Flasher::flasherFound);
    // start flash
    connect(m_advSettings->flasher(), &Flasher::startFlash, this, &MainWindow::deviceFlasherController);
    // flash status
    connect(m_hidDeviceWorker, &HidDevice::flashStatus, m_advSettings->flasher(), &Flasher::flashStatus);
    // set selected hid device
    connect(ui->comboBox_HidDeviceList, SIGNAL(currentIndexChanged(int)),
                this, SLOT(hidDeviceListChanged(int)));


    // HID worker
    m_hidDeviceWorker->moveToThread(m_thread);
#ifndef FREEJOY_SCREENSHOTS
    connect(m_thread, &QThread::started, m_hidDeviceWorker, &HidDevice::processData);
#endif

    // Decode reports on the GUI thread, where all readers of paramsReport live.
    connect(m_hidDeviceWorker, &HidDevice::paramsPacketReceived, this,
            [this](const QByteArray &path, const QByteArray &packet) {
        if (path != ui->comboBox_HidDeviceList->currentData(Qt::UserRole + 1).toByteArray()) return;
        const auto *data = reinterpret_cast<const uint8_t *>(packet.constData());
        const int result = ReportConverter::paramReport(data);
        if (result < 0) return;
        getParamsPacket(result == 1);
        if (result == 1 && data[1] == 1) {
            const bool hasHw = memcmp(data + 56, "FJHW", 4) == 0;
            const uint32_t cpuid = hasHw ? qFromLittleEndian<quint32>(data + 60) : 0u;
            if (hasHw != m_hasHwInfo || cpuid != m_hwCpuid) {
                m_hasHwInfo = hasHw;
                m_hwCpuid = cpuid;
                setDeviceStatus(m_deviceState, m_firmwareVersion);
            }
        }
    });
    connect(m_hidDeviceWorker, &HidDevice::deviceConnected, this, &MainWindow::showConnectDeviceInfo);
    connect(m_hidDeviceWorker, &HidDevice::deviceDisconnected, this, &MainWindow::hideConnectDeviceInfo);
    connect(m_hidDeviceWorker, &HidDevice::flasherConnected, this, &MainWindow::flasherConnected);
    connect(m_hidDeviceWorker, &HidDevice::hidDeviceList, this, &MainWindow::hidDeviceList);


    // read config from device
    connect(m_hidDeviceWorker, &HidDevice::configReceived, this, [this](bool success, const dev_config_t &config) {
        if (success && m_transfer == Transfer::Reading)
            gEnv.pDeviceConfig->config = config;
        configReceived(success);
    });
    // write config to device
    connect(m_hidDeviceWorker, &HidDevice::configSent, this, &MainWindow::configSent);


    // load default config // loading will occur after loading buttons config
    // комбобоксы у кнопок заполняются после старта приложения и конфиг должен
    // запускаться сигналом от кнопок
    connect(m_buttonConfig, &ButtonConfig::logicalButtonsCreated, this, &MainWindow::finalInitialization);

    // set theme
    gEnv.pAppSettings->beginGroup("StyleSettings");
    QString style = gEnv.pAppSettings->value("StyleSheet", "dark").toString();
    gEnv.pAppSettings->endGroup();
    if (style == "dark") {
        themeChanged(true);
    } else {
        themeChanged(false);
    }

    m_thread->start();

    qDebug()<<"after widgets load time ="<< timer.elapsed() << "ms";
    qDebug()<<"without style startup time ="<< gEnv.pApp_start_time->elapsed() << "ms";
}

MainWindow::~MainWindow()
{
    saveAppConfig();
    m_hidDeviceWorker->setIsFinish(true);
    m_hidDeviceWorker->deleteLater();
    m_thread->quit();
    m_thread->wait();
    m_thread->deleteLater();
    delete ui;
}




                                              ///////////////////// device reports /////////////////////
// device connected
void MainWindow::showConnectDeviceInfo()
{
    ReportConverter::resetReport();
    setDeviceStatus(DeviceState::Offline);
    blockWRConfigToDevice(true);
    forgetDeviceSettings();
    if (ui->comboBox_HidDeviceList->itemData(ui->comboBox_HidDeviceList->currentIndex()).toInt() != 1) {
        m_deviceChanged = true;
    } else {
        // for old(1.6-) firmware
        blockWRConfigToDevice(true);
        setDeviceStatus(DeviceState::Incompatible);
    }
    m_advSettings->flasher()->deviceConnected(true);
}

// device disconnected
void MainWindow::hideConnectDeviceInfo()
{
    setDeviceStatus(DeviceState::Offline);
    blockWRConfigToDevice(true);
    m_advSettings->flasher()->deviceConnected(false);
    // debug window
    if (m_debugWindow) {
        m_debugWindow->resetPacketsCount();
    }
    // disable curve point
    QTimer::singleShot(3000, this, [&] {   // не лучший способ
        if (ui->pushButton_ReadConfig->isEnabled() == false) {
            m_axesCurvesConfig->deviceStatus(false);
        }
    });
}

// flasher connected
void MainWindow::flasherConnected()
{
    setDeviceStatus(DeviceState::Flasher);
    blockWRConfigToDevice(true);
    m_advSettings->flasher()->deviceConnected(false);
    if (m_debugWindow) {
        m_debugWindow->resetPacketsCount();
    }
    if (ui->pushButton_ReadConfig->isEnabled() == false) {
        m_axesCurvesConfig->deviceStatus(false);
    }
}

// add/delete hid devices to/from combobox
void MainWindow::hidDeviceList(const QList<QPair<bool, QString>> &deviceNames, const QList<QByteArray> &paths)
{
    auto *combo = ui->comboBox_HidDeviceList;
    const QSignalBlocker blocker(combo);
    const auto previous = combo->currentData(Qt::UserRole + 1).toByteArray();
    combo->clear();
    for (int i = 0; i < deviceNames.size(); ++i) {
        const auto &entry = deviceNames[i];
        combo->addItem(entry.first ? "ONLY FLASH " + entry.second : entry.second, entry.first);
        combo->setItemData(i, paths.value(i), Qt::UserRole + 1);
    }
    const int index = paths.indexOf(previous);
    combo->setCurrentIndex(index >= 0 ? index : (deviceNames.isEmpty() ? -1 : 0));
    if (combo->currentData(Qt::UserRole + 1).toByteArray() != previous)
        hidDeviceListChanged(combo->currentIndex());
}

// received device report
void MainWindow::getParamsPacket(bool firmwareCompatible)
{
    if (m_deviceChanged) {
        if (firmwareCompatible == false) {
            blockWRConfigToDevice(true);
            setDeviceStatus(DeviceState::Incompatible);
        } else {
            // set firmware version
            QString str = QString::number(gEnv.pDeviceConfig->paramsReport.firmware_version, 16);
            if (str.size() == 4) {
                setDeviceStatus(DeviceState::Ready, QStringLiteral("v") + str[0] + "." + str[1] + "." + str[2] + "b" + str[3]);
            } else {
                setDeviceStatus(DeviceState::Ready);
            }
            blockWRConfigToDevice(m_pinConfig->limitIsReached());
        }
        m_deviceChanged = false;
    }

    // update button state without delay. fix gamepad_report.raw_button_data[0]
    // из-за задержки может не ловить изменения первых физических 64 кнопок или оставшихся.
    // Например, может подряд попасться gamepad_report.raw_button_data[0] = 0
    // и не видеть оставшиеся физические 64 кнопки.
    if(ui->tab_ButtonConfig->isVisible() == true || m_debugWindow) {
        m_buttonConfig->buttonStateChanged();
    }

    static QElapsedTimer timer;

    if (timer.isValid() == false) {
        timer.start();
    }
    else if (timer.elapsed() > 17)    // update UI every 17ms(~60fps)
    {
        if(ui->tab_LED->isVisible() == true) {
            m_ledConfig->setLedsState();
        }
        if(ui->tab_AxesConfig->isVisible() == true) {
            m_axesConfig->axesValueChanged();
        }
        if(ui->tab_AxesCurves->isVisible() == true) {
            m_axesCurvesConfig->updateAxesCurves();
        }
        timer.restart();
    }
    // debug info
    if (m_debugWindow) {
        m_debugWindow->devicePacketReceived();
    }

    // debug tab
#ifdef QT_DEBUG

#endif
}

// Flasher controller
void MainWindow::deviceFlasherController(bool isStartFlash)
{
    if (isStartFlash)
        m_hidDeviceWorker->flashFirmware(m_advSettings->flasher()->fileArray());
    else
        m_hidDeviceWorker->enterToFlashMode();
}

                                            /////////////////////    CONFIG SLOTS    /////////////////////
void MainWindow::UiReadFromConfig()
{
    // read pin config
    m_pinConfig->readFromConfig();
    // read axes config
    m_axesConfig->readFromConfig();
    // read axes curves config
    m_axesCurvesConfig->readFromConfig();
    // read shift registers config
    m_shiftRegConfig->readFromConfig();
    // read encoder config
    m_encoderConfig->readFromConfig();
    // read LED config
    m_ledConfig->readFromConfig();
    // read adv.settings config
    m_advSettings->readFromConfig();
    // read button config
    m_buttonConfig->readFromConfig();
    updateWriteHighlight();
}

// Use the same conversion as a real write, but exclude firmware metadata,
// unused slots and struct padding from comparisons. Never touch the HID buffer.
QByteArray MainWindow::settingsSnapshot() const
{
    dev_config_t config;
    std::memset(&config, 0, sizeof config);
    collectSettings(config);
    return QByteArray(reinterpret_cast<const char *>(&config), sizeof config);
}

void MainWindow::watchSettings()
{
    // One edit can change several dependent fields. Compare after their slots run.
    m_compareTimer.setSingleShot(true);
    m_compareTimer.setInterval(40);
    connect(&m_compareTimer, &QTimer::timeout, this, &MainWindow::updateWriteHighlight);
    auto changed = [this] {
        if (!m_deviceSettings.isEmpty() && !m_compareTimer.isActive())
            m_compareTimer.start();
    };
    auto *tabs = ui->tabWidget;
    for (auto *spin : tabs->findChildren<QSpinBox *>())
        connect(spin, &QSpinBox::valueChanged, this, changed);
    for (auto *combo : tabs->findChildren<QComboBox *>())
        connect(combo, &QComboBox::currentIndexChanged, this, changed);
    for (auto *button : tabs->findChildren<QAbstractButton *>()) {
        if (button->isCheckable())
            connect(button, &QAbstractButton::toggled, this, changed);
    }
    for (auto *edit : m_advSettings->findChildren<QLineEdit *>())
        connect(edit, &QLineEdit::textChanged, this, changed);
    for (auto *slider : m_axesConfig->findChildren<QSlider *>())
        connect(slider, &QSlider::valueChanged, this, changed);
    for (auto *slider : m_axesConfig->findChildren<AxesToButtonsSlider *>())
        connect(slider, &AxesToButtonsSlider::pointsChanged, this, changed);
    for (auto *curve : m_axesCurvesConfig->findChildren<AxesCurvesPlot *>())
        connect(curve, &AxesCurvesPlot::pointValueChanged, this, changed);
    for (auto *rgb : m_ledConfig->findChildren<LedRGBConfig *>())
        connect(rgb, &LedRGBConfig::settingsChanged, this, changed);
}

void MainWindow::forgetDeviceSettings()
{
    m_compareTimer.stop();
    m_deviceSettings.clear();
    m_submittedSettings.clear();
    m_transfer = Transfer::Idle;
    updateWriteHighlight();
}

void MainWindow::updateWriteHighlight()
{
    const bool pending = !m_deviceSettings.isEmpty() && settingsSnapshot() != m_deviceSettings;
    auto *button = ui->pushButton_WriteConfig;
    if (pending == button->property("pending").toBool())
        return;
    button->setProperty("pending", pending);
    button->style()->unpolish(button);
    button->style()->polish(button);
    updateWriteIcon();
    button->update();
}

void MainWindow::collectSettings(dev_config_t &config) const
{
    m_pinConfig->writeToConfig(config);
    m_axesConfig->writeToConfig(config);
    m_axesCurvesConfig->writeToConfig(config);
    m_shiftRegConfig->writeToConfig(config);
    m_encoderConfig->writeToConfig(config);
    m_ledConfig->writeToConfig(config);
    m_advSettings->writeToConfig(config);
    m_buttonConfig->writeToConfig(config);
}

void MainWindow::UiWriteToConfig()
{
    collectSettings(gEnv.pDeviceConfig->config);
    gEnv.pDeviceConfig->config.firmware_version = FIRMWARE_VERSION;
    // remove device name from registry. sometimes windows does not update the name in gaming devices and has to be deleted in the registry
#ifdef Q_OS_WIN
        qDebug()<<"Remove device OEMName from registry";
        QString path("HKEY_CURRENT_USER\\System\\CurrentControlSet\\Control\\MediaProperties\\PrivateProperties\\Joystick\\OEM\\VID_%1&PID_%2");
        QString path2("HKEY_LOCAL_MACHINE\\SYSTEM\\ControlSet001\\Control\\MediaProperties\\PrivateProperties\\Joystick\\OEM\\VID_%1&PID_%2");
        QSettings(path.arg(QString::number(gEnv.pDeviceConfig->config.vid, 16), QString::number(gEnv.pDeviceConfig->config.pid, 16)),
                  QSettings::NativeFormat).remove("OEMName");
        QSettings(path2.arg(QString::number(gEnv.pDeviceConfig->config.vid, 16), QString::number(gEnv.pDeviceConfig->config.pid, 16)),
                  QSettings::NativeFormat).remove("OEMName");
#endif
}


// load default config
void MainWindow::finalInitialization()
{
    watchSettings();
    // load config files
    QStringList filesList = cfgFilesList(m_cfgDirPath);
    if (filesList.isEmpty() == false) {
        ui->comboBox_Configs->clear();
        ui->comboBox_Configs->addItems(filesList);
        gEnv.pAppSettings->beginGroup("Configs");
        QString lastCfg(gEnv.pAppSettings->value("LastCfg").toString());
        gEnv.pAppSettings->endGroup();
        bool found = false;
        for (int i = 0; i < filesList.size(); ++i) {
            if (filesList[i] == lastCfg) {
                curCfgFileChanged(lastCfg);
                ui->comboBox_Configs->setCurrentIndex(i);
                found = true;
                break;
            }
        }
        if (found == false) {
            ui->comboBox_Configs->setCurrentIndex(0);
            curCfgFileChanged(ui->comboBox_Configs->currentText());
        }
    }  else {
        UiReadFromConfig();
    }

    // select config comboBox // should be after "// load config files"
    connect(ui->comboBox_Configs, &QComboBox::currentTextChanged, this, &MainWindow::curCfgFileChanged);
}

// current cfg file changed
void MainWindow::curCfgFileChanged(const QString &fileName)
{
    QString filePath = m_cfgDirPath + '/' + fileName + ".cfg";
    gEnv.pDeviceConfig->resetConfig();
    ConfigToFile::loadDeviceConfigFromFile(this, filePath, gEnv.pDeviceConfig->config);
    UiReadFromConfig();
}
// get config file list
QStringList MainWindow::cfgFilesList(const QString &dirPath)
{
    QDir dir(dirPath);
    QStringList cfgs = dir.entryList(QStringList() << "*.cfg", QDir::Files);
    for (auto &line : cfgs) {
        line.remove(line.size() - 4, 4);// 4 = ".cfg" characters count
    }
    cfgs.sort(Qt::CaseInsensitive);
    return cfgs;
}


// slot after receiving the config
void MainWindow::configReceived(bool success)
{
#ifdef QT_DEBUG
    gEnv.readFinished = true;
#endif
    if (m_transfer != Transfer::Reading)
        return;
    m_transfer = Transfer::Idle;
    if (success) {
        m_deviceSettings.clear();
        UiReadFromConfig();
        m_deviceSettings = settingsSnapshot();
        // curves pointer activated
        m_axesCurvesConfig->deviceStatus(true);

        // set firmware version
        QString str = QString::number(gEnv.pDeviceConfig->paramsReport.firmware_version, 16);
        if (str.size() == 4) {
            setDeviceStatus(DeviceState::Ready, QStringLiteral("v") + str[0] + "." + str[1] + "." + str[2] + "b" + str[3]);
        }

    }
    showTransferResult(ui->pushButton_ReadConfig, success);
}

void MainWindow::showTransferResult(QPushButton *button, bool success)
{
    const bool reading = button == ui->pushButton_ReadConfig;
    button->setText(success ? (reading ? tr("Received") : tr("Sent")) : tr("Error"));
    button->setStyleSheet(success ? "color: white; background: #097661;" : "color: white; background: #b83250;");
    QTimer::singleShot(1500, this, [this, button] {
        button->setStyleSheet({});
        updateActions();
        if (ui->comboBox_HidDeviceList->currentIndex() >= 0 && !m_pinConfig->limitIsReached()) {
            blockWRConfigToDevice(false);
        }
    });
}

void MainWindow::configSent(bool success)
{
#ifdef QT_DEBUG
    gEnv.readFinished = false;
#endif
    if (m_transfer != Transfer::Writing)
        return;
    m_transfer = Transfer::Idle;
    // Edits made while the transfer was running have not been sent yet.
    if (success && !m_submittedSettings.isEmpty())
        m_deviceSettings = m_submittedSettings;
    m_submittedSettings.clear();
    updateWriteHighlight();
    m_axesCurvesConfig->deviceStatus(true);
    showTransferResult(ui->pushButton_WriteConfig, success);

    // remove device name from registry. sometimes windows does not update the name in gaming devices and has to be deleted in the registry
#ifdef Q_OS_WIN
        qDebug()<<"Remove device OEMName from registry";
        QString path("HKEY_CURRENT_USER\\System\\CurrentControlSet\\Control\\MediaProperties\\PrivateProperties\\Joystick\\OEM\\VID_%1&PID_%2");
        QString path2("HKEY_LOCAL_MACHINE\\SYSTEM\\ControlSet001\\Control\\MediaProperties\\PrivateProperties\\Joystick\\OEM\\VID_%1&PID_%2");
        QSettings(path.arg(QString::number(gEnv.pDeviceConfig->config.vid, 16), QString::number(gEnv.pDeviceConfig->config.pid, 16)),
                  QSettings::NativeFormat).remove("OEMName");
        QSettings(path2.arg(QString::number(gEnv.pDeviceConfig->config.vid, 16), QString::number(gEnv.pDeviceConfig->config.pid, 16)),
                  QSettings::NativeFormat).remove("OEMName");
#endif
}

void MainWindow::blockWRConfigToDevice(bool block)
{
    block = block || m_deviceState != DeviceState::Ready || m_transfer != Transfer::Idle;
    ui->pushButton_ReadConfig->setDisabled(block);
    ui->pushButton_WriteConfig->setDisabled(block);
}



                                            /////////////////////    APP SETTINGS   /////////////////////

void MainWindow::translateDialogs()
{
    qApp->removeTranslator(&m_qtTranslator);
    const auto language = gEnv.pTranslator->language();
    if (!language.isEmpty() && m_qtTranslator.load(QLocale(language), "qtbase", "_", ":/translations"))
        qApp->installTranslator(&m_qtTranslator);
}

// slot language change
void MainWindow::languageChanged(const QString &language)
{
    qDebug()<<"Retranslate UI";

    auto trFunc = [&](const QString &file) {
        if (gEnv.pTranslator->load(file) == false) {
            qWarning()<<"failed to load translate file";
            return false;
        }
        qApp->installTranslator(gEnv.pTranslator);
        ui->retranslateUi(this);
        return true;
    };

    if (language == "english")
    {
        if (gEnv.pTranslator->load(":/NO_FILE_IS_OK!!_DEFAULT_TRANSLATE") == true) {
            qWarning()<<"failed to load translate file";
            return;
        }
        qApp->installTranslator(gEnv.pTranslator);
        ui->retranslateUi(this);
    }
    else if (language == "russian")
    {
        if (trFunc(":/FreeJoyQt_ru") == false) return;
    }
    else if (language == "schinese")
    {
        if (trFunc(":/FreeJoyQt_zh_CN") == false) return;
    }
    else if (language == "deutsch")
    {
        if (trFunc(":/FreeJoyQt_de_DE") == false) return;
    }
    else
    {
        return;
    }

    translateDialogs();
    m_pinConfig->retranslateUi();
    m_buttonConfig->retranslateUi();
    m_ledConfig->retranslateUi();
    m_encoderConfig->retranslateUi();
    m_shiftRegConfig->retranslateUi();
    m_axesConfig->retranslateUi();
    m_axesCurvesConfig->retranslateUi();
    m_advSettings->retranslateUi();
    m_windowBar->retranslateUi();
    updateNavigation();
    setWindowTitle(tr("FreeJoy Configurator") + " v" + APP_VERSION);
    setDeviceStatus(m_deviceState, m_firmwareVersion);
    if (m_debugWindow) {
        m_debugWindow->retranslateUi();
        if (ui->pushButton_ShowDebug->isChecked())
            ui->pushButton_ShowDebug->setToolTip(tr("Hide debug"));
    }
    qDebug()<<"done";
}

// set font
void MainWindow::setFont()
{
    QWidgetList list = QApplication::allWidgets();
    for (QWidget *widget : list) {
        widget->setFont(QApplication::font());
        widget->update();
    }
    updateSectionTitles();
    updateActions();
}

// load app config
void MainWindow::loadAppConfig()
{
    QSettings *appS = gEnv.pAppSettings;
    qDebug()<<"Loading application config";
    // load window settings
    appS->beginGroup("WindowSettings");
    if (!restoreGeometry(appS->value("Geometry").toByteArray()))
        resize(size().boundedTo(screen()->availableGeometry().size()));
    m_debugSplit = appS->value("DebugSplit").toByteArray();
    appS->endGroup();
    // load tab index
    appS->beginGroup("TabIndexSettings");
    ui->tabWidget->setCurrentIndex(appS->value("CurrentIndex", 0).toInt());
    appS->endGroup();
    // load debug window
    appS->beginGroup("OtherSettings");
    ui->pushButton_ShowDebug->setChecked(appS->value("DebugEnable", false).toBool());
    appS->endGroup();
    // load configs dir path
    appS->beginGroup("Configs");
    m_cfgDirPath = appS->value("Path", gEnv.pAppSettings->fileName().remove("FreeJoySettings.conf") + "configs").toString();
    appS->endGroup();

    //debug tab, only for debug build
    #ifdef QT_DEBUG
    #else
        ui->tabWidget->removeTab(ui->tabWidget->indexOf(ui->tab_Debug));
    #endif
    qDebug()<<"Finished loading application config";
}

// save app config
void MainWindow::saveAppConfig()
{
    QSettings *appS = gEnv.pAppSettings;
    qDebug()<<"Saving application config";
    // save tab index
    appS->beginGroup("TabIndexSettings");
    appS->setValue("CurrentIndex",    ui->tabWidget->currentIndex());
    appS->endGroup();
    // save window settings
    appS->beginGroup("WindowSettings");
    appS->setValue("Geometry", saveGeometry());
    appS->setValue("DebugSplit", ui->pushButton_ShowDebug->isChecked()
                                   ? ui->debugSplitter->saveState() : m_debugSplit);
    appS->endGroup();
    // save font settings
    appS->beginGroup("FontSettings");
    appS->setValue("FontSize", QApplication::font().pointSize());
    appS->endGroup();
    // save debug
    appS->beginGroup("OtherSettings");
    appS->setValue("DebugEnable", ui->pushButton_ShowDebug->isChecked());
    appS->endGroup();
    // save configs dir path
    appS->beginGroup("Configs");
    appS->setValue("Path", m_cfgDirPath);
    appS->setValue("LastCfg", ui->comboBox_Configs->currentText());
    appS->endGroup();
    qDebug()<<"done";
}


                                                    ////////////////// buttons //////////////////
// comboBox selected device
void MainWindow::hidDeviceListChanged(int index)
{
    m_transfer = Transfer::Idle;
    forgetDeviceSettings();
    m_deviceChanged = false;
    m_advSettings->flasher()->deviceConnected(false);
    setDeviceStatus(DeviceState::Offline);
    blockWRConfigToDevice(true);
    m_hidDeviceWorker->setSelectedDevice(ui->comboBox_HidDeviceList->itemData(index, Qt::UserRole + 1).toByteArray());
}

// reset all pins
void MainWindow::on_pushButton_ResetAllPins_clicked()
{
    QMessageBox confirm(QMessageBox::Question, {}, tr("Reset all settings? Unsaved changes will be lost."),
                        QMessageBox::Yes | QMessageBox::Cancel, this);
    confirm.QDialog::setWindowTitle(tr("Reset All"));
    confirm.setDefaultButton(QMessageBox::Cancel);
    if (confirm.exec() != QMessageBox::Yes)
        return;

    qDebug()<<"Reset all started";
    gEnv.pDeviceConfig->resetConfig();

    UiReadFromConfig();

    m_pinConfig->resetAllPins();
    qDebug()<<"done";
}

// read config from device
void MainWindow::on_pushButton_ReadConfig_clicked()
{
    qDebug()<<"Read config started";
    m_transfer = Transfer::Reading;
    blockWRConfigToDevice(true);

    m_hidDeviceWorker->getConfigFromDevice();
}

// write config to device
void MainWindow::on_pushButton_WriteConfig_clicked()
{
    if (gEnv.pDeviceConfig->paramsReport.firmware_version < SIMHUB_50_FIRMWARE) {
        dev_config_t candidate{};
        m_ledConfig->writeToConfig(candidate);
        if (candidate.rgb_effect == WS2812B_SIMHUB && candidate.rgb_count > LEGACY_SIMHUB_LEDS) {
            QMessageBox notice(QMessageBox::Warning, {}, tr("More than 20 SimHub LEDs require firmware 1.8.0 or later. Update the device or reduce the LED count before writing."), QMessageBox::Ok, this);
            notice.QDialog::setWindowTitle(QStringLiteral("SimHub"));
            notice.exec();
            return;
        }
    }
    qDebug()<<"Write config started";
    m_transfer = Transfer::Writing;
    if (!m_deviceSettings.isEmpty())
        m_submittedSettings = settingsSnapshot();
    blockWRConfigToDevice(true);  // не успевает блокироваться? таймер

    UiWriteToConfig();
    m_hidDeviceWorker->sendConfigToDevice();
}

// load from file
void MainWindow::on_pushButton_LoadFromFile_clicked()
{
    qDebug()<<"Load from file started";
    QString fileName = QFileDialog::getOpenFileName(this,
        tr("Open Config"), m_cfgDirPath + "/", tr("Config Files (*.cfg)"));

    if (fileName.isEmpty())
        return;

    gEnv.pDeviceConfig->resetConfig();
    ConfigToFile::loadDeviceConfigFromFile(this, fileName, gEnv.pDeviceConfig->config);
    refreshConfigList(QFileInfo(fileName));
    UiReadFromConfig();
    qDebug()<<"done";
}

// save to file
void MainWindow::on_pushButton_SaveToFile_clicked()
{
    qDebug()<<"Save to file started";

    QString tmpStr(ui->comboBox_Configs->currentText());
    if (tmpStr == "") {
        tmpStr = gEnv.pDeviceConfig->config.device_name;
    }

    QFileDialog dialog(this, tr("Save Config"), m_cfgDirPath, tr("Config Files (*.cfg)"));
    dialog.setAcceptMode(QFileDialog::AcceptSave);
    dialog.setDefaultSuffix("cfg");
    dialog.selectFile(tmpStr);
    if (dialog.exec() != QDialog::Accepted || dialog.selectedFiles().isEmpty())
        return;

    const QFileInfo file(dialog.selectedFiles().constFirst());
    UiWriteToConfig();
    ConfigToFile::saveDeviceConfigToFile(file.absoluteFilePath(), gEnv.pDeviceConfig->config);

    refreshConfigList(file);
    qDebug()<<"done";
}

void MainWindow::refreshConfigList(const QFileInfo &selectedFile)
{
    // Refresh the selection without reloading the file or replacing the current edits.
    auto *combo = ui->comboBox_Configs;
    const QSignalBlocker blocker(combo);
    combo->clear();
    combo->addItems(cfgFilesList(m_cfgDirPath));
    const bool local = selectedFile.absoluteDir() == QDir(m_cfgDirPath);
    combo->setCurrentIndex(local ? combo->findText(selectedFile.completeBaseName()) : -1);
    combo->setToolTip(selectedFile.absoluteFilePath());
}

// select configs dir path
void MainWindow::on_toolButton_ConfigsDir_clicked()
{
    SelectFolder dialog(m_cfgDirPath, this);
    if (dialog.exec() == QDialog::Accepted) {
        m_cfgDirPath = dialog.folderPath();
        QSignalBlocker bl(ui->comboBox_Configs);
        ui->comboBox_Configs->clear();
        bl.unblock();
        ui->comboBox_Configs->addItems(cfgFilesList(m_cfgDirPath));
        ui->comboBox_Configs->setCurrentIndex(0);
    }
}

void MainWindow::on_pushButton_ShowDebug_toggled(bool visible)
{
    auto *splitter = ui->debugSplitter;
    if (visible) {
        if (!m_debugWindow) {
            m_debugWindow = new DebugWindow;
            gEnv.pDebugWindow = m_debugWindow;
            splitter->addWidget(m_debugWindow);
            auto *grip = new QFrame;
            grip->setObjectName("debugGrip");
            grip->setFixedSize(44, 4);
            grip->setAttribute(Qt::WA_TransparentForMouseEvents);
            auto *handle = new QHBoxLayout(splitter->handle(1));
            handle->setContentsMargins(0, 0, 0, 0);
            handle->addWidget(grip, 0, Qt::AlignCenter);
        }
        m_debugWindow->show();
        if (!splitter->restoreState(m_debugSplit))
            splitter->setSizes({4 * height(), height()});
    } else if (m_debugWindow) {
        // Hidden splitter children have size zero. Remember the user's split
        // before hiding so reopening also works after an application restart.
        m_debugSplit = splitter->saveState();
        m_debugWindow->hide();
    }
    const auto text = visible ? tr("Hide debug") : tr("Show debug");
    ui->pushButton_ShowDebug->setToolTip(text);
    ui->pushButton_ShowDebug->setAccessibleName(text);
}

// Wiki
void MainWindow::on_pushButton_Wiki_clicked()
{
    QDesktopServices::openUrl(QUrl("https://github.com/FreeJoy-Team/FreeJoyWiki"));
}



void MainWindow::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Control) {
        m_axesCurvesConfig->setExclusive(false);
    }
}

void MainWindow::keyReleaseEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Control) {
        m_axesCurvesConfig->setExclusive(true);
    }
}


////////////////////////////////////////////////// debug tab //////////////////////////////////////////////////
// test buttons in debug tab
#ifdef QT_DEBUG
static dev_config_t testCfg;
#endif
void MainWindow::on_pushButton_TestButton_clicked()
{
#ifdef QT_DEBUG
    on_pushButton_LoadFromFile_clicked();
    testCfg = gEnv.pDeviceConfig->config;
    on_pushButton_WriteConfig_clicked();
#endif
}


void MainWindow::on_pushButton_TestButton_2_clicked()
{
#ifdef QT_DEBUG
    on_pushButton_ReadConfig_clicked();
    QElapsedTimer timer;
    timer.start();
    while (3000 > timer.elapsed()) {
        if (gEnv.readFinished) {
            qDebug()<<"compare before write to file";
            int cmp = memcmp(&testCfg, &gEnv.pDeviceConfig->config, sizeof(dev_config_t));
            if (cmp == 0) {
                qDebug()<<"equal";
            } else {
                qDebug()<<"ERROR. NOT EQUAL! memcmp ="<< cmp;
                return;
            }
            on_pushButton_SaveToFile_clicked();
            on_pushButton_LoadFromFile_clicked();
            qDebug()<<"final compare";
            cmp = memcmp(&testCfg, &gEnv.pDeviceConfig->config, sizeof(dev_config_t));
            if (cmp == 0) {
                qDebug()<<"equal";
            } else {
                qDebug()<<"ERROR. NOT EQUAL! memcmp ="<< cmp;
            }
            break;
        }
        QThread::msleep(50);
    }
#endif
}
