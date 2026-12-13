#include <QThread>
#include <QDebug>
#include <QElapsedTimer>
#include <QMap>
#include <thread>
#include "hiddevice.h"
#include "hidapi.h"
#include "common_defines.h"
#include "reportconverter.h"
#include "deviceconfig.h"
#include "global.h"
#include "firmwareupdater.h"

static const int DEVICE_SEARCH_DELAY = 1000; // ms
static const int OLD_FIRMWARE_VID = 0x0483;
// Since FreeJoy 1.7 the application uses report 5 but the bootloader still uses 4.
static const int REPORT_ID_FLASH = 4;

namespace {
using Devices = QMap<QByteArray, QPair<bool, QString>>;
const QString flasherName = QStringLiteral("FreeJoy Flasher");

bool isConfigInterface(const hid_device_info &info)
{
    if (info.interface_number != 1) return false;
#ifdef Q_OS_WIN
    return info.usage_page == 0xff00 && info.usage == 1;
#else
    return true; // Some hidraw backends do not populate usage.
#endif
}

bool isLegacyInterface(const hid_device_info &info)
{
    return info.interface_number <= 0 && info.vendor_id == OLD_FIRMWARE_VID
            && (!info.usage_page || (info.usage_page == 1 && info.usage == 4));
}

Devices discover(Devices &previous, QByteArray &flasher)
{
#ifdef Q_OS_WIN
    // HidD_Get*String performs real EP0 transfers. Skip the joystick
    // collection of composite devices and already identified paths.
    auto filter = [](const hid_device_info *info, void *context) -> int {
        const auto &known = *static_cast<const Devices *>(context);
        return (isConfigInterface(*info) || (isLegacyInterface(*info) && info->interface_number < 0))
                && !known.contains(info->path);
    };
    auto *list = hid_enumerate_filtered(filter, &previous);
#else
    auto *list = hid_enumerate(0, 0);
#endif
    Devices found;
    for (auto *info = list; info; info = info->next) {
        if (!info->path) continue;
        const QByteArray path(info->path);
        const auto manufacturer = QString::fromWCharArray(info->manufacturer_string);
        const auto product = QString::fromWCharArray(info->product_string);
        if (product == flasherName && manufacturer == QStringLiteral("STMicroelectronics")
            && isLegacyInterface(*info)) {
            flasher = path;
            break;
        }
        // A missing string can preserve an existing entry, never create one.
        if (manufacturer.isEmpty() && previous.contains(path)) {
            found.insert(path, previous.value(path));
        } else if (isConfigInterface(*info) && manufacturer == QStringLiteral("FreeJoy")) {
            found.insert(path, {false, product.isEmpty() ? manufacturer : product});
        } else if (isLegacyInterface(*info) && manufacturer == QStringLiteral("STMicroelectronics")
                   && !product.isEmpty()) {
            found.insert(path, {true, product});
        }
    }
    hid_free_enumeration(list);
    return found;
}

hid_device *openVerified(const QByteArray &path, bool legacy)
{
    auto *handle = hid_open_path(path.constData());
    if (!handle) return nullptr;
    // Windows can reuse the same interface path after a physical swap.
    // Always check the actual handle before sending even the first request.
    wchar_t name[128]{};
    if (hid_get_manufacturer_string(handle, name, 127) < 0 ||
        QString::fromWCharArray(name) != (legacy ? QStringLiteral("STMicroelectronics") : QStringLiteral("FreeJoy"))) {
        hid_close(handle);
        return nullptr;
    }
    return handle;
}
}

