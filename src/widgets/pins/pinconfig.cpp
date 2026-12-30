#include "help.h"
#include "pinconfig.h"
#include "ui_pinconfig.h"
#include <QLabel>
#include <QSettings>
#include <iterator>
#include "pinscontrlite.h"
#include "pinsbluepill.h"
#include "pintypehelper.h"
#include "global.h"

// todo: change "int pinNumber" to enum Pin

PinConfig::PinConfig(QWidget *parent) :         // пины - первое, что я начал кодить в конфигураторе и спустя время
    QWidget(parent),                            // заявляю - это говнокод!1 который даже мне тяжело понять
    ui(new Ui::PinConfig),                      // мои соболезнования тем кто будет разбираться)
    m_bluePill{new PinsBluePill(this)},
    m_contrLite{new PinsContrLite(this)},
    m_bluePillPlus{new PinsBluePill(this, PinsBluePill::Variant::BluePillPlus)},
    m_lastBoard(-1)
{
    ui->setupUi(this);
    using Help::Topic;
    Help::attach(Topic::Board, {ui->label, ui->comboBox_board});

    m_bluePill->hide();
    m_contrLite->hide();
    m_bluePillPlus->hide();

    m_maxButtonsWarning = false;
    m_shiftLatchCount = m_shiftDataCount = m_shiftClkCount = 0;

    // create pin combo box. i+1! start from 1
    // возможно использовать одни и те же комбобоксы пинов в разных виджетах плат - изврат,
    // но каждый виджет плат со своими комбобоксами тоже не лучший вариант.
    // 99% польователей будут использовать Blue Pill и им постоянно придётся
    // таскать комбобоксы с Controller Lite, которые, как минимум, увеличат время запуска приложения
    for (int i = 0; i < PINS_COUNT; ++i) {
        PinComboBox *pinComboBox = new PinComboBox(i+1, this);
        pinComboBox->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
        m_pinCBoxPtrList.append(pinComboBox);
    }

    // the index is saved in app settings, so add new boards at the end
    ui->comboBox_board->addItem("Blue Pill");
    ui->comboBox_board->addItem("Controller Lite");
    ui->comboBox_board->addItem("BluePill Plus");

    gEnv.pAppSettings->beginGroup("BoardSettings");
    int savedBoard = gEnv.pAppSettings->value("SelectedBoard", 0).toInt();
    if (savedBoard < 0 || savedBoard >= ui->comboBox_board->count()) {
        savedBoard = 0;
    }
    gEnv.pAppSettings->endGroup();

    showBoard(savedBoard);
    ui->comboBox_board->setCurrentIndex(m_lastBoard);
    connect(ui->comboBox_board, qOverload<int>(&CenteredCBox::currentIndexChanged),
            this, &PinConfig::boardChanged);

    for (int i = 0; i < m_pinCBoxPtrList.size(); ++i) {
            connect(m_pinCBoxPtrList[i], &PinComboBox::valueChangedForInteraction,       // valgrind сообщает о утечке, но почему?
                        this, &PinConfig::pinInteraction);
            connect(m_pinCBoxPtrList[i], &PinComboBox::currentIndexChanged,
                        this, &PinConfig::pinIndexChanged);
    }

    connect(ui->widget_currConfig, &CurrentConfig::totalButtonsValueChanged,
            this, &PinConfig::totalButtonsValueChanged);
    connect(ui->widget_currConfig, &CurrentConfig::totalLEDsValueChanged,
            this, &PinConfig::totalLEDsValueChanged);
    connect(ui->widget_currConfig, &CurrentConfig::limitReached,
            this, &PinConfig::limitReached);
    connect(ui->widget_PinTypeHelper, &PinTypeHelper::helpHovered,
            this, &PinConfig::highlightPins);
}

