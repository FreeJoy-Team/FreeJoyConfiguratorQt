#include "help.h"
#include "currentconfig.h"
#include "ui_currentconfig.h"
#include "common_defines.h"

static void setCount(QLabel *label, int count)
{
    label->setNum(count);
    label->setEnabled(count != 0);
}

CurrentConfig::CurrentConfig(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::CurrentConfig)
{
    ui->setupUi(this);
    using Help::Topic;
    Help::attach(Topic::Source, {ui->text_AxisSources, ui->label_AxisSources});
    Help::attach(Topic::Zones, {ui->text_ButtonsFromAxes, ui->label_ButtonFromAxes});
    Help::attach(Topic::Registers, {ui->text_buttonsFromShiftRegs, ui->label_ButtonsFromShiftRegs});
    Help::attach(Topic::Matrix, {ui->text_RowsOfButtons, ui->label_RowsOfButtons, ui->text_ColumnsOfButtons,
                              ui->label_ColumnsOfButtons, ui->text_ButtonsFromMatrix,
                              ui->label_ButtonsFromMatrix});
    Help::attach(Topic::Physical, {ui->text_SingleButtons, ui->label_SingleButtons});
    Help::attach(Topic::Total, {ui->text_TotalButtons, ui->label_TotalButtons});
    Help::attach(Topic::LedTotal, {ui->text_TotalLEDs, ui->label_TotalLEDs});

    m_defaultLabelStyle = "";
    m_maxButtonsWarning = false;
    m_axisSources = 0;
    m_buttonsFromAxes = 0;
    m_buttonsFromShiftRegs = 0;
    m_singleButtons = 0;
    m_rowsOfButtons = 0;
    m_columnsOfButtons = 0;
    m_singleLed = 0;
    m_rowsOfLed = 0;
    m_columnsOfLed = 0;

    m_limit = false;

    for (auto *label : {ui->label_AxisSources, ui->label_ButtonFromAxes, ui->label_ButtonsFromShiftRegs,
                        ui->label_RowsOfButtons, ui->label_ColumnsOfButtons, ui->label_ButtonsFromMatrix,
                        ui->label_SingleButtons, ui->label_TotalButtons, ui->label_TotalLEDs}) {
        setCount(label, 0);
    }
}

void CurrentConfig::retranslateUi()
{
    ui->retranslateUi(this);
}

CurrentConfig::~CurrentConfig()
{
    delete ui;
}


void CurrentConfig::setConfig(int type, int changedHowMuch)
{
    if (type == AXIS_SOURCE){      //int source_enum, bool is_add      axesSourceChanged
        m_axisSources += changedHowMuch;
        setCount(ui->label_AxisSources, m_axisSources);
//        if (changedHowMuch > 0){
//            emit axesSourceChanged(pinNumber - 1, true);
//        } else {
//            emit axesSourceChanged(pinNumber - 1, false);
//        }
    }
    else if (type == SINGLE_BUTTON){
        m_singleButtons += changedHowMuch;
        setCount(ui->label_SingleButtons, m_singleButtons);
        totalButtonsChanged(m_buttonsFromShiftRegs + m_buttonsFromAxes + m_singleButtons + (m_columnsOfButtons * m_rowsOfButtons));
    }
    else if (type == ROW_OF_BUTTONS){
        m_rowsOfButtons += changedHowMuch;
        setCount(ui->label_RowsOfButtons, m_rowsOfButtons);
        setCount(ui->label_ButtonsFromMatrix, m_columnsOfButtons * m_rowsOfButtons);
        totalButtonsChanged(m_buttonsFromShiftRegs + m_buttonsFromAxes + m_singleButtons + (m_columnsOfButtons * m_rowsOfButtons));
    }
    else if (type == COLUMN_OF_BUTTONS){
        m_columnsOfButtons += changedHowMuch;
        setCount(ui->label_ColumnsOfButtons, m_columnsOfButtons);
        setCount(ui->label_ButtonsFromMatrix, m_columnsOfButtons * m_rowsOfButtons);
        totalButtonsChanged(m_buttonsFromShiftRegs + m_buttonsFromAxes + m_singleButtons + (m_columnsOfButtons * m_rowsOfButtons));
    }
    else if (type == SINGLE_LED){
        m_singleLed += changedHowMuch;
        totalLEDsChanged(m_singleLed + (m_rowsOfLed * m_columnsOfLed));
    }
    else if (type == ROW_OF_LED){
        m_rowsOfLed += changedHowMuch;
        totalLEDsChanged(m_singleLed + (m_rowsOfLed * m_columnsOfLed));
    }
    else if (type == COLUMN_OF_LED){
        m_columnsOfLed += changedHowMuch;
        totalLEDsChanged(m_singleLed + (m_rowsOfLed * m_columnsOfLed));
    }
}

