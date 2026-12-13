#ifndef ENCODERS_H
#define ENCODERS_H

#include <QWidget>

#include "deviceconfig.h"
#include "global.h"

#define ENCODER_TYPE_COUNT 3
namespace Ui {
class Encoders;
}

class Encoders : public QWidget
{
    Q_OBJECT

public:
    explicit Encoders(int encodersNumber, QWidget *parent = nullptr);
    ~Encoders();

    void readFromConfig();
    void writeToConfig(dev_config_t &config) const;

    void retranslateUi();

    int inputA() const;
    int inputB() const;

    void setInputA(int);
    void setInputB(int);

private:
    Ui::Encoders *ui;
    void setUiOnOff();

    int m_encodersNumber;
    int m_input_A;
    int m_input_B;
    QString m_notDefined;

    inline static constexpr const char *m_encoderTypeList[ENCODER_TYPE_COUNT] = {
        QT_TR_NOOP("Encoder 1x"), QT_TR_NOOP("Encoder 2x"), QT_TR_NOOP("Encoder 4x")
    };
};

#endif // ENCODERS_H
