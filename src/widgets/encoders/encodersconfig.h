#ifndef ENCODERSCONFIG_H
#define ENCODERSCONFIG_H

#include <QWidget>

#include "deviceconfig.h"
#include "encoders.h"
#include "global.h"

namespace Ui {
class EncodersConfig;
}

class EncodersConfig : public QWidget
{
    Q_OBJECT

public:
    explicit EncodersConfig(QWidget *parent = nullptr);
    ~EncodersConfig();

    void readFromConfig();
    void writeToConfig(dev_config_t &config) const;

    void retranslateUi();

public slots:
    void encoderInputChanged(int encoder_A, int encoder_B);
    void fastEncoderSelected(const QString &pinGuiName, bool isSelected);

private:
    Ui::EncodersConfig *ui;
    void setUiOnOff();

    QList<Encoders *> m_encodersPtrList;
    int m_encodersInput_A_count;
    int m_encodersInput_B_count;
    QString m_notDefined;

    int m_fastEncoderInput_A;
    int m_fastEncoderInput_B;

    inline static constexpr const char *m_fastEncoderTypeList[ENCODER_TYPE_COUNT] = {
        QT_TR_NOOP("Encoder 1x"), QT_TR_NOOP("Encoder 2x"), QT_TR_NOOP("Encoder 4x")
    };
};

#endif // ENCODERSCONFIG_H
