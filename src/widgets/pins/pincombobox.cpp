#include "pincombobox.h"
#include "ui_pincombobox.h"
#include <QStyle>

//! pinNumber cannot be less 1 and more than PINS_COUNT
PinComboBox::PinComboBox(uint pinNumber, QWidget *parent) : // пины - первое, что я начал кодить в конфигураторе и спустя время
    QWidget(parent),                                        // заявляю - это говнокод!1 который даже мне тяжело понять
    ui(new Ui::PinComboBox)                                 // мои соболезнования тем кто будет разбираться)
{
    ui->setupUi(this);
    // minimum pinNumber = enum PA_0 = 1
    if (pinNumber < 1 || pinNumber > PINS_COUNT) {
        qFatal("(pinNumber < 1 || pinNumber > PINS_COUNT) in pincombobox.cpp");
    }
    m_pinNumber = pinNumber;
    // set object name for for placement in PinConfig layout
    setObjectName(m_pinList[m_pinNumber-1].objectName);

    ui->comboBox_PinsType->setAccessibleName(objectName());
    ui->comboBox_PinsType->setMinimumContentsLength(8);
    ui->comboBox_PinsType->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    connect(ui->comboBox_PinsType, &QComboBox::currentTextChanged,
            ui->comboBox_PinsType, &QWidget::setToolTip);
    m_previousIndex = 0;
    m_interactCount = 0;
    m_currentDevEnum = 0;

    m_isCall_Interaction = false;
    m_isInteracts = false;

    initializationPins(m_pinNumber);

    connect(ui->comboBox_PinsType, SIGNAL(currentIndexChanged(int)),
                this, SLOT(indexChanged(int)));
}

PinComboBox::~PinComboBox()
{
    m_pinTypesIndex.clear();         // Fault tolerant heap??
    m_pinTypesIndex.shrink_to_fit(); // Fault tolerant heap??
    m_enumIndex.clear();
    m_enumIndex.shrink_to_fit();
    delete ui;
}

void PinComboBox::retranslateUi()
{
    ui->retranslateUi(this);
    for (int i = 0; i < m_pinTypesIndex.size(); ++i)
        ui->comboBox_PinsType->setItemText(i, tr(m_pinTypes[m_pinTypesIndex[i]].guiName));
}

const pins *PinComboBox::pinList() const
{
    return m_pinList;
}


const QVector<int> & PinComboBox::pinTypeIndex() const
{
    return m_pinTypesIndex;
}

const QVector<int> & PinComboBox::enumIndex() const
{
    return m_enumIndex;
}

uint PinComboBox::interactCount() const
{
    return m_interactCount;
}

void PinComboBox::setInteractCount(const uint &count)
{
    m_interactCount = count;
}

bool PinComboBox::isInteracts() const
{
    return m_isInteracts;
}

int PinComboBox::currentDevEnum() const
{
    return m_currentDevEnum;
}
//! Set selected index enable or disable
void PinComboBox::setIndexStatus(int index, bool status)
{
    if (status == true){
        ui->comboBox_PinsType->setItemData(index, 1 | 32, Qt::UserRole - 1);
    } else {
        ui->comboBox_PinsType->setItemData(index, 0, Qt::UserRole - 1);
    }
}

void PinComboBox::resetPin()
{
    ui->comboBox_PinsType->setCurrentIndex(0);
    if (m_isInteracts == true)
    {
        ui->comboBox_PinsType->setEnabled(true);
        m_isInteracts = false;
    }
}

void PinComboBox::setIndex_iteraction(int index)
{
    if(m_isInteracts == false && m_isCall_Interaction == false)     // ui->comboBox_PinsType->isEnabled()
    {
        if(m_pinTypes[m_pinTypesIndex[index]].deviceEnumIndex != TLE5011_GEN)
        {
            ui->comboBox_PinsType->setEnabled(false);
        }
        m_isInteracts = true;
        ui->comboBox_PinsType->setCurrentIndex(index);
    }
    else if (m_isInteracts == true)// && interact_count_ <= 0)
    {
        ui->comboBox_PinsType->setEnabled(true);
        m_isInteracts = false;

        ui->comboBox_PinsType->setCurrentIndex(index);
    }
}

