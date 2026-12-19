#include "help.h"
#include "buttonphysical.h"
#include "ui_buttonphysical.h"

#include <QStyle>

ButtonPhysical::ButtonPhysical(int buttonNumber, QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::ButtonPhysical)
{
    ui->setupUi(this);
    using Help::Topic;
    Help::attach(Topic::Physical, {ui->label_PhysicalButton});

    m_currentState = false;
    m_buttonIndex = buttonNumber;
    ui->label_PhysicalButton->setNum(m_buttonIndex + 1);
}

ButtonPhysical::~ButtonPhysical()
{
    delete ui;
}

void ButtonPhysical::setButtonState(bool state)
{
    // Keep pulses shorter than one display frame visible.
    if (state == m_currentState || (!state && !m_lastAct.hasExpired(30)))
        return;

    m_currentState = state;
    auto *label = ui->label_PhysicalButton;
    label->setProperty("pressed", state);
    label->style()->unpolish(label);
    label->style()->polish(label);
    label->update();
    if (state) {
        m_lastAct.start();
        emit physButtonPressed(m_buttonIndex);
    }
}
