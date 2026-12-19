#include "help.h"
#include "buttonlogical.h"
#include "ui_buttonlogical.h"

#include "widgets/debugwindow.h"
#include "converter.h"

int ButtonLogical::m_currentFocus = -1;
bool ButtonLogical::m_autoPhysButEnabled = false;

ButtonLogical::ButtonLogical(int buttonIndex, QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::ButtonLogical)
{
    ui->setupUi(this);
    using Help::Topic;
    Help::attach(Topic::Logical, {ui->label_LogicalButtonNumber});
    Help::attach(Topic::Input, {ui->spinBox_PhysicalButtonNumber});
    Help::attach(Topic::Disable, {ui->checkBox_IsDisable});
    Help::attach(Topic::Invert, {ui->checkBox_IsInvert});
    Help::attach(Topic::Shift, {ui->comboBox_ShiftIndex});
    Help::attach(Topic::Delay, {ui->comboBox_DelayTimerIndex});
    Help::attach(Topic::Press, {ui->comboBox_PressTimerIndex});
    Help::options(ui->comboBox_ButtonFunction, [this](int row) {
        Topic topic;
        switch (m_logicFunctionList[row].deviceEnumIndex) {
        case BUTTON_NORMAL: topic = Topic::Normal; break;
        case BUTTON_TOGGLE: topic = Topic::Toggle; break;
        case TOGGLE_SWITCH: topic = Topic::Both; break;
        case TOGGLE_SWITCH_ON: topic = Topic::On; break;
        case TOGGLE_SWITCH_OFF: topic = Topic::Off; break;
        case POV1_CENTER: case POV2_CENTER: topic = Topic::PovCenter; break;
        case ENCODER_INPUT_A: case ENCODER_INPUT_B: topic = Topic::EncoderPair; break;
        case RADIO_BUTTON1: case RADIO_BUTTON2: case RADIO_BUTTON3: case RADIO_BUTTON4:
            topic = Topic::Radio;
            break;
        case SEQUENTIAL_TOGGLE: topic = Topic::CycleHold; break;
        case SEQUENTIAL_BUTTON: topic = Topic::CyclePulse; break;
        default: topic = Topic::Pov; break;
        }
        auto content = Help::describe(topic);
        content.title = ui->comboBox_ButtonFunction->itemText(row);
        return content;
    });

    for (auto *combo : {ui->comboBox_ButtonFunction, ui->comboBox_ShiftIndex,
                        ui->comboBox_DelayTimerIndex, ui->comboBox_PressTimerIndex})
        connect(combo, &QComboBox::currentTextChanged, combo, &QWidget::setToolTip);
    m_buttonIndex = buttonIndex;
    m_functionPrevType = BUTTON_NORMAL;
    m_currentState = false;
    m_debugState = false;
    ui->label_LogicalButtonNumber->setNum(m_buttonIndex + 1);
    ui->spinBox_PhysicalButtonNumber->installEventFilter(this);
}

ButtonLogical::~ButtonLogical()
{
    delete ui;
}

void ButtonLogical::retranslateUi()
{
    ui->retranslateUi(this);
    auto translateOptions = [this](QComboBox *combo, const auto &options) {
        for (int i = 0; i < combo->count(); ++i)
            combo->setItemText(i, tr(options[i].guiName));
    };
    translateOptions(ui->comboBox_ButtonFunction, m_logicFunctionList);
    translateOptions(ui->comboBox_ShiftIndex, m_shiftList);
    translateOptions(ui->comboBox_DelayTimerIndex, m_timerList);
    translateOptions(ui->comboBox_PressTimerIndex, m_timerList);
}

