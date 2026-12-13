#include "help.h"
#include "ledrgbconfig.h"
#include "ui_ledrgbconfig.h"
#include "ledfunction.h"
#include "deviceconfig.h"
#include "global.h"
#include <QMenu>
#include <QWidgetAction>

LedRGBConfig::LedRGBConfig(QWidget *parent)
    : QWidget(parent), ui(new Ui::LedRGBConfig), m_delegate(m_leds, this)
{
    ui->setupUi(this);
    using Help::Topic;
    Help::attach(Topic::Strip, {ui->label, ui->spinBox_ledsCount});
    Help::attach(Topic::Static, {ui->radioButton_staticColor});
    Help::attach(Topic::Rainbow, {ui->radioButton_rainbow, ui->label_RBBrightness, ui->spinBox_RBBrightness});
    Help::attach(Topic::Flow, {ui->radioButton_flow});
    Help::attach(Topic::Interval, {ui->label_delay, ui->spinBox_delay});
    Help::attach(Topic::SimHub, {ui->radioButton_simHub});

    ui->horizontalLayout_Colors->addWidget(&m_colorPicker);
    auto *list = ui->listWidget_leds;
    list->setItemDelegate(&m_delegate);
    list->setMouseTracking(true);
    list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    list->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(list, &QListWidget::customContextMenuRequested, this, &LedRGBConfig::contextMenu);
    connect(list, &QListWidget::itemSelectionChanged, this, &LedRGBConfig::syncPicker);
    connect(list, &QListWidget::currentRowChanged, this, &LedRGBConfig::syncPicker);
    connect(&m_colorPicker, &ColorPicker::currentColorChanged, this, &LedRGBConfig::setColorToSelectedItems);

    connect(ui->spinBox_ledsCount, &QSpinBox::valueChanged, this, &LedRGBConfig::resizeStrip);
    connect(ui->spinBox_delay, &QSpinBox::valueChanged, this, &LedRGBConfig::updatePreview);
    connect(ui->spinBox_RBBrightness, &QSpinBox::valueChanged, this, &LedRGBConfig::updatePreview);
    for (auto *radio : {ui->radioButton_staticColor, ui->radioButton_rainbow,
                        ui->radioButton_simHub, ui->radioButton_flow}) {
        connect(radio, &QRadioButton::toggled, this, [this](bool checked) {
            if (checked)
                updateEffect();
        });
    }
    connect(&m_timer, &QTimer::timeout, this, [this] {
        m_delegate.advanceFrame();
        ui->listWidget_leds->viewport()->update();
    });
    ui->radioButton_staticColor->setChecked(true);
}

LedRGBConfig::~LedRGBConfig()
{
    delete ui;
}

void LedRGBConfig::retranslateUi()
{
    ui->retranslateUi(this);
}

void LedRGBConfig::contextMenu(const QPoint &pos)
{
    auto *list = ui->listWidget_leds;
    const int row = list->indexAt(pos).row();
    if (row < 0 || !m_colorPicker.isEnabled())
        return;

    auto &led = m_leds[row];
    QMenu menu(this);
    auto *action = new QWidgetAction(&menu);
    auto *editor = new LedFunction(&menu);
    action->setDefaultWidget(editor);
    menu.addAction(action);
    editor->setInverted(led.inverted);
    editor->setLogButton(led.button);
    menu.exec(list->viewport()->mapToGlobal(pos));

    if (led.inverted != editor->Inverted() || led.button != editor->logButtonNum()) {
        led.inverted = editor->Inverted();
        led.button = editor->logButtonNum();
        updateLedsButtonState();
        list->viewport()->update();
        emit settingsChanged();
    }
}

void LedRGBConfig::updateLedsButtonState()
{
    const auto &buttons = gEnv.pDeviceConfig->paramsReport.log_button_data;
    bool changed = false;
    for (int i = 0; i < ui->listWidget_leds->count(); ++i) {
        auto &led = m_leds[i];
        const int bit = led.button - 1;
        const bool pressed = bit >= 0 && bit < MAX_BUTTONS_NUM && (buttons[bit / 8] & (1 << (bit % 8)));
        if (pressed != led.pressed) {
            led.pressed = pressed;
            changed = true;
        }
    }
    if (changed)
        ui->listWidget_leds->viewport()->update();
}

void LedRGBConfig::syncPicker()
{
    auto *list = ui->listWidget_leds;
    auto *item = list->currentItem();
    if (!item || !item->isSelected())
        item = list->selectedItems().value(0);
    if (item) {
        m_colorPicker.setCurrentColor(m_leds[list->row(item)].color);
        if (ui->radioButton_flow->isChecked()) {
            m_delegate.resetFlow();
            updatePreview();
        }
    }
}

