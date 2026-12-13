#ifndef COLORPICKER_H
#define COLORPICKER_H

#include <QWidget>

namespace Ui {
class ColorPicker;
}

class ColorPicker : public QWidget
{
    Q_OBJECT

public:
    explicit ColorPicker(QWidget *parent = nullptr);
    ~ColorPicker();

    QColor currentColor() const;
    void setCurrentColor(const QColor &color);

signals:
    void currentColorChanged(const QColor &color);

private:
    void applyColor(const QColor &color);

    Ui::ColorPicker *ui;

    QColor m_currentColor;
};

#endif // COLORPICKER_H
