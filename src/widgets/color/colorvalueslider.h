
#ifndef COLORVALUESLIDER_H
#define COLORVALUESLIDER_H

#include <QSlider>
#include <QGradient>


class ColorValueSlider : public QSlider
{
    Q_OBJECT
public:
    explicit ColorValueSlider(QWidget *parent = nullptr);
    explicit ColorValueSlider(Qt::Orientation orientation, QWidget *parent = nullptr);

    void setCurrentColor(const QColor &color);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void enterEvent(QEnterEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    void moveTo(const QPointF &point);
    QLinearGradient m_gradient;
    bool m_mouseInside;
};

#endif // COLORVALUESLIDER_H
