#ifndef HIDDEVICE_H
#define HIDDEVICE_H

#include <QObject>
#include <mutex>
#include <atomic>
#include <QElapsedTimer>
#include <QByteArray>
#include "common_defines.h"
#include "hidapi.h"
#include "common_types.h"

class HidDevice : public QObject
{
    Q_OBJECT

public:
    void getConfigFromDevice();
    void sendConfigToDevice();
    void sendLedState(uint32_t bitmask);

    void enterToFlashMode();
    void flashFirmware(const QByteArray *firmware);

    void setIsFinish(bool isFinish);
    void setSelectedDevice(const QByteArray &path);

public slots:
    void processData();

signals:
    void deviceDisconnected();
    void deviceConnected();
    void flasherConnected();
    void paramsPacketReceived(const QByteArray &path, const QByteArray &packet);

    void configReceived(bool isSuccess, const dev_config_t &config);
    void configSent(bool isSuccess);

    void hidDeviceList(const QList<QPair<bool, QString>> &deviceNames, const QList<QByteArray> &paths);

    void flasherFound(bool isFound);
    void flashStatus(int status, int percent);

private:
    static constexpr int EnterBootloader = -1;
    hid_device *m_paramsRead = nullptr;
    QByteArray m_selectedPath;
    int m_currentWork = REPORT_ID_PARAM;
    std::atomic_bool m_isFinish{false};
    uint32_t m_ledState = 0;
    dev_config_t m_outgoingConfig{};

    bool isSelected(const QByteArray &path) const;
    bool exchange(const QByteArray &active, const uint8_t *packet, int length, uint8_t expected,
                  uint8_t *buffer, const QElapsedTimer &total);
    void readConfigFromDevice(const QByteArray &active, uint8_t *buffer);
    void writeConfigToDevice(const QByteArray &active, uint8_t *buffer);
    void flashFirmwareToDevice();

    QByteArray m_flasherPath;
    QByteArray m_firmware;

    mutable std::mutex m_mutex;
};

#endif // HIDDEVICE_H
