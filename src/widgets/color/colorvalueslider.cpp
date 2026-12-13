#include "colorvalueslider.h"
#include <QWheelEvent>
#include <QMouseEvent>
#include <QStyleOptionFrame>
#include <QPainter>

ColorValueSlider::ColorValueSlider(QWidget *parent)
    : ColorValueSlider{Qt::Horizontal, parent}
{
}

ColorValueSlider::ColorValueSlider(Qt::Orientation orientation, QWidget *parent)
    : QSlider{orientation, parent}
    , m_mouseInside(false)
{
    setTickPosition(NoTicks);
    setMaximum(255);
    setValue(255);
    setMinimum(0);
    m_gradient.setCoordinateMode(QGradient::StretchToDeviceMode);
    m_gradient.setSpread(QGradient::RepeatSpread);
    m_gradient.setColorAt(0, QColor(Qt::black));
    m_gradient.setColorAt(1, Qt::white);
}


void ColorValueSlider::setCurrentColor(const QColor &color)
{
    m_gradient.setColorAt(1, QColor::fromHsvF(color.hueF(), color.saturationF(), 1.0f));
    setValue(color.value());
    update();
}

void ColorValueSlider::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)
    QPainter painter(this);
    QStyleOptionFrame panel;
    panel.initFrom(this);
    panel.lineWidth = 1;
    panel.midLineWidth = 0;
    panel.state |= QStyle::State_Sunken;
    style()->drawPrimitive(QStyle::PE_Frame, &panel, &painter, this);
    QRect r = style()->subElementRect(QStyle::SE_FrameContents, &panel, this);
    painter.setClipRect(r);

    int gradientDirection = invertedAppearance() ? -1 : 1;

    QLinearGradient grad(m_gradient);
    // widget disabled
    if (isEnabled() == false) {
        grad.setColorAt(1, QColor(Qt::gray));
    }

    if(orientation() == Qt::Horizontal) {
        grad.setFinalStop(gradientDirection, 0);
    } else {
        grad.setFinalStop(0, -gradientDirection);
    }

    painter.setPen(Qt::NoPen);
    painter.setBrush(grad);
    painter.drawRect(1,1,geometry().width()-2,geometry().height()-2);
    const qreal fraction = (value() - minimum()) / qreal(qMax(1, maximum() - minimum()));
    const qreal pos = (orientation() == Qt::Vertical) != invertedAppearance() ? 1 - fraction : fraction;
    const bool vertical = orientation() == Qt::Vertical;
    const qreal offset = 2.5 + pos * ((vertical ? height() : width()) - 5);
    const QLineF mark = vertical ? QLineF(1, offset, width() - 1, offset)
                                : QLineF(offset, 1, offset, height() - 1);
    painter.setPen(QPen(Qt::black, m_mouseInside ? 5 : 4));
    painter.drawLine(mark);
    painter.setPen(QPen(Qt::white, 2));
    painter.drawLine(mark);
}

void ColorValueSlider::moveTo(const QPointF &point)
{
    const bool vertical = orientation() == Qt::Vertical;
    const int span = qMax(1, (vertical ? height() : width()) - 5);
    const qreal offset = (vertical ? point.y() : point.x()) - 2.5;
    const qreal pos = qBound(0.0, offset / span, 1.0);
    const qreal fraction = vertical != invertedAppearance() ? 1 - pos : pos;
    setSliderPosition(qRound(minimum() + fraction * (maximum() - minimum())));
}

void ColorValueSlider::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        setSliderDown(true);
        moveTo(event->position());
    } else {
        QSlider::mousePressEvent(event);
    }
}

void ColorValueSlider::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
        setSliderDown(false);
    else
        QSlider::mouseReleaseEvent(event);
}

void ColorValueSlider::mouseMoveEvent(QMouseEvent *event)
{
    if (isSliderDown())
        moveTo(event->position());
    else
        QSlider::mouseMoveEvent(event);
}

void ColorValueSlider::leaveEvent(QEvent *event)
{
    QSlider::leaveEvent(event);
    m_mouseInside = false;
    update();
}

void ColorValueSlider::enterEvent(QEnterEvent *event)
{
    QSlider::enterEvent(event);
    m_mouseInside = true;
    update();
}

void ColorValueSlider::wheelEvent(QWheelEvent *event)
{
    QPoint numPixels = event->pixelDelta();
    QPoint numDegrees = event->angleDelta() / 8;

    if (!numPixels.isNull()) {
        //scrollWithPixels(numPixels);  // for mac, not finished
    } else if (!numDegrees.isNull()) {
        QPoint numSteps = numDegrees / 15;
        setValue(value() + numSteps.y());
    }
    event->accept();
}