void ButtonLogical::initialization()
{
    // add gui text
    m_logicFunc_enumIndex.reserve(m_logicFunctionList.size());
    for (int i = 0; i < m_logicFunctionList.size(); i++) {
//        // Encoder only for first 30 buttons  // if uncomment DONT FORGET EDIT MainWindow::oldConfigHandler() !!!!!!!!
//        if (m_buttonNumber > 29 &&
//                (m_logicFunctionList[i].deviceEnumIndex == ENCODER_INPUT_A ||
//                 m_logicFunctionList[i].deviceEnumIndex == ENCODER_INPUT_B)) {
//            continue;
//        }
        ui->comboBox_ButtonFunction->addItem(tr(m_logicFunctionList[i].guiName));
        m_logicFunc_enumIndex.push_back(m_logicFunctionList[i].deviceEnumIndex);
    }
    for (int i = 0; i < SHIFT_COUNT; i++) {
        ui->comboBox_ShiftIndex->addItem(tr(m_shiftList[i].guiName));
    }
    for (int i = 0; i < TIMER_COUNT; i++) {
        ui->comboBox_DelayTimerIndex->addItem(tr(m_timerList[i].guiName));
        ui->comboBox_PressTimerIndex->addItem(tr(m_timerList[i].guiName));
    }

    connect(ui->comboBox_ButtonFunction, SIGNAL(currentIndexChanged(int)),
            this, SLOT(functionIndexChanged(int)));
    connect(ui->spinBox_PhysicalButtonNumber, SIGNAL(valueChanged(int)),
            this, SLOT(editingOnOff(int)));
}

void ButtonLogical::setMaxPhysButtons(int maxPhysButtons)
{
    ui->spinBox_PhysicalButtonNumber->setMaximum(maxPhysButtons);
}

void ButtonLogical::setSpinBoxOnOff(int maxPhysButtons)
{
    if (maxPhysButtons > 0) {
        ui->spinBox_PhysicalButtonNumber->setEnabled(true);
    } else {
        ui->spinBox_PhysicalButtonNumber->setEnabled(false);
    }
}

void ButtonLogical::functionIndexChanged(int index)
{
    if (index < 0 || index >= m_logicFunctionList.size()) return;
    int type = m_logicFunctionList[index].deviceEnumIndex;
    emit functionTypeChanged(type, m_functionPrevType, m_buttonIndex);
    m_functionPrevType = type;
}

void ButtonLogical::editingOnOff(int value)
{
    if (value > 0 && ui->spinBox_PhysicalButtonNumber->isEnabled()) {
        ui->checkBox_IsInvert->setEnabled(true);
        ui->checkBox_IsDisable->setEnabled(true);
        ui->comboBox_ButtonFunction->setEnabled(true);
        ui->comboBox_ShiftIndex->setEnabled(true);
        ui->comboBox_DelayTimerIndex->setEnabled(true);
        ui->comboBox_PressTimerIndex->setEnabled(true);
    } else {
        ui->checkBox_IsInvert->setEnabled(false);
        ui->checkBox_IsDisable->setEnabled(false);
        ui->comboBox_ButtonFunction->setEnabled(false);
        ui->comboBox_ShiftIndex->setEnabled(false);
        ui->comboBox_DelayTimerIndex->setEnabled(false);
        ui->comboBox_PressTimerIndex->setEnabled(false);
    }
}

void ButtonLogical::setButtonState(bool state)
{
    if (state != m_currentState) {
        setAutoFillBackground(true);

        if (state) {
            QPalette pal(window()->palette());
            QColor active = pal.color(QPalette::Accent);
            active.setAlpha(70);
            pal.setColor(QPalette::Window, active);
            setPalette(pal);

            m_lastAct.start();
            m_currentState = state;
        } else {
            // sometimes state dont have time to render. e.g. encoder press time 10ms and monitor refresh time 17ms(60fps)
            if (m_lastAct.hasExpired(30)) {
                setAutoFillBackground(false);
                setPalette(window()->palette());
                m_currentState = state;
            }
        }
    }
    // debug shows real state without a timer for rendering
    if (state != m_debugState) {
        if (state) {
            if (gEnv.pDebugWindow) {
                gEnv.pDebugWindow->logicalButtonState(ui->label_LogicalButtonNumber->text().toInt(), true);
            }
        } else {
            if (gEnv.pDebugWindow) {
                gEnv.pDebugWindow->logicalButtonState(ui->label_LogicalButtonNumber->text().toInt(), false);
            }
        }
        m_debugState = state;
    }
}