void HidDevice::processData()
{
    Devices discovered;
    QByteArray flasher, refresh;
    std::thread search([&] {
        Devices known;
        while (!m_isFinish) {
            QByteArray boot;
            {
                std::lock_guard<std::mutex> lock(m_mutex);
                if (!refresh.isEmpty()) {
                    known.remove(refresh);
                    refresh.clear();
                }
            }
            auto next = discover(known, boot);
            {
                std::lock_guard<std::mutex> lock(m_mutex);
                discovered = known = next;
                flasher = boot;
            }
            for (int i = 0; i < DEVICE_SEARCH_DELAY && !m_isFinish; i += 50)
                QThread::msleep(50);
        }
    });

    Devices displayed;
    QByteArray active;
    bool legacy = false;
    QElapsedTimer request, lastPacket;
    uint8_t buffer[BUFFERSIZE]{};
    const uint8_t paramsRequest[] = {REPORT_ID_PARAM, 0}; // report ID + one data byte
    auto closeDevice = [&] {
        if (m_paramsRead) hid_close(m_paramsRead);
        m_paramsRead = nullptr;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            refresh = active; // The product name can change on reboot.
        }
        active.clear();
        request.invalidate();
        lastPacket.invalidate();
        emit deviceDisconnected();
    };

    while (!m_isFinish) {
        Devices devices;
        QByteArray boot, selected;
        int work;
        uint32_t leds;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            devices = discovered;
            boot = flasher;
            selected = m_selectedPath;
            work = m_currentWork;
            leds = m_ledState;
            m_currentWork = REPORT_ID_PARAM;
        }
        if (!boot.isEmpty()) devices.clear();
        if (!active.isEmpty() && (active != selected || !devices.contains(active)))
            closeDevice();

        if (boot != m_flasherPath || displayed != devices) {
            if (!m_flasherPath.isEmpty()) emit flasherFound(false);
            displayed = devices;
            m_flasherPath = boot;
            if (!boot.isEmpty()) {
                emit hidDeviceList({{false, flasherName}}, {boot});
                emit flasherConnected();
                emit flasherFound(true);
            } else {
                emit hidDeviceList(devices.values(), devices.keys());
                if (devices.isEmpty()) emit deviceDisconnected();
            }
        }
        if (!boot.isEmpty()) {
            if (work == REPORT_ID_FIRMWARE && selected == boot)
                flashFirmwareToDevice();
            QThread::msleep(100);
            continue;
        }
        if (!devices.contains(selected)) {
            QThread::msleep(50);
            continue;
        }
        if (!m_paramsRead) {
            legacy = devices.value(selected).first;
            m_paramsRead = openVerified(selected, legacy);
            if (!m_paramsRead) {
                {
                    std::lock_guard<std::mutex> lock(m_mutex);
                    refresh = selected;
                }
                QThread::msleep(500);
                continue;
            }
            active = selected;
            emit deviceConnected();
            lastPacket.start();
            work = REPORT_ID_PARAM; // Never carry an operation across a reconnect.
        }
        if (work == EnterBootloader) {
            uint8_t command[BUFFERSIZE] = {uint8_t(legacy ? REPORT_ID_FLASH : REPORT_ID_FIRMWARE)};
            memcpy(command + 1, "bootloader run", 14);
            hid_write(m_paramsRead, command, sizeof command);
        } else if (legacy) {
            QThread::msleep(100);
        } else if (work == REPORT_ID_CONFIG_IN) {
            readConfigFromDevice(active, buffer);
            lastPacket.restart();
            request.invalidate();
        } else if (work == REPORT_ID_CONFIG_OUT) {
            writeConfigToDevice(active, buffer);
            closeDevice();
            QThread::msleep(300);
        } else if (work == REPORT_ID_LED_HOST_CONTROL) {
            uint8_t packet[BUFFERSIZE] = {REPORT_ID_LED_HOST_CONTROL};
            for (int i = 0; i < 4; ++i) packet[1 + i] = uint8_t(leds >> (8 * i));
            if (hid_write(m_paramsRead, packet, sizeof packet) < 0) closeDevice();
        } else {
            if (!request.isValid() || request.hasExpired(5000)) {
                if (hid_write(m_paramsRead, paramsRequest, sizeof paramsRequest) < 0) {
                    closeDevice();
                    continue;
                }
                request.start();
            }
            const int count = hid_read_timeout(m_paramsRead, buffer, sizeof buffer, 100);
            if (count == BUFFERSIZE && buffer[0] == REPORT_ID_PARAM && buffer[1] <= 1) {
                lastPacket.restart();
                emit paramsPacketReceived(active, QByteArray(reinterpret_cast<char *>(buffer), count));
            } else if (count < 0 || lastPacket.hasExpired(6000)) {
                closeDevice();
                QThread::msleep(250);
            }
        }
    }
    if (m_paramsRead) hid_close(m_paramsRead);
    search.join();
}

