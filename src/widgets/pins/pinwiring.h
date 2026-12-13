#pragma once

#include <QByteArray>
#include <QString>

struct PinWiring {
    QByteArray svg;
    bool separatePower = false;
};

PinWiring pinWiring(int type, const QString &pin);