PinConfig::~PinConfig()
{
    gEnv.pAppSettings->beginGroup("BoardSettings");
    gEnv.pAppSettings->setValue("SelectedBoard", m_lastBoard);
    gEnv.pAppSettings->endGroup();
    delete ui;
}

void PinConfig::retranslateUi()
{
    ui->retranslateUi(this);
    ui->widget_currConfig->retranslateUi();
    ui->widget_PinTypeHelper->retranslateUi();
    for (int i = 0; i < m_pinCBoxPtrList.size(); ++i) {
        m_pinCBoxPtrList[i]->retranslateUi();
    }
}


void PinConfig::boardChanged(int index)
{
    showBoard(index);
}

//! Swap the visible board and move the shared pin combo boxes onto it
void PinConfig::showBoard(int index)
{
    // same order as comboBox_board
    QWidget *const boards[] = {m_bluePill, m_contrLite, m_bluePillPlus};
    if (index < 0 || index >= int(std::size(boards)) || index == m_lastBoard) {
        return;
    }

    if (m_lastBoard >= 0) {
        ui->layoutV_pins->removeWidget(boards[m_lastBoard]);
        boards[m_lastBoard]->hide();
    }

    switch (index) {
    case 0:
        m_bluePill->addPinComboBox(m_pinCBoxPtrList);
        break;
    case 1:
        m_contrLite->addPinComboBox(m_pinCBoxPtrList);
        break;
    case 2:
        m_bluePillPlus->addPinComboBox(m_pinCBoxPtrList);
        break;
    }
    ui->layoutV_pins->addWidget(boards[index]);
    boards[index]->show();
    m_lastBoard = index;
}

void PinConfig::pinInteraction(int index, int senderIndex, int pin)
{
    if (index != NOT_USED) {//current_enum_index
        for (int i = 0; i < m_pinCBoxPtrList.size(); ++i) {
            for (int j = 0; j < m_pinCBoxPtrList[i]->pinTypeIndex().size(); ++j) {
                if (m_pinCBoxPtrList[i]->pinTypeIndex()[j] == index)
                {
                    if(m_pinCBoxPtrList[i]->interactCount() == 0){
                        m_pinCBoxPtrList[i]->setInteractCount(m_pinCBoxPtrList[i]->interactCount() + pin);
                        m_pinCBoxPtrList[i]->setIndex_iteraction(j);
                    }
                    else if (m_pinCBoxPtrList[i]->isInteracts() == true){
                        m_pinCBoxPtrList[i]->setInteractCount(m_pinCBoxPtrList[i]->interactCount() + pin);
                    }
                }
            }
        }
    } else {
        for (int i = 0; i < m_pinCBoxPtrList.size(); ++i) {
            if (m_pinCBoxPtrList[i]->isInteracts() == true)
            {
                for (int j = 0; j < m_pinCBoxPtrList[i]->pinTypeIndex().size(); ++j) {
                    if (m_pinCBoxPtrList[i]->pinTypeIndex()[j] == senderIndex)
                    {
                        if(m_pinCBoxPtrList[i]->interactCount() > 0){
                            m_pinCBoxPtrList[i]->setInteractCount(m_pinCBoxPtrList[i]->interactCount() - pin);
                        }
                        if (m_pinCBoxPtrList[i]->interactCount() <= 0) {
                            m_pinCBoxPtrList[i]->setIndex_iteraction(0);
                        }
                    }
                }
            }
        }
    }
}


void PinConfig::pinIndexChanged(int currentDeviceEnum, int previousDeviceEnum, int pinNumber, QString pinName)
{
    // signals for another widgets
    signalsForWidgets(currentDeviceEnum, previousDeviceEnum, pinNumber, pinName);

    // pin type limit  // переизбыток функционала(изи менять в структуре), не думаю, что понадобится в будущем, можно было и захардкодить
    pinTypeLimit(currentDeviceEnum, previousDeviceEnum);

    // set current config and generate signals for another widgets
    setCurrentConfig(currentDeviceEnum, previousDeviceEnum, pinNumber, pinName);

    // block or reset PWM on PA_8 if selected SPI
    blockPA8PWM(currentDeviceEnum, previousDeviceEnum);

    // PA10 RGB should only works if PA8 PWM or FastEncoder is not selected
    blockPA10RGB(currentDeviceEnum, previousDeviceEnum, pinNumber);
}