//! Set pin items
void PinComboBox::initializationPins(uint pin)      // pin_number_ - 1 так се
{                                                   // это из-за того, что пустые значения структуры const cBox pin_types_[PIN_TYPE_COUNT]
    m_pinNumber = pin;                              // инициализированы 0 и хер поймёшь код. возможно переделаю

    int typeExceptSize = sizeof(m_pinTypes->pinExcept) / sizeof(m_pinTypes->pinExcept[0]);
    int typeSize = sizeof(m_pinTypes->pinType) / sizeof(m_pinTypes->pinType[0]);
    int pinListTypeSize = sizeof(m_pinList->pinType) / sizeof(m_pinList->pinType[0]);
    bool tmp = false;

    for (int i = 0; i < PIN_TYPE_COUNT; ++i) {
        // except
        tmp = false;
        for (int c = 0; c < typeExceptSize; ++c) {
            if (m_pinTypes[i].pinExcept[c] == 0){
                break;
            }
            if (m_pinTypes[i].pinExcept[c] == m_pinNumber){
                //++i;  // нахера?
                tmp = true;
                break;
            }
            for (int k = 0; k < pinListTypeSize; ++k)
            {
                if (m_pinList[m_pinNumber-1].pinType[k] == 0){
                    break;
                }
                if (m_pinTypes[i].pinExcept[c] == m_pinList[m_pinNumber-1].pinType[k]){
                    //++i;  // нахера?
                    tmp = true;
                    break;
                }
            }
        }
        if (tmp){
            continue;
        }

        // add
        for (int j = 0; j < typeSize; ++j) {
            if (m_pinTypes[i].pinType[j] == 0) {
                break;
            }
            if (m_pinTypes[i].pinType[j] == ALL){
                ui->comboBox_PinsType->addItem(tr(m_pinTypes[i].guiName));
                m_pinTypesIndex.push_back(i);
                m_enumIndex.push_back(m_pinTypes[i].deviceEnumIndex);
                continue;
            }
            if (m_pinTypes[i].pinType[j] == m_pinNumber){
                ui->comboBox_PinsType->addItem(tr(m_pinTypes[i].guiName));
                m_pinTypesIndex.push_back(i);
                m_enumIndex.push_back(m_pinTypes[i].deviceEnumIndex);
                continue;
            }
            for (int k = 0; k < pinListTypeSize; ++k)
            {
                if (m_pinList[m_pinNumber-1].pinType[k] == 0){
                    break;
                }
                if (m_pinTypes[i].pinType[j] == m_pinList[m_pinNumber-1].pinType[k]){
                    ui->comboBox_PinsType->addItem(tr(m_pinTypes[i].guiName));
                    m_pinTypesIndex.push_back(i);
                    m_enumIndex.push_back(m_pinTypes[i].deviceEnumIndex);
                }
            }
        }
    }
}

// Keep the same hue for a function in the menu and on the board.
// Adapt lightness to maintain contrast against both theme backgrounds.
void PinComboBox::updateColors(bool dark)
{
    auto *combo = ui->comboBox_PinsType;
    for (int i = 1; i < m_pinTypesIndex.size(); ++i) {
        const int hue = m_pinTypes[m_pinTypesIndex[i]].hue;
        const auto ink = QColor::fromHsl(hue, 200, dark ? 190 : 68);
        combo->setItemData(i, QBrush(ink), Qt::ForegroundRole);
    }
    updatePinStyle();
}

