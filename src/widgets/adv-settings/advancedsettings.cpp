#include "help.h"
#include "advancedsettings.h"
#include "ui_advancedsettings.h"

//#include <QFile>
#include <QComboBox>
#include <QFileDialog>
#include <QMessageBox>
#include <QSettings>
#include <QTextStream>
#include <QTimer>
#include <QProcess>

#include "version.h"
#include "deviceconfig.h"
#include "global.h"

#include <QDebug>

AdvancedSettings::AdvancedSettings(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::AdvancedSettings)
{
    ui->setupUi(this);
    using Help::Topic;
    Help::attach(Topic::UsbName, {ui->text_DeviceUSBName, ui->lineEdit_DeviceUSBName});
    Help::attach(Topic::UsbPeriod, {ui->text_USBExchangePeriod, ui->spinBox_USBExchangePeriod});
    Help::attach(Topic::UsbId, {ui->text_VID, ui->text_PID, ui->lineEdit_VID, ui->lineEdit_PID});
    Help::attach(Topic::RemoveName, {ui->text_removeName, ui->pushButton_removeName});
    Help::attach(Topic::Language, {ui->pushButton_LangEnglish, ui->pushButton_LangRussian,
                              ui->pushButton_LangSChinese, ui->pushButton_LangDeutsch});
    Help::attach(Topic::Restart, {ui->pushButton_RestartApp});
    Help::attach(Topic::Theme, {ui->text_Theme, ui->widget_StyleSwitch});
    Help::attach(Topic::Font, {ui->text_FontSize, ui->spinBox_FontSize});
    Help::attach(Topic::About, {ui->pushButton_About});

    m_flasher = new Flasher(this);
    ui->layoutH_Flasher->addWidget(m_flasher);

    ui->spinBox_FontSize->setValue(QApplication::font().pointSize());

    const auto toolTipsKey = QStringLiteral("OtherSettings/ShowToolTips");
    const bool showToolTips = gEnv.pAppSettings->value(toolTipsKey, true).toBool();
    ui->checkBox_ShowToolTips->setChecked(showToolTips);
    Help::setToolTipsEnabled(showToolTips);
    connect(ui->checkBox_ShowToolTips, &QCheckBox::toggled, this, [toolTipsKey](bool enabled) {
        Help::setToolTipsEnabled(enabled);
        gEnv.pAppSettings->setValue(toolTipsKey, enabled);
    });

    gEnv.pAppSettings->beginGroup("StyleSettings");
    QString style = gEnv.pAppSettings->value("StyleSheet", "dark").toString();
    gEnv.pAppSettings->endGroup();
    if (style == "dark") {
        ui->widget_StyleSwitch->setChecked(true);
    } else {
        ui->widget_StyleSwitch->setChecked(false);
    }
    connect(ui->widget_StyleSwitch, &SwitchButton::stateChanged, this, &AdvancedSettings::themeChanged);

#ifndef Q_OS_WIN
    ui->text_removeName->setHidden(true);
    ui->pushButton_removeName->setHidden(true);
    ui->info_removeName->hide();
#endif

    const auto language = gEnv.pAppSettings->value("LanguageSettings/Language", "english").toString();
    if (language == "russian")
        ui->pushButton_LangRussian->setChecked(true);
    else if (language == "schinese")
        ui->pushButton_LangSChinese->setChecked(true);
    else if (language == "deutsch")
        ui->pushButton_LangDeutsch->setChecked(true);
    else
        ui->pushButton_LangEnglish->setChecked(true);
}

AdvancedSettings::~AdvancedSettings()
{
    delete ui;
}

void AdvancedSettings::retranslateUi()
{
    ui->retranslateUi(this);
    m_flasher->retranslateUi();
}

Flasher *AdvancedSettings::flasher() const
{
    return m_flasher;
}

void AdvancedSettings::on_pushButton_LangEnglish_clicked()
{
    gEnv.pAppSettings->beginGroup("LanguageSettings");
    gEnv.pAppSettings->setValue("Language", "english");
    gEnv.pAppSettings->endGroup();

    emit languageChanged("english");
}