void LedRGBConfig::setColorToSelectedItems(const QColor &color)
{
    if (!m_colorPicker.isEnabled())
        return;
    auto *list = ui->listWidget_leds;
    bool changed = false;
    for (auto *item : list->selectedItems()) {
        auto &led = m_leds[list->row(item)];
        if (led.color.rgb() != color.rgb()) {
            led.color = QColor::fromRgb(color.rgb());
            changed = true;
        }
    }
    if (changed) {
        m_delegate.resetFlow();
        updatePreview();
        emit settingsChanged();
    }
}

int LedRGBConfig::effect() const
{
    if (ui->radioButton_rainbow->isChecked())
        return WS2812B_RAINBOW;
    if (ui->radioButton_simHub->isChecked())
        return WS2812B_SIMHUB;
    if (ui->radioButton_flow->isChecked())
        return WS2812B_FLOW;
    return WS2812B_STATIC;
}

void LedRGBConfig::updateEffect()
{
    const bool rainbow = ui->radioButton_rainbow->isChecked();
    const bool simHub = ui->radioButton_simHub->isChecked();
    const bool timed = rainbow || ui->radioButton_flow->isChecked();
    ui->spinBox_ledsCount->setMaximum(simHub ? NUM_RGB_LEDS_SH : NUM_RGB_LEDS);
    m_colorPicker.setEnabled(!rainbow && !simHub);
    ui->spinBox_delay->setEnabled(timed);
    ui->label_delay->setEnabled(timed);
    ui->spinBox_RBBrightness->setEnabled(rainbow);
    ui->label_RBBrightness->setEnabled(rainbow);
    resizeStrip(ui->spinBox_ledsCount->value());
}

void LedRGBConfig::resizeStrip(int count)
{
    auto *list = ui->listWidget_leds;
    while (list->count() < count)
        list->addItem(QString::number(list->count() + 1));
    while (list->count() > count)
        delete list->takeItem(list->count() - 1);

    // Keep scrolling available while colour editing is locked.
    const bool editable = ui->radioButton_staticColor->isChecked() || ui->radioButton_flow->isChecked();
    for (int i = 0; i < count; ++i)
        list->item(i)->setFlags(editable ? Qt::ItemIsSelectable | Qt::ItemIsEnabled : Qt::NoItemFlags);

    updateLedsButtonState();
    updatePreview();
}

void LedRGBConfig::updatePreview()
{
    const int mode = effect();
    const int count = ui->listWidget_leds->count();
    const int brightness = ui->spinBox_RBBrightness->value();
    m_delegate.setPreview(mode, brightness, count);
    const bool animated = (mode == WS2812B_RAINBOW && brightness > 0 && count > 0)
                          || (mode == WS2812B_FLOW && count > 1);
    if (animated && isEnabled() && isVisible())
        m_timer.start(ui->spinBox_delay->value());
    else
        m_timer.stop();
    ui->listWidget_leds->viewport()->update();
}

void LedRGBConfig::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    updatePreview();
}

void LedRGBConfig::hideEvent(QHideEvent *event)
{
    m_timer.stop();
    QWidget::hideEvent(event);
}

void LedRGBConfig::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::EnabledChange)
        updatePreview();
}

void LedRGBConfig::readFromConfig()
{
    const auto &config = gEnv.pDeviceConfig->config;
    for (int i = 0; i < NUM_RGB_LEDS; ++i) {
        const auto &source = config.rgb_leds[i];
        auto &led = m_leds[i];
        led.color = QColor(source.color.r, source.color.g, source.color.b);
        led.button = qBound(0, source.input_num + 1, MAX_BUTTONS_NUM);
        led.inverted = source.is_inverted;
    }

    switch (config.rgb_effect) {
    case WS2812B_RAINBOW: ui->radioButton_rainbow->setChecked(true); break;
    case WS2812B_SIMHUB: ui->radioButton_simHub->setChecked(true); break;
    case WS2812B_FLOW: ui->radioButton_flow->setChecked(true); break;
    default: ui->radioButton_staticColor->setChecked(true); break;
    }
    ui->spinBox_ledsCount->setValue(config.rgb_count);
    ui->spinBox_delay->setValue(config.rgb_delay_ms);
    ui->spinBox_RBBrightness->setValue(config.rgb_brightness);
    updateLedsButtonState();
    m_delegate.resetFlow();
    syncPicker();
    updatePreview();
}

void LedRGBConfig::writeToConfig(dev_config_t &config) const
{
    for (int i = 0; i < ui->listWidget_leds->count(); ++i) {
        const auto &led = m_leds[i];
        auto &dest = config.rgb_leds[i];
        dest.color.r = led.color.red();
        dest.color.g = led.color.green();
        dest.color.b = led.color.blue();
        dest.input_num = led.button - 1;
        dest.is_inverted = led.inverted;
    }

    config.rgb_effect = effect();
    config.rgb_count = ui->spinBox_ledsCount->value();
    config.rgb_delay_ms = ui->spinBox_delay->value();
    config.rgb_brightness = ui->spinBox_RBBrightness->value();
}
