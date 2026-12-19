#include "help.h"
#include "axesextended.h"
#include "ui_axesextended.h"

#include "converter.h"
#include "axes.h"

AxesExtended::AxesExtended(int axisNumber, QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::AxesExtended)
{
    ui->setupUi(this);
    using Help::Topic;
    Help::attach(Topic::Channel, {ui->text_chanelEncoder, ui->spinBox_ChanelEncoder});
    Help::attach(Topic::Address, {ui->text_i2cAddress, ui->comboBox_I2cAddress});
    Help::attach(Topic::Filter, {ui->label_Filter, ui->sliderH_Filter});
    Help::attach(Topic::Dead, {ui->text_deadband, ui->spinBox_Deadband});
    Help::attach(Topic::Dynamic, {ui->checkBox_DynDeadband});
    Help::attach(Topic::Resolution, {ui->text_resolution, ui->spinBox_Resolution, ui->text_bits});
    Help::attach(Topic::Offset, {ui->text_offset, ui->spinBox_Offset, ui->text_angle});
    Help::attach(Topic::Scale, {ui->text_prescaler, ui->spinBox_Prescaler});
    Help::attach(Topic::Mix, {ui->text_function, ui->text_axisSource2, ui->comboBox_AxisSource2});
    Help::attach(Topic::Aux, {ui->text_button1, ui->spinBox_Button1, ui->text_button2, ui->spinBox_Button2,
                              ui->text_button3, ui->spinBox_Button3});
    Help::attach(Topic::Trim, {ui->text_stepDiv, ui->spinBox_StepDiv});
    Help::choices(ui->comboBox_Function, {Topic::Mix, Topic::Plus, Topic::Minus, Topic::Equal});
    for (auto *combo : {ui->comboBox_Button1, ui->comboBox_Button3})
        Help::choices(combo, {Topic::EnableMix, Topic::EnableScale, Topic::Recenter, Topic::TrimReset,
                              Topic::Trim, Topic::Trim});
    Help::choices(ui->comboBox_Button2, {Topic::EnableMix, Topic::EnableScale, Topic::Recenter, Topic::TrimReset});

    m_axisNumber = axisNumber;

    // I2C
    m_i2c_enumIndex.reserve(m_i2cPtrList.size());
    for (int i = 0; i < m_i2cPtrList.size(); ++i) {
        ui->comboBox_I2cAddress->addItem(m_i2cPtrList[i].guiName);
        m_i2c_enumIndex.push_back(m_i2cPtrList[i].deviceEnumIndex);
    }
    // function
    m_function_enumIndex.reserve(m_functionList.size());
    for (int i = 0; i < m_functionList.size(); ++i) {
        ui->comboBox_Function->addItem(m_functionList[i].guiName);
        m_function_enumIndex.push_back(m_functionList[i].deviceEnumIndex);
    }
    // button 1 and 3
    m_button_1_3_enumIndex.reserve(m_button_1_3_list.size());
    for (int i = 0; i < m_button_1_3_list.size(); ++i) {
        ui->comboBox_Button1->addItem(m_button_1_3_list[i].guiName);
        ui->comboBox_Button3->addItem(m_button_1_3_list[i].guiName);
        m_button_1_3_enumIndex.push_back(m_button_1_3_list[i].deviceEnumIndex);
    }
    // button 2
    m_button_2_enumIndex.reserve(m_button_2_list.size());
    for (int i = 0; i < m_button_2_list.size(); ++i) {
        ui->comboBox_Button2->addItem(m_button_2_list[i].guiName);
        m_button_2_enumIndex.push_back(m_button_2_list[i].deviceEnumIndex);
    }
    // function axis
    for (int i = 0; i < axesList().size(); ++i) {
        ui->comboBox_AxisSource2->addItem(axesList()[i].guiName);
    }

    ui->comboBox_Button1->setCurrentIndex(AXIS_BUTTON_DOWN);
    ui->comboBox_Button2->setCurrentIndex(AXIS_BUTTON_RESET);
    ui->comboBox_Button3->setCurrentIndex(AXIS_BUTTON_UP);
    // set ADS1115_00 selected
    ui->comboBox_I2cAddress->setCurrentIndex(1);

    // set filter text
    ui->label_Filter->setText(tr("Filter") + " " + m_filterList[ui->sliderH_Filter->value()].guiName);

    // filter changed
    connect(ui->sliderH_Filter, &QSlider::valueChanged, this, &AxesExtended::filterChanged);
    // function changed
    connect(ui->comboBox_Function, qOverload<int>(&QComboBox::currentIndexChanged),
            this, &AxesExtended::functionIndexChanged);
}

AxesExtended::~AxesExtended()
{
    delete ui;
}

void AxesExtended::retranslateUi()
{
    ui->retranslateUi(this);
}