void AdvancedSettings::on_pushButton_LangRussian_clicked()
{
    gEnv.pAppSettings->beginGroup("LanguageSettings");
    gEnv.pAppSettings->setValue("Language", "russian");
    gEnv.pAppSettings->endGroup();

    emit languageChanged("russian");
}

void AdvancedSettings::on_pushButton_LangSChinese_clicked()
{
    gEnv.pAppSettings->beginGroup("LanguageSettings");
    gEnv.pAppSettings->setValue("Language", "schinese");
    gEnv.pAppSettings->endGroup();

    emit languageChanged("schinese");
}

void AdvancedSettings::on_pushButton_LangDeutsch_clicked()
{
    gEnv.pAppSettings->beginGroup("LanguageSettings");
    gEnv.pAppSettings->setValue("Language", "deutsch");
    gEnv.pAppSettings->endGroup();

    emit languageChanged("deutsch");
}

void AdvancedSettings::on_pushButton_RestartApp_clicked()
{
    qApp->quit();
    QProcess::startDetached(qApp->arguments()[0], qApp->arguments());
}

void AdvancedSettings::on_spinBox_FontSize_valueChanged(int fontSize)
{
    QFont defaultFont = QApplication::font();
    defaultFont.setPointSize(fontSize);
    qApp->setFont(defaultFont);

    emit fontChanged();
}


// about
void AdvancedSettings::on_pushButton_About_clicked()
{
    const QString version("<p align=\"center\">FreeJoyConfiguratorQt v" + QStringLiteral(APP_VERSION) + " ");
    const QString source = tr("<br>Built with Qt %1 (%2)<br>"
                              R"(Source code available under GPLv3 on <a style="color: #03A9F4; text-decoration:none;"
                                href="https://github.com/FreeJoy-Team/FreeJoyConfiguratorQt">Github</a><br>)")
                               .arg(QT_VERSION_STR, QSysInfo::buildCpuArchitecture()); //"Copyright © %3 Reksotiv and contributors"//, "2021"

    const QString wiki(tr(R"(<br>Check <a style="color: #03A9F4; text-decoration:none;"
                            href="https://github.com/FreeJoy-Team/FreeJoyWiki">our wiki </a>
                            for detailed instructions.)"));
    QMessageBox about(QMessageBox::NoIcon, {}, version + source + wiki,
                      QMessageBox::Ok, this);
    about.QDialog::setWindowTitle(tr("About FreeJoyQt"));
    about.setTextFormat(Qt::RichText);
    about.setTextInteractionFlags(Qt::TextBrowserInteraction);
    about.exec();
}

// remove name from registry
void AdvancedSettings::on_pushButton_removeName_clicked()
{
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


void AdvancedSettings::readFromConfig()
{
    // PID
    ui->lineEdit_VID->setText(QString::number(gEnv.pDeviceConfig->config.vid, 16).toUpper().rightJustified(4, '0'));
    // PID
    //ui->lineEdit_PID->setInputMask("HHHH");
    ui->lineEdit_PID->setText(QString::number(gEnv.pDeviceConfig->config.pid, 16).toUpper().rightJustified(4, '0'));
    // device name
    ui->lineEdit_DeviceUSBName->setText(gEnv.pDeviceConfig->config.device_name);
    // usb exchange period
    ui->spinBox_USBExchangePeriod->setValue(gEnv.pDeviceConfig->config.exchange_period_ms);
}

void AdvancedSettings::writeToConfig(dev_config_t &config) const
{
    // VID
    config.vid = uint16_t(ui->lineEdit_VID->text().toInt(nullptr, 16));
    // PID
    config.pid = uint16_t(ui->lineEdit_PID->text().toInt(nullptr, 16));
    // device name
    std::string tmp_string = ui->lineEdit_DeviceUSBName->text().toStdString();
    for (uint i = 0; i < sizeof(config.device_name); i++) {
        if (i < tmp_string.size()) {
            config.device_name[i] = tmp_string[i];
        } else {
            config.device_name[i] = '\0';
        }
    }
    // usb exchange period
    config.exchange_period_ms = uint8_t(ui->spinBox_USBExchangePeriod->value());
}
