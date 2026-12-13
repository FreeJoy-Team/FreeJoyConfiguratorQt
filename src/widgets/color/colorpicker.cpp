#include "help.h"
#include "colorpicker.h"
#include "ui_colorpicker.h"

#include <QSignalBlocker>

ColorPicker::ColorPicker(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::ColorPicker),
    m_currentColor(QColor(Qt::white))
{
    ui->setupUi(this);
    using Help::Topic;
    Help::attach(Topic::Color, {ui->widget_colorCell, ui->widget_colorWheel, ui->widget_valueSlider,
                              ui->spinBox_red, ui->spinBox_green, ui->spinBox_blue, ui->spinBox_value,
                              ui->label_5, ui->label_6, ui->label_7, ui->label_8, ui->label_color});

    ui->widget_valueSlider->setOrientation(Qt::Vertical);
    ui->widget_valueSlider->setMinimumWidth(25);
    ui->widget_colorWheel->setMinimumSize(150, 150);
    setCurrentColor(m_currentColor);

    for (auto *channel : {ui->spinBox_red, ui->spinBox_green, ui->spinBox_blue}) {
        connect(channel, &QSpinBox::valueChanged, this, [this] {
            applyColor(QColor(ui->spinBox_red->value(), ui->spinBox_green->value(), ui->spinBox_blue->value()));
        });
    }
    const auto setBrightness = [this](int value) {
        applyColor(QColor::fromHsvF(m_currentColor.hueF(), m_currentColor.saturationF(), value / 255.0f));
    };
    connect(ui->spinBox_value, &QSpinBox::valueChanged, this, setBrightness);
    connect(ui->widget_valueSlider, &QSlider::valueChanged, this, setBrightness);
    connect(ui->widget_colorWheel, &ColorWheel::currentColorChanged, this, [this](const QColor &color) {
        // A newly assigned LED starts at black. Its first wheel pick should be visible.
        const float value = m_currentColor.value() ? m_currentColor.valueF() : 1.0f;
        applyColor(QColor::fromHsvF(color.hueF(), color.saturationF(), value));
    });
    connect(ui->widget_colorCell, &ColorCells::currentColorChanged, this, &ColorPicker::applyColor);
}

ColorPicker::~ColorPicker()
{
    delete ui;
}

QColor ColorPicker::currentColor() const
{
    return m_currentColor;
}

void ColorPicker::applyColor(const QColor &color)
{
    setCurrentColor(color);
    emit currentColorChanged(m_currentColor);
}

// Selecting an LED only refreshes the editor. In particular it must never
// propagate its colour to the other LEDs in a multi-selection.
void ColorPicker::setCurrentColor(const QColor &color)
{
    m_currentColor = color;
    const QSignalBlocker red(ui->spinBox_red), green(ui->spinBox_green), blue(ui->spinBox_blue);
    const QSignalBlocker value(ui->spinBox_value), slider(ui->widget_valueSlider);
    ui->spinBox_red->setValue(color.red());
    ui->spinBox_green->setValue(color.green());
    ui->spinBox_blue->setValue(color.blue());
    ui->spinBox_value->setValue(color.value());
    ui->widget_valueSlider->setCurrentColor(color);
    ui->widget_colorWheel->setCurrentColor(color);
    ui->label_color->setStyleSheet(QStringLiteral(
        "QLabel { background: %1; border-radius: 4px; } QLabel:disabled { background: palette(mid); }")
        .arg(color.name()));
}