void AxesExtended::setI2CEnabled(bool isEnable)
{
    ui->comboBox_I2cAddress->setEnabled(isEnable);
}

void AxesExtended::filterChanged(int filterLevel)
{
    ui->label_Filter->setText(tr("Filter") + " " + m_filterList[filterLevel].guiName);
}

void AxesExtended::functionIndexChanged(int index)
{
    if (index > 0) {
        ui->comboBox_AxisSource2->setEnabled(true);
    } else {
        ui->comboBox_AxisSource2->setEnabled(false);
    }
}

void AxesExtended::readFromConfig()
{
    //ui->comboBox_I2cAddress->setCurrentIndex(Converter::EnumToIndex(axisCfg->i2c_address, m_i2c_enumIndex));
    axis_config_t *axisCfg = &gEnv.pDeviceConfig->config.axis_config[m_axisNumber];
    auto selectEnum = [](QComboBox *combo, int value, const auto &list, int fallback = 0) {
        int idx = Converter::EnumToIndex(value, list);
        combo->setCurrentIndex(idx >= 0 ? idx : fallback);
    };
    // I2C, sources, function
    selectEnum(ui->comboBox_I2cAddress, axisCfg->i2c_address, m_i2c_enumIndex, 1);
    selectEnum(ui->comboBox_AxisSource2, axisCfg->source_secondary, axesList(), 0);
    selectEnum(ui->comboBox_Function, axisCfg->function, m_function_enumIndex, 0);
    // chanel
    ui->spinBox_ChanelEncoder->setValue(axisCfg->channel);
    // buttons
    selectEnum(ui->comboBox_Button1, axisCfg->button1_type, m_button_1_3_enumIndex, AXIS_BUTTON_DOWN);
    ui->spinBox_Button1->setValue(axisCfg->button1 + 1);
    selectEnum(ui->comboBox_Button2, axisCfg->button2_type, m_button_2_enumIndex, AXIS_BUTTON_RESET);
    ui->spinBox_Button2->setValue(axisCfg->button2 + 1);
    selectEnum(ui->comboBox_Button3, axisCfg->button3_type, m_button_1_3_enumIndex, AXIS_BUTTON_UP);
    ui->spinBox_Button3->setValue(axisCfg->button3 + 1);
    // divider, prescaler
    ui->spinBox_StepDiv->setValue(axisCfg->divider);
    ui->spinBox_Prescaler->setValue(axisCfg->prescaler);
    // resolution, offset
    ui->spinBox_Resolution->setValue(axisCfg->resolution + 1);
    ui->spinBox_Offset->setValue(axisCfg->offset_angle * 15);
    //deadband
    ui->checkBox_DynDeadband->setChecked(axisCfg->is_dynamic_deadband);
    ui->spinBox_Deadband->setValue(axisCfg->deadband_size);
    // filter
    ui->sliderH_Filter->setValue(axisCfg->filter);
}

void AxesExtended::writeToConfig(dev_config_t &config) const
{
    axis_config_t *axisCfg = &config.axis_config[m_axisNumber];
    // I2C, sources, function
    axisCfg->i2c_address = m_i2cPtrList.value(ui->comboBox_I2cAddress->currentIndex()).deviceEnumIndex;
    axisCfg->source_secondary = axesList().value(ui->comboBox_AxisSource2->currentIndex()).deviceEnumIndex;
    axisCfg->function = m_functionList.value(ui->comboBox_Function->currentIndex()).deviceEnumIndex;
    // chanel
    axisCfg->channel = ui->spinBox_ChanelEncoder->value();
    // buttons
    axisCfg->button1_type = m_button_1_3_list.value(ui->comboBox_Button1->currentIndex()).deviceEnumIndex;
    axisCfg->button1 = ui->spinBox_Button1->value() - 1;
    axisCfg->button2_type = m_button_2_list.value(ui->comboBox_Button2->currentIndex()).deviceEnumIndex;
    axisCfg->button2 = ui->spinBox_Button2->value() - 1;
    axisCfg->button3_type = m_button_1_3_list.value(ui->comboBox_Button3->currentIndex()).deviceEnumIndex;
    axisCfg->button3 = ui->spinBox_Button3->value() - 1;
    // divider, prescaler
    axisCfg->divider = ui->spinBox_StepDiv->value();
    axisCfg->prescaler = ui->spinBox_Prescaler->value();
    // resolution, offset
    axisCfg->resolution = ui->spinBox_Resolution->value() - 1;
    axisCfg->offset_angle = ui->spinBox_Offset->value() / 15;
    // deadband
    axisCfg->is_dynamic_deadband = ui->checkBox_DynDeadband->isChecked();
    axisCfg->deadband_size = ui->spinBox_Deadband->value();
    // filter
    axisCfg->filter = ui->sliderH_Filter->value();
}
