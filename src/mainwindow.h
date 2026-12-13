#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTimer>
#include <QFileInfo>
#include <QSettings>
#include <QTranslator>

#include "hiddevice.h"
#include "reportconverter.h"

#include "advancedsettings.h"
#include "axesconfig.h"
#include "axescurvesconfig.h"
#include "buttonconfig.h"
#include "debugwindow.h"
#include "encodersconfig.h"
#include "ledconfig.h"
#include "pinconfig.h"
#include "shiftregistersconfig.h"
#include "switchbutton.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class WindowBar;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

signals:
    void getConfigDone(bool success);
    void sendConfigDone(bool success);

private slots:
    void showConnectDeviceInfo();
    void hideConnectDeviceInfo();
    void flasherConnected();
    //void getParamsPacket(uint8_t *buffer);
    void getParamsPacket(bool firmwareCompatible);

    void configReceived(bool success);
    void configSent(bool success);
    void blockWRConfigToDevice(bool block);

    void deviceFlasherController(bool isStartFlash);

    void hidDeviceList(const QList<QPair<bool, QString>> &deviceNames, const QList<QByteArray> &paths = {});
    void hidDeviceListChanged(int index);

    void languageChanged(const QString &language);
    void setFont();

    void finalInitialization();

    void on_pushButton_ResetAllPins_clicked();

    void on_pushButton_ReadConfig_clicked();
    void on_pushButton_WriteConfig_clicked();

    void on_pushButton_SaveToFile_clicked();
    void on_pushButton_LoadFromFile_clicked();

    void on_pushButton_ShowDebug_toggled(bool visible);

    void on_pushButton_TestButton_clicked();
    void on_pushButton_TestButton_2_clicked();

    void on_pushButton_Wiki_clicked();

    void themeChanged(bool dark);

    void on_toolButton_ConfigsDir_clicked();

protected:
    void resizeEvent(QResizeEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;

private:
#ifdef FREEJOY_SCREENSHOTS
    friend class WikiScreenshots;
#endif
    Ui::MainWindow *ui;
    WindowBar *m_windowBar = nullptr;
    QTranslator m_qtTranslator;
    void translateDialogs();

    QThread *m_thread;
    HidDevice *m_hidDeviceWorker;


    PinConfig *m_pinConfig;
    ButtonConfig *m_buttonConfig;
    LedConfig *m_ledConfig;
    EncodersConfig *m_encoderConfig;
    ShiftRegistersConfig *m_shiftRegConfig;
    AxesConfig *m_axesConfig;
    AxesCurvesConfig *m_axesCurvesConfig;
    AdvancedSettings *m_advSettings;

    DebugWindow *m_debugWindow = nullptr;
    QByteArray m_debugSplit;

    bool m_deviceChanged;

    void setupNavigation();
    void updateNavigation();
    void updateActions();
    void updateSectionTitles();
    enum class DeviceState { Offline, Incompatible, Flasher, Ready };
    DeviceState m_deviceState = DeviceState::Offline;
    QString m_firmwareVersion;
    bool m_hasHwInfo = false;
    uint32_t m_hwCpuid = 0;
    void setDeviceStatus(DeviceState state, const QString &version = {});
    void refreshConfigList(const QFileInfo &selectedFile);
    void showTransferResult(QPushButton *button, bool success);


    QString m_cfgDirPath;
    void curCfgFileChanged(const QString &fileName);
    QStringList cfgFilesList(const QString &dirPath);
    void UiReadFromConfig();
    void UiWriteToConfig();
    void collectSettings(dev_config_t &config) const;

    enum class Transfer { Idle, Reading, Writing };
    Transfer m_transfer = Transfer::Idle;
    QByteArray m_deviceSettings;
    QByteArray m_submittedSettings;
    QTimer m_compareTimer;
    QByteArray settingsSnapshot() const;
    void watchSettings();
    void forgetDeviceSettings();
    void updateWriteHighlight();
    void updateWriteIcon();

    void loadAppConfig();
    void saveAppConfig();
};
#endif // MAINWINDOW_H