void PinConfig::signalsForWidgets(int currentDeviceEnum, int previousDeviceEnum, int pinNumber, QString pinName)
{
    // здесь такой пиздец. индекс хуиндекс 1 = 0 намбер хуямбер. нахуевертил
    int pinIndex = pinNumber - PA_0;
    //fast encoder selected
    if (currentDeviceEnum == FAST_ENCODER){
        emit fastEncoderSelected(m_pinCBoxPtrList[0]->pinList()[pinIndex].guiName, true);    // hz
    } else if (previousDeviceEnum == FAST_ENCODER){
        emit fastEncoderSelected(m_pinCBoxPtrList[0]->pinList()[pinIndex].guiName, false);    // hz
    }
    // shift register latch selected
    if (currentDeviceEnum == SHIFT_REG_LATCH){
        m_shiftLatchCount++;
        emit shiftRegSelected(pinNumber, 0, 0, m_pinCBoxPtrList[0]->pinList()[pinIndex].guiName);    // hz
    } else if (previousDeviceEnum == SHIFT_REG_LATCH){
        m_shiftLatchCount--;
        emit shiftRegSelected((pinNumber)*-1, 0, 0, m_pinCBoxPtrList[0]->pinList()[pinIndex].guiName);    // hz
    }
    // shift register CLK selected
    if (currentDeviceEnum == SHIFT_REG_CLK){
        m_shiftClkCount++;
        emit shiftRegSelected(0, pinNumber, 0, m_pinCBoxPtrList[0]->pinList()[pinIndex].guiName);    // hz
    } else if (previousDeviceEnum == SHIFT_REG_CLK){
        m_shiftClkCount--;
        emit shiftRegSelected(0, (pinNumber)*-1, 0, m_pinCBoxPtrList[0]->pinList()[pinIndex].guiName);    // hz
    }
    // shift register data selected
    if (currentDeviceEnum == SHIFT_REG_DATA){
        m_shiftDataCount++;
        emit shiftRegSelected(0, 0, pinNumber, m_pinCBoxPtrList[0]->pinList()[pinIndex].guiName);    // hz
    } else if (previousDeviceEnum == SHIFT_REG_DATA){
        m_shiftDataCount--;
        emit shiftRegSelected(0, 0, (pinNumber)*-1, m_pinCBoxPtrList[0]->pinList()[pinIndex].guiName);    // hz
    }
    // I2C selected
    if (currentDeviceEnum == I2C_SCL){// || current_device_enum == I2C_SDA){
        emit axesSourceChanged(SOURCE_I2C, pinName, true);
    } else if (previousDeviceEnum == I2C_SCL){// || previous_device_enum == I2C_SDA){
        emit axesSourceChanged(SOURCE_I2C, pinName, false);
    }
    // LED PWM
    if (currentDeviceEnum == LED_PWM) {
        emit ledPwmSelected(Pin(pinNumber), true);
    } else if (previousDeviceEnum == LED_PWM) {
        emit ledPwmSelected(Pin(pinNumber), false);
    }
    // LED RGB
    if (currentDeviceEnum == LED_RGB_WS2812B || currentDeviceEnum == LED_RGB_PL9823) {
        emit ledRgbSelected(Pin(pinNumber), true);
    } else if (previousDeviceEnum == LED_RGB_WS2812B || currentDeviceEnum == LED_RGB_PL9823) {
        emit ledRgbSelected(Pin(pinNumber), false);
    }
}

