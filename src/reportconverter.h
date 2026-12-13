#ifndef REPORTCONVERTER_H
#define REPORTCONVERTER_H

#include "stdint.h"
#include "common_types.h"

#define BUFFERSIZE 64

namespace ReportConverter
{
    int paramReport(const uint8_t *paramsBuffer);
    void resetReport();

    void getConfigFromDevice(uint8_t *hidBuffer, dev_config_t &config);
    void sendConfigToDevice(uint8_t *hidBuf, uint8_t requestConfigNumber, const dev_config_t &config);
}

#endif // REPORTCONVERTER_H
