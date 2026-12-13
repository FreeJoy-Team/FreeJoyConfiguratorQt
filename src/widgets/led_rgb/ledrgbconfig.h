#ifndef LEDRGBCONFIG_H
#define LEDRGBCONFIG_H

#include "common_types.h"
#include "ledrgb.h"
#include "colorpicker.h"
#include <QTimer>

namespace Ui {
class LedRGBConfig;
}

class LedRGBConfig : public QWidget
{
    Q_OBJECT

public:
    explicit LedRGBConfig(QWidget *parent = nullptr);
    ~LedRGBConfig();

    void readFromConfig();
    void writeToConfig(dev_config_t &config) const;
    void retranslateUi();

signals:
    void settingsChanged();

public slots:
    void updateLedsButtonState();

protected:
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    int effect() const;
    void updateEffect();
    void updatePreview();
    void resizeStrip(int count);
    void contextMenu(const QPoint &pos);
    void setColorToSelectedItems(const QColor &color);
    void syncPicker();

    Ui::LedRGBConfig *ui;
    LedStrip m_leds;
    LedStripDelegate m_delegate;
    QTimer m_timer;
    ColorPicker m_colorPicker;
};

#endif