void PinConfig::pinTypeLimit(int currentDeviceEnum, int previousDeviceEnum)
{
    static int limitCountArray[PIN_TYPE_LIMIT_COUNT]{};
    static bool limitIsEnable[PIN_TYPE_LIMIT_COUNT]{};

    for (int i = 0; i < PIN_TYPE_LIMIT_COUNT; ++i)
    {
        if (currentDeviceEnum == m_pinTypeLimit[i].deviceEnumIndex)
        {
            limitCountArray[i]++;
        }
        if (previousDeviceEnum == m_pinTypeLimit[i].deviceEnumIndex)
        {
            limitCountArray[i]--;
        }

        if (limitCountArray[i] >= m_pinTypeLimit[i].maxCount && limitIsEnable[i] == false)
        {
            limitIsEnable[i] = true;
            for (int j = 0; j < m_pinCBoxPtrList.size(); ++j)
            {
                for (int k = 0; k < m_pinCBoxPtrList[j]->enumIndex().size(); ++k) {
                    if (m_pinCBoxPtrList[j]->enumIndex()[k] == m_pinTypeLimit[i].deviceEnumIndex &&
                        m_pinCBoxPtrList[j]->currentDevEnum() != currentDeviceEnum)
                    {
                        m_pinCBoxPtrList[j]->setIndexStatus(k, false);
                    }
                }
            }
        }

        if (limitIsEnable[i] == true && limitCountArray[i] < m_pinTypeLimit[i].maxCount)
        {
            limitIsEnable[i] = false;
            for (int j = 0; j < m_pinCBoxPtrList.size(); ++j)
            {
                for (int k = 0; k < m_pinCBoxPtrList[j]->enumIndex().size(); ++k) {
                    if (m_pinCBoxPtrList[j]->enumIndex()[k] == m_pinTypeLimit[i].deviceEnumIndex)
                    {
                        m_pinCBoxPtrList[j]->setIndexStatus(k, true);
                    }
                }
            }
        }
    }
}

void PinConfig::setCurrentConfig(int currentDeviceEnum, int previousDeviceEnum, int pinNumber, QString pinName)
{
    for (int i = 0; i < SOURCE_COUNT; ++i) {
        for (int j = 0; j < PIN_TYPE_COUNT; ++j) {
            if(m_source[i].pinType[j] == 0){
                break;
            }
            else if(m_source[i].pinType[j] == currentDeviceEnum || m_source[i].pinType[j] == previousDeviceEnum){

                int tmp;
                if (m_source[i].pinType[j] == currentDeviceEnum){
                    tmp = 1;
                } else {
                    tmp = -1;
                }

                if (i == AXIS_SOURCE){      //int source_enum, bool is_add      axesSourceChanged
                    if (tmp > 0){
                        emit axesSourceChanged(pinNumber - 1, pinName, true);
                    } else {
                        emit axesSourceChanged(pinNumber - 1, pinName, false);
                    }
                }
                ui->widget_currConfig->setConfig(i, tmp);
            }
        }
    }
}

// PA8 should only works if SPI is not selected
void PinConfig::blockPA8PWM(int currentDeviceEnum, int previousDeviceEnum)
{
    static int spiCount = 0;
    int PA8Index = PA_8 - PA_0;

    if (currentDeviceEnum == SPI_SCK || currentDeviceEnum == SPI_MOSI || currentDeviceEnum == SPI_MISO) {
        spiCount++;
    } else if (previousDeviceEnum == SPI_SCK || previousDeviceEnum == SPI_MOSI || previousDeviceEnum == SPI_MISO) {
        spiCount--;
    }

    if (spiCount > 0) {
        if (m_pinCBoxPtrList[PA8Index]->currentDevEnum() == LED_PWM) {
            m_pinCBoxPtrList[PA8Index]->resetPin();
        }
        for (int i = 0; i < m_pinCBoxPtrList[PA8Index]->enumIndex().size(); ++i) {
            if (m_pinCBoxPtrList[PA8Index]->enumIndex()[i] == LED_PWM)
            {
                m_pinCBoxPtrList[PA8Index]->setIndexStatus(i, false);
                break;
            }
        }
    } else {
        for (int i = 0; i < m_pinCBoxPtrList[PA8Index]->enumIndex().size(); ++i) {
            if (m_pinCBoxPtrList[PA8Index]->enumIndex()[i] == LED_PWM)
            {
                m_pinCBoxPtrList[PA8Index]->setIndexStatus(i, true);
                break;
            }
        }
    }
}