void CurrentConfig::a2bCountChanged(int count)
{
    m_buttonsFromAxes = count;
    setCount(ui->label_ButtonFromAxes, m_buttonsFromAxes);
    int totalButtons = m_buttonsFromShiftRegs + m_buttonsFromAxes + m_singleButtons + (m_columnsOfButtons * m_rowsOfButtons);
    totalButtonsChanged(totalButtons);
}

void CurrentConfig::shiftRegButtonsCountChanged(int count)
{
    m_buttonsFromShiftRegs = count;
    setCount(ui->label_ButtonsFromShiftRegs, m_buttonsFromShiftRegs);
    int totalButtons = m_buttonsFromShiftRegs + m_buttonsFromAxes + m_singleButtons + (m_columnsOfButtons * m_rowsOfButtons);
    totalButtonsChanged(totalButtons);
}

void CurrentConfig::totalButtonsChanged(int count)
{
    setCount(ui->label_TotalButtons, count);
    if (count > MAX_BUTTONS_NUM && !m_maxButtonsWarning) {
        m_defaultLabelStyle = ui->label_TotalButtons->styleSheet();
        ui->label_TotalButtons->setStyleSheet(m_defaultLabelStyle + QStringLiteral("background-color: rgb(200, 0, 0);"));
        ui->text_TotalButtons->setStyleSheet(m_defaultLabelStyle + QStringLiteral("background-color: rgb(200, 0, 0);"));
        m_maxButtonsWarning = true;
        if (m_limit == false) {
            m_limit = true;
            emit limitReached(true);
        }
    } else if (m_maxButtonsWarning == true) {   // && count <= MAX_BUTTONS_NUM
        ui->label_TotalButtons->setStyleSheet(m_defaultLabelStyle);
        ui->text_TotalButtons->setStyleSheet(m_defaultLabelStyle);
        m_maxButtonsWarning = false;
        if (m_limit) {
            m_limit = false;
            emit limitReached(false);
        }
    }
    emit totalButtonsValueChanged(count);
}

void CurrentConfig::totalLEDsChanged(int count)
{
    setCount(ui->label_TotalLEDs, count);
    if (count > MAX_LEDS_NUM){
        m_defaultLabelStyle = ui->label_TotalLEDs->styleSheet();
        ui->label_TotalLEDs->setStyleSheet(m_defaultLabelStyle + QStringLiteral("background-color: rgb(200, 0, 0);"));
        ui->text_TotalLEDs->setStyleSheet(m_defaultLabelStyle + QStringLiteral("background-color: rgb(200, 0, 0);"));
        if (m_limit == false) {
            m_limit = true;
            emit limitReached(true);
        }
    } else {
        ui->text_TotalLEDs->setStyleSheet(m_defaultLabelStyle);
        if (m_limit) {
            m_limit = false;
            emit limitReached(false);
        }
    }
    emit totalLEDsValueChanged(count);
}

bool CurrentConfig::limitIsReached()
{
    return m_limit;
}
