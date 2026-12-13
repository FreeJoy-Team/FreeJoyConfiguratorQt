#ifndef BUTTONLOGICAL_H
#define BUTTONLOGICAL_H

#include "common_types.h"
#include <QWidget>

#include "deviceconfig.h"
#include "global.h"
//#include <QThread>

#define TIMER_COUNT 4 // "NO timer" + count
#define SHIFT_COUNT 6

namespace Ui {
class ButtonLogical;
}

class ButtonLogical : public QWidget
{
    Q_OBJECT

public:
    explicit ButtonLogical(int buttonIndex, QWidget *parent = nullptr);
    ~ButtonLogical();
    void readFromConfig();
    void writeToConfig(dev_config_t &config) const;

    void initialization();

    void setMaxPhysButtons(int maxPhysButtons);
    void setSpinBoxOnOff(int maxPhysButtons);

    void setButtonState(bool setState);

    void setPhysicButton(int buttonIndex);
    void setAutoPhysBut(bool enabled);
    int currentFocus() const;

    void disableButtonType(button_type_t type, bool disable);
    button_type_t currentButtonType();

    void retranslateUi();

signals:
    void functionTypeChanged(button_type_t current, button_type_t previous, int buttonIndex);

private slots:
    void editingOnOff(int value);
    void functionIndexChanged(int index);

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;

private:
    Ui::ButtonLogical *ui;
    int m_functionPrevType;
    bool m_currentState;
    bool m_debugState;
    int m_buttonIndex;
    static int m_currentFocus;
    static bool m_autoPhysButEnabled;
    QElapsedTimer m_lastAct;

    QVector<int> m_logicFunc_enumIndex;

    struct ButtonOption {
        int deviceEnumIndex;
        const char *guiName;
    };

    inline static constexpr ButtonOption m_timerList[TIMER_COUNT] = // order must be as in common_types.h!!!!!!!!!!!          // static ?
    {
        {BUTTON_TIMER_OFF,      QT_TR_NOOP("-")},
        {BUTTON_TIMER_1,        QT_TR_NOOP("Timer 1")},
        {BUTTON_TIMER_2,        QT_TR_NOOP("Timer 2")},
        {BUTTON_TIMER_3,        QT_TR_NOOP("Timer 3")},
    };

    inline static constexpr ButtonOption m_shiftList[SHIFT_COUNT] = // order must be as in common_types.h!!!!!!!!!!!          // static ?
    {
        {0,        QT_TR_NOOP("-")},
        {1,        QT_TR_NOOP("Shift 1")},
        {2,        QT_TR_NOOP("Shift 2")},
        {3,        QT_TR_NOOP("Shift 3")},
        {4,        QT_TR_NOOP("Shift 4")},
        {5,        QT_TR_NOOP("Shift 5")},
    };
    //static ButtonOption logical_function_list_[LOGICAL_FUNCTION_COUNT];

    inline static const QVector<ButtonOption> m_logicFunctionList = // any order          // static ?
    {{
        {BUTTON_NORMAL,        QT_TR_NOOP("Button normal")},
        {BUTTON_TOGGLE,        QT_TR_NOOP("Button toggle")},
        {TOGGLE_SWITCH,        QT_TR_NOOP("Toggle switch ON/OFF")},
        {TOGGLE_SWITCH_ON,     QT_TR_NOOP("Toggle switch ON")},
        {TOGGLE_SWITCH_OFF,    QT_TR_NOOP("Toggle switch OFF")},
        {POV1_UP,              QT_TR_NOOP("POV1 Up")},
        {POV1_RIGHT,           QT_TR_NOOP("POV1 Right")},
        {POV1_DOWN,            QT_TR_NOOP("POV1 Down")},
        {POV1_LEFT,            QT_TR_NOOP("POV1 Left")},
        {POV1_CENTER,          QT_TR_NOOP("POV1 Center")},
        {POV2_UP,              QT_TR_NOOP("POV2 Up")},
        {POV2_RIGHT,           QT_TR_NOOP("POV2 Right")},
        {POV2_DOWN,            QT_TR_NOOP("POV2 Down")},
        {POV2_LEFT,            QT_TR_NOOP("POV2 Left")},
        {POV2_CENTER,          QT_TR_NOOP("POV2 Center")},
        {POV3_UP,              QT_TR_NOOP("POV3 Up")},
        {POV3_RIGHT,           QT_TR_NOOP("POV3 Right")},
        {POV3_DOWN,            QT_TR_NOOP("POV3 Down")},
        {POV3_LEFT,            QT_TR_NOOP("POV3 Left")},
        {POV4_UP,              QT_TR_NOOP("POV4 Up")},
        {POV4_RIGHT,           QT_TR_NOOP("POV4 Right")},
        {POV4_DOWN,            QT_TR_NOOP("POV4 Down")},
        {POV4_LEFT,            QT_TR_NOOP("POV4 Left")},
        {ENCODER_INPUT_A,      QT_TR_NOOP("Encoder A")},
        {ENCODER_INPUT_B,      QT_TR_NOOP("Encoder B")},
        {RADIO_BUTTON1,        QT_TR_NOOP("Radio button 1")},
        {RADIO_BUTTON2,        QT_TR_NOOP("Radio button 2")},
        {RADIO_BUTTON3,        QT_TR_NOOP("Radio button 3")},
        {RADIO_BUTTON4,        QT_TR_NOOP("Radio button 4")},
        {SEQUENTIAL_TOGGLE,    QT_TR_NOOP("Sequential toggle")},
        {SEQUENTIAL_BUTTON,    QT_TR_NOOP("Sequential button")},
    }};
};

#endif // BUTTONLOGICAL_H