// PA10 RGB should only works if PA8 PWM or FastEncoder is not selected
void PinConfig::blockPA10RGB(int currentDeviceEnum, int previousDeviceEnum, int pinNumber)
{
    static int conflictCount = 0;
    int PA10Index = PA_10 - PA_0;

    if (pinNumber == PA_8 && (currentDeviceEnum == LED_PWM || currentDeviceEnum == FAST_ENCODER)) {
        conflictCount++;
    } else if (pinNumber == PA_8 && (previousDeviceEnum == LED_PWM || previousDeviceEnum == FAST_ENCODER)) {
        conflictCount--;
    }

    if (conflictCount > 0) {
        if (m_pinCBoxPtrList[PA10Index]->currentDevEnum() == LED_RGB_WS2812B ||
            m_pinCBoxPtrList[PA10Index]->currentDevEnum() == LED_RGB_PL9823)
        {
            m_pinCBoxPtrList[PA10Index]->resetPin();
        }
        for (int i = 0; i < m_pinCBoxPtrList[PA10Index]->enumIndex().size(); ++i) {
            if (m_pinCBoxPtrList[PA10Index]->enumIndex()[i] == LED_RGB_WS2812B ||
                m_pinCBoxPtrList[PA10Index]->enumIndex()[i] == LED_RGB_PL9823)
            {
                m_pinCBoxPtrList[PA10Index]->setIndexStatus(i, false);
                break;
            }
        }
    } else {
        for (int i = 0; i < m_pinCBoxPtrList[PA10Index]->enumIndex().size(); ++i) {
            if (m_pinCBoxPtrList[PA10Index]->enumIndex()[i] == LED_RGB_WS2812B ||
                m_pinCBoxPtrList[PA10Index]->enumIndex()[i] == LED_RGB_PL9823)
            {
                m_pinCBoxPtrList[PA10Index]->setIndexStatus(i, true);
                break;
            }
        }
    }
}


void PinConfig::shiftRegButtonsCountChanged(int count)
{
    ui->widget_currConfig->shiftRegButtonsCountChanged(count);
}

void PinConfig::a2bCountChanged(int count)
{
    ui->widget_currConfig->a2bCountChanged(count);
}

bool PinConfig::limitIsReached()
{
    return ui->widget_currConfig->limitIsReached();
}

void PinConfig::highlightPins(pin_t pinType, bool enable)
{
    for (auto *pin : m_pinCBoxPtrList) {
        const auto &types = pin->enumIndex();
        if (types.contains(pinType) || (pinType == I2C_SDA && types.contains(I2C_SCL)))
            pin->setHighlighted(enable);
    }
}

void PinConfig::resetAllPins()
{
    for (int i = 0; i < m_pinCBoxPtrList.size(); ++i) {
        m_pinCBoxPtrList[i]->resetPin();
    }
}


void PinConfig::readFromConfig(){
    for (int i = 0; i < m_pinCBoxPtrList.size(); ++i) {
        m_pinCBoxPtrList[i]->readFromConfig(i);
    }
}

void PinConfig::writeToConfig(dev_config_t &config) const
{
    for (int i = 0; i < m_pinCBoxPtrList.size(); ++i) {
        config.pins[i] = m_pinCBoxPtrList[i]->currentDevEnum();
    }
}