void PinComboBox::updatePinStyle()
{
    auto *combo = ui->comboBox_PinsType;
    if (combo->currentIndex() <= 0) {
        combo->setStyleSheet({});
        return;
    }
    const auto ink = combo->currentData(Qt::ForegroundRole).value<QBrush>().color();
    combo->setStyleSheet(QStringLiteral(
        "QComboBox#comboBox_PinsType { color: %1; background: rgba(%2,%3,%4,26);"
        " border-color: rgba(%2,%3,%4,85); font-weight: 600; }"
        "QComboBox#comboBox_PinsType:hover, QComboBox#comboBox_PinsType:focus,"
        "QComboBox#comboBox_PinsType[compatiblePin=true] { border-color: %1; }")
        .arg(ink.name()).arg(ink.red()).arg(ink.green()).arg(ink.blue()));
}

void PinComboBox::setHighlighted(bool enabled)
{
    auto *combo = ui->comboBox_PinsType;
    combo->setProperty("compatiblePin", enabled);
    combo->style()->polish(combo);
    combo->update();
}

void PinComboBox::indexChanged(int index)
{
    updatePinStyle();
    if(m_pinTypesIndex.empty() == false && m_isInteracts == false)
    {
        int iteractionSize = sizeof(m_pinTypes->interaction) / sizeof(m_pinTypes->interaction[0]);
        int tmp = 0;
        for (int i = 0; i < iteractionSize; ++i) {
            if (m_isCall_Interaction == true && tmp == 0)
            {
                m_isCall_Interaction = false;
                // add
                if (m_pinTypes[m_pinTypesIndex[index]].interaction[i] > 0)
                {
                    m_isCall_Interaction = true;
                    for (int t = 0; t < 10; ++t)
                    {
                        if (m_pinTypes[m_pinTypesIndex[index]].interaction[t] > 0)
                        {
                            for (int k = 0; k < PIN_TYPE_COUNT; ++k) {
                                if(m_pinTypes[k].deviceEnumIndex == m_pinTypes[m_pinTypesIndex[index]].interaction[t]){
                                    emit valueChangedForInteraction(k, m_pinTypesIndex[index], m_pinNumber);
                                    break;
                                }
                            }
                        }
                    }
                }
                // delete
                for (int n = 0; n < iteractionSize; ++n) {
                    if (m_pinTypes[m_call_interaction].interaction[n] <= 0){
                        break;
                    }
                    if(m_pinTypes[m_call_interaction].interaction[n] > 0){

                        for (int m = 0; m < PIN_TYPE_COUNT; ++m) {
                            if(m_pinTypes[m].deviceEnumIndex == m_pinTypes[m_call_interaction].interaction[n]){
                                emit valueChangedForInteraction(NOT_USED, m, m_pinNumber);
                            }
                        }
                    }
                }

                m_call_interaction = m_pinTypesIndex[index];
                break;
            }

            // add
            else if (m_pinTypes[m_pinTypesIndex[index]].interaction[i] > 0)
            {
                m_isCall_Interaction = true;
                for (int k = 0; k < PIN_TYPE_COUNT; ++k) {
                    if(m_pinTypes[k].deviceEnumIndex == m_pinTypes[m_pinTypesIndex[index]].interaction[i]){
                        m_call_interaction = m_pinTypesIndex[index];
                        emit valueChangedForInteraction(k, m_pinTypesIndex[index], m_pinNumber);
                        tmp++;
                        break;
                    }
                }
            }
        }
    }

    // set current config
    if(m_pinTypesIndex.empty() == false){
        emit currentIndexChanged(m_enumIndex[index], m_previousIndex, m_pinNumber, ui->comboBox_PinsType->currentText());
        m_previousIndex = m_enumIndex[index];
        m_currentDevEnum = m_enumIndex[index];
    }

}


void PinComboBox::readFromConfig(uint pin)
{
    for (int i = 0; i < m_enumIndex.size(); ++i) {
        if (gEnv.pDeviceConfig->config.pins[pin] == m_enumIndex[i])
        {
            ui->comboBox_PinsType->setCurrentIndex(int(i));
            break;
        }
    }
}