void HidDevice::setSelectedDevice(const QByteArray &path)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (path != m_selectedPath) m_currentWork = REPORT_ID_PARAM;
    m_selectedPath = path;
}

// stop processData()
void HidDevice::setIsFinish(bool isFinish)
{
    m_isFinish = isFinish;
}

bool HidDevice::isSelected(const QByteArray &path) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_selectedPath == path;
}

// Both transactions are stop-and-wait. A timeout is not a new report.
bool HidDevice::exchange(const QByteArray &active, const uint8_t *packet, int length, uint8_t expected,
                         uint8_t *buffer, const QElapsedTimer &total)
{
    while (!m_isFinish && isSelected(active) && !total.hasExpired(5000)) {
        if (hid_write(m_paramsRead, packet, length) < 0) return false;
        QElapsedTimer retry;
        retry.start();
        while (!m_isFinish && isSelected(active) && !retry.hasExpired(250)) {
            const int n = hid_read_timeout(m_paramsRead, buffer, BUFFERSIZE, 80);
            if (n < 0) return false;
            if (n < 2 || buffer[0] != packet[0]) continue;
            if (packet[0] == REPORT_ID_CONFIG_IN && n != BUFFERSIZE) continue;
            if (buffer[1] == expected) return true;
            if (buffer[1] == 0xfe) return false;
        }
    }
    return false;
}

static constexpr int configPackets = (sizeof(dev_config_t) + 61) / 62;

void HidDevice::readConfigFromDevice(const QByteArray &active, uint8_t *buffer)
{
    dev_config_t incoming{};
    QElapsedTimer timer;
    timer.start();
    for (uint8_t part = 1; part <= configPackets; ++part) {
        const uint8_t request[] = {REPORT_ID_CONFIG_IN, part};
        if (!exchange(active, request, sizeof request, part, buffer, timer)) {
            emit configReceived(false, {});
            return;
        }
        ReportConverter::getConfigFromDevice(buffer, incoming);
    }
    emit configReceived(isSelected(active), incoming);
}

void HidDevice::writeConfigToDevice(const QByteArray &active, uint8_t *buffer)
{
    dev_config_t outgoing;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        outgoing = m_outgoingConfig;
    }
    QElapsedTimer timer;
    timer.start();
    uint8_t packet[BUFFERSIZE] = {REPORT_ID_CONFIG_OUT, 0};
    for (uint8_t part = 1; part <= configPackets; ++part) {
        if (!exchange(active, packet, sizeof packet, part, buffer, timer)) {
            emit configSent(false);
            return;
        }
        memset(packet, 0, sizeof packet);
        ReportConverter::sendConfigToDevice(packet, part, outgoing);
    }
    if (!isSelected(active)) {
        emit configSent(false);
        return;
    }
    // The last packet commits flash and resets the board. Never retry it.
    if (hid_write(m_paramsRead, packet, sizeof packet) < 0) {
        emit configSent(false);
        return;
    }
    timer.restart();
    while (!m_isFinish && isSelected(active) && !timer.hasExpired(2000)) {
        const int n = hid_read_timeout(m_paramsRead, buffer, BUFFERSIZE, 100);
        if (n < 0) break;
        if (n >= 2 && buffer[0] == REPORT_ID_CONFIG_OUT && buffer[1] == 0xfe) {
            emit configSent(false);
            return;
        }
    }
    emit configSent(true);
}