void ButtonLogical::setPhysicButton(int buttonIndex)
{
    ui->spinBox_PhysicalButtonNumber->setValue(buttonIndex + 1); // +1 !!!!
}

int ButtonLogical::currentFocus() const
{
    return m_currentFocus;
}

void ButtonLogical::setAutoPhysBut(bool enabled)
{
    m_autoPhysButEnabled = enabled;
}


void ButtonLogical::disableButtonType(button_type_t type, bool disable)
{
    int CBoxIndex = Converter::EnumToIndex(type, m_logicFunc_enumIndex);
    if (CBoxIndex < 0) return;
    if (disable == false){
        ui->comboBox_ButtonFunction->setItemData(CBoxIndex, 1 | 32, Qt::UserRole - 1);
    } else {
        ui->comboBox_ButtonFunction->setItemData(CBoxIndex, 0, Qt::UserRole - 1);
    }
}

button_type_t ButtonLogical::currentButtonType()
{
    int index = ui->comboBox_ButtonFunction->currentIndex();
    if (index < 0 || index >= m_logicFunc_enumIndex.size()) return BUTTON_NORMAL;
    return m_logicFunc_enumIndex[index];
}


bool ButtonLogical::eventFilter(QObject *obj, QEvent *event)
{
    Q_UNUSED(obj)
    if (m_autoPhysButEnabled) {
        if (event->type() == QEvent::FocusIn) {
            ui->spinBox_PhysicalButtonNumber->setStyleSheet("background-color: rgba(0, 120, 215, 200); color: rgb(255, 255, 255)");
            m_currentFocus = m_buttonIndex;
        } else if (event->type() == QEvent::FocusOut){
            ui->spinBox_PhysicalButtonNumber->setStyleSheet("");
            m_currentFocus = -1;
        }
    }
    return false;
}

void ButtonLogical::readFromConfig()
{
    button_t *button = &gEnv.pDeviceConfig->config.buttons[m_buttonIndex];
    // physical
    ui->spinBox_PhysicalButtonNumber->setValue(button->physical_num + 1); // +1 !!!!
    // isDisable
    ui->checkBox_IsDisable->setChecked(button->is_disabled);
    // isInvert
    ui->checkBox_IsInvert->setChecked(button->is_inverted);

    // logical button function
    int funcIndex = Converter::EnumToIndex(button->type, m_logicFunc_enumIndex);
    if (funcIndex < 0) funcIndex = 0;
    ui->comboBox_ButtonFunction->setCurrentIndex(funcIndex);
    // shift
    for (int i = 0; i < SHIFT_COUNT; i++) {
        if (button->shift_modificator == m_shiftList[i].deviceEnumIndex) {
            ui->comboBox_ShiftIndex->setCurrentIndex(i);
            break;
        }
    }
    // delay timer
    for (int i = 0; i < TIMER_COUNT; i++) {
        if (button->delay_timer == m_timerList[i].deviceEnumIndex) {
            ui->comboBox_DelayTimerIndex->setCurrentIndex(i);
            break;
        }
    }
    // toggle timer
    for (int i = 0; i < TIMER_COUNT; i++) {
        if (button->press_timer == m_timerList[i].deviceEnumIndex) {
            ui->comboBox_PressTimerIndex->setCurrentIndex(i);
            break;
        }
    }
}

void ButtonLogical::writeToConfig(dev_config_t &config) const
{
    button_t *button = &config.buttons[m_buttonIndex];

    button->physical_num = ui->spinBox_PhysicalButtonNumber->value() - 1; // -1 !!!!
    button->is_disabled = ui->checkBox_IsDisable->isChecked();
    button->is_inverted = ui->checkBox_IsInvert->isChecked();

    button->type = m_logicFunc_enumIndex.value(ui->comboBox_ButtonFunction->currentIndex());
    button->shift_modificator = m_shiftList[ui->comboBox_ShiftIndex->currentIndex()].deviceEnumIndex;
    button->delay_timer = m_timerList[ui->comboBox_DelayTimerIndex->currentIndex()].deviceEnumIndex;
    button->press_timer = m_timerList[ui->comboBox_PressTimerIndex->currentIndex()].deviceEnumIndex;
}
