#ifndef LEDRGBCONFIG_H
#define LEDRGBCONFIG_H

#include "common_types.h"
#include <QWidget>
#include "ledrgb.h"
#include "colorpicker.h"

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
    void itemClicked(QListWidgetItem *item);
    void setColorToSelectedItems(const QColor &color);
    void updateLedsButtonState();

private slots:
    void on_radioButton_staticColor_clicked(bool checked);
    void on_radioButton_rainbow_clicked(bool checked);
    void on_radioButton_simHub_clicked(bool checked);
    void on_radioButton_flow_clicked(bool checked);

    void on_spinBox_ledsCount_valueChanged(int value);

    void contextMenu(const QPoint &pos);

private:
    Ui::LedRGBConfig *ui;

    QList<LedRGB *> m_rgbPtrList;
    ColorPicker m_colorPicker;
};

#endif // LEDRGBCONFIG_H