// flash firmware
void HidDevice::flashFirmwareToDevice()
{
    QByteArray image;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        image = m_firmware;
    }
    if (m_flasherPath.isEmpty() == false)
    {
        hid_device* flasher = hid_open_path(m_flasherPath);
        wchar_t manufacturer[128]{};
        wchar_t product[128]{};
        if (!flasher || hid_get_manufacturer_string(flasher, manufacturer, 127) < 0 ||
            QString::fromWCharArray(manufacturer) != QStringLiteral("STMicroelectronics") ||
            hid_get_product_string(flasher, product, 127) < 0 ||
            QString::fromWCharArray(product) != flasherName) {
            if (flasher) hid_close(flasher);
            emit flashStatus(666, 0);
            return;
        }
        qint64 millis;
        QElapsedTimer time;
        time.start();
        millis = time.elapsed();
        uint8_t flash_buffer[BUFFERSIZE]{};
        uint16_t length = uint16_t(image.size());
        uint16_t crc16 = FirmwareUpdater::computeChecksum(&image);
        int update_percent = 0;

        flash_buffer[0] = REPORT_ID_FLASH;
        flash_buffer[1] = 0;
        flash_buffer[2] = 0;
        flash_buffer[3] = 0;
        flash_buffer[4] = uint8_t(length & 0xFF);
        flash_buffer[5] = uint8_t(length >> 8);
        flash_buffer[6] = uint8_t(crc16 & 0xFF);
        flash_buffer[7] = uint8_t(crc16 >> 8);

        hid_write(flasher, flash_buffer, BUFFERSIZE);

        int res = 0;
        uint8_t buffer[BUFFERSIZE]{};
        while (!m_isFinish && time.elapsed() < millis + 50000)
        {
            res = hid_read_timeout(flasher, buffer, BUFFERSIZE, 5000);
            if (res < 0) break;
            if (res < 3 || buffer[0] != REPORT_ID_FLASH) continue;
            uint16_t cnt = uint16_t(buffer[1] << 8 | buffer[2]);
            if ((cnt & 0xF000) == 0xF000)  // status packet
            {
                //qDebug()<<"ERROR";
                if (cnt == 0xF001)  // firmware size error
                {
                    hid_close(flasher);
                    emit flashStatus(SIZE_ERROR, update_percent);
                    return;
                }
                else if (cnt == 0xF002) // CRC error
                {
                    hid_close(flasher);
                    emit flashStatus(CRC_ERROR, update_percent);
                    return;
                }
                else if (cnt == 0xF003) // flash erase error
                {
                    hid_close(flasher);
                    emit flashStatus(ERASE_ERROR, update_percent);
                    return;
                }
                else if (cnt == 0xF000) // OK
                {
                    hid_close(flasher);
                    emit flashStatus(FINISHED, update_percent);
                    return;
                }
            }
            else
            {
                if (!cnt || (cnt - 1) * 60 >= image.size()) {
                    hid_close(flasher);
                    emit flashStatus(666, update_percent);
                    return;
                }
                qDebug()<<"Firmware packet requested:"<<cnt;

                flash_buffer[0] = REPORT_ID_FLASH;
                flash_buffer[1] = uint8_t(cnt >> 8);
                flash_buffer[2] = uint8_t(cnt & 0xFF);
                flash_buffer[3] = 0;

                if (cnt * 60 < image.size())
                {
                    memcpy(flash_buffer +4, image.constData() + (cnt - 1) * 60, 60);
                    update_percent = ((cnt - 1) * 60 * 100 / image.size());
                    hid_write(flasher, flash_buffer, 64);
                    emit flashStatus(IN_PROCESS, update_percent);

                    qDebug()<<"Firmware packet sent:"<<cnt;
                }
                else
                {
                    memcpy(flash_buffer +4, image.constData() + (cnt - 1) * 60, image.size() - (cnt - 1) * 60);
                    update_percent = 0;
                    hid_write(flasher, flash_buffer, 64);
                    emit flashStatus(IN_PROCESS, update_percent);

                    qDebug()<<"Firmware packet sent:"<<cnt;
                }
            }
        }
        hid_close(flasher);
        emit flashStatus(666, update_percent);
    }
}

// button "get config" clicked
void HidDevice::getConfigFromDevice()
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_currentWork = REPORT_ID_CONFIG_IN;
}
// button "send config" clicked
void HidDevice::sendConfigToDevice()
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_outgoingConfig = gEnv.pDeviceConfig->config;
    // 1.7.3 has the same layout but checks the version on the first packet.
    m_outgoingConfig.firmware_version = gEnv.pDeviceConfig->paramsReport.firmware_version;
    m_currentWork = REPORT_ID_CONFIG_OUT;
}

void HidDevice::sendLedState(uint32_t bitmask)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_currentWork != REPORT_ID_PARAM) return;
    m_ledState = bitmask;
    m_currentWork = REPORT_ID_LED_HOST_CONTROL;
}
// button "flash firmware" clicked
void HidDevice::flashFirmware(const QByteArray* firmware)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_firmware = *firmware;
    m_currentWork = REPORT_ID_FIRMWARE;
}

void HidDevice::enterToFlashMode()
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_currentWork = EnterBootloader;
}
