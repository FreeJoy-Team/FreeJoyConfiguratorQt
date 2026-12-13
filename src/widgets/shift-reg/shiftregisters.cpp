#include "help.h"
#include "shiftregisters.h"
#include "ui_shiftregisters.h"
#include <cmath>

QString ShiftRegisters::m_notDefined = nullptr;

ShiftRegisters::ShiftRegisters(int shiftRegNumber, QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::ShiftRegisters)
{
    ui->setupUi(this);
    using Help::Topic;
    Help::attach(Topic::Registers, {ui->label_ShiftIndex, ui->text_registersCount, ui->label_RegistersCount,
                              ui->text_buttonCount, ui->spinBox_ButtonCount, ui->text_shiftRegisterType});
    Help::attach(Topic::Latch, {ui->text_latchPin, ui->label_LatchPin});
    Help::attach(Topic::Clock, {ui->text_clkPin, ui->label_ClkPin});
    Help::attach(Topic::Data, {ui->text_dataPin, ui->label_DataPin});
    Help::choices(ui->comboBox_ShiftRegType, {Topic::PullDown, Topic::PullDown, Topic::PullUp, Topic::PullUp});

    // для перевода при старте приложения, надо определить после старта транслятора
    if (m_notDefined == nullptr) {
        m_notDefined = tr("Not defined");
    }

    m_buttonsCount = 0;
    m_latchPin = 0;
    m_clkPin = 0;
    m_dataPin = 0;
    m_shiftRegNumber = shiftRegNumber;
    ui->label_ShiftIndex->setNum(shiftRegNumber + 1);

    for (int i = 0; i < SHIFT_REG_TYPES; ++i) {
        ui->comboBox_ShiftRegType->addItem(m_shiftRegistersList[i].guiName);
        ui->label_DataPin->setText(m_notDefined);
        ui->label_ClkPin->setText(m_notDefined);
        ui->label_LatchPin->setText(m_notDefined);
    }

    connect(ui->spinBox_ButtonCount, SIGNAL(valueChanged(int)), this, SLOT(calcRegistersCount(int)));
}

ShiftRegisters::~ShiftRegisters()
{
    delete ui;
}

void ShiftRegisters::retranslateUi()
{
    ui->retranslateUi(this);
    m_notDefined = tr("Not defined");
    if (!m_latchPin) ui->label_LatchPin->setText(m_notDefined);
    if (!m_clkPin) ui->label_ClkPin->setText(m_notDefined);
    if (!m_dataPin) ui->label_DataPin->setText(m_notDefined);
}

void ShiftRegisters::calcRegistersCount(int count)
{
    ui->label_RegistersCount->setNum(ceil(count / 8.0));

    if (ui->spinBox_ButtonCount->isEnabled() == true) {
        emit buttonCountChanged(count, m_buttonsCount);
        m_buttonsCount = count;
    }
}

void ShiftRegisters::setLatchPin(int latchPin, QString pinGuiName)
{
    if (latchPin != 0) {
        m_latchPin = latchPin;
        ui->label_LatchPin->setText(pinGuiName);
    } else {
        m_latchPin = 0;
        ui->label_LatchPin->setText(m_notDefined);
    }
    setUiOnOff();
}

void ShiftRegisters::setClkPin(int clkPin, QString pinGuiName)
{
    if (clkPin != 0) {
        m_clkPin = clkPin;
        ui->label_ClkPin->setText(pinGuiName);
    } else {
        m_clkPin = 0;
        ui->label_ClkPin->setText(m_notDefined);
    }
    setUiOnOff();
}

void ShiftRegisters::setDataPin(int dataPin, QString pinGuiName)
{
    if (dataPin != 0) {
        m_dataPin = dataPin;
        ui->label_DataPin->setText(pinGuiName);
    } else {
        m_dataPin = 0;
        ui->label_DataPin->setText(m_notDefined);
    }
    setUiOnOff();
}

void ShiftRegisters::setUiOnOff()
{
    if (m_latchPin > 0 && m_clkPin > 0 && m_dataPin > 0) {
        for (auto &&child : this->findChildren<QWidget *>()) {
            child->setEnabled(true);
        }
    } else {
        ui->spinBox_ButtonCount->setValue(0);
        for (auto &&child : this->findChildren<QWidget *>()) {
            child->setEnabled(false);
        }
    }
}

const QString &ShiftRegisters::defaultText() const
{
    return m_notDefined;
}

void ShiftRegisters::readFromConfig()
{
    ui->comboBox_ShiftRegType->setCurrentIndex(gEnv.pDeviceConfig->config.shift_registers[m_shiftRegNumber].type);
    ui->spinBox_ButtonCount->setValue(gEnv.pDeviceConfig->config.shift_registers[m_shiftRegNumber].button_cnt);
}

void ShiftRegisters::writeToConfig(dev_config_t &config) const
{
    config.shift_registers[m_shiftRegNumber].type = ui->comboBox_ShiftRegType->currentIndex();
    config.shift_registers[m_shiftRegNumber].button_cnt = ui->spinBox_ButtonCount->value();
}
