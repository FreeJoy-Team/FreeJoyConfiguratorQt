#include "colorwheel.h"
#include <QPaintEvent>
#include <QPainter>
#include <QStyleOptionFrame>
#include <QtMath>

ColorWheel::ColorWheel(QWidget *parent)
    : QWidget{parent}
    , m_mousePressed(false)
    , m_picker(0, 0, m_pickerSize, m_pickerSize)
    , m_currentColor(QColor(Qt::white))
{
    resize(200, 200);
    setMouseTracking(true);
}

ColorWheel::~ColorWheel()
{}

void ColorWheel::setCurrentColor(const QColor &color)
{
    const QColor col = QColor::fromHsvF(color.hueF(), color.saturationF(), 1.0f);
    if (col == m_currentColor)
        return;

    m_currentColor = col;
    m_picker.moveCenter(colorToPos(col));
    update();
}

QColor ColorWheel::currentColor() const
{
    return m_currentColor;
}

// draw pixmap only on resize, performance reson
QPixmap ColorWheel::drawColorWheel()
{
    QPixmap pix (rect().size());
    pix.fill(Qt::transparent);

    QPainter painter(&pix);
    painter.setRenderHint(QPainter::Antialiasing);

    QRect rect(m_center.x() - m_radius, m_center.y() - m_radius,
               m_radius * 2, m_radius * 2);

    int pieOffset = 90*16; // 16 = 1 degrees, offset 90 degrees(start from 12 clock) // must be removed
    for (int angle = 0; angle < 360; ++angle) {
        QColor color(QColor::fromHsv(angle, 255, 255));

        QRadialGradient gradient(m_center, m_radius);
        gradient.setColorAt(0, Qt::white);
        gradient.setColorAt(1, color);

        QBrush brush(gradient);
        QPen pen(brush, 1.0);
        painter.setPen(pen);
        painter.setBrush(brush);
        painter.drawPie(rect, angle * 16 + pieOffset, 16);
    }
    m_colorWheelFrame.clear();
    m_colorWheelFrame.addEllipse(m_center, m_radius +1, m_radius +1);
    m_colorWheelFrame.setFillRule(Qt::WindingFill);
    return pix;
}

void ColorWheel::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event)

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    if (isEnabled()) {
        painter.drawPixmap(rect(), m_colorWheel);
    } else {
        // convert to greyscale with transparency // need to save and calc in resize !!!!!!!
        QImage image = m_colorWheel.toImage().convertToFormat(QImage::Format_ARGB32);
        for (int y = 0; y < image.height(); ++y) {
            QRgb *scanLine = (QRgb*)image.scanLine(y);
            for (int x = 0; x < image.width(); ++x) {
                QRgb pixel = *scanLine;
                uint ci = uint(qGray(pixel));
                *scanLine = qRgba(ci, ci, ci, qAlpha(pixel) / 3);
                ++scanLine;
            }
        }
        painter.drawImage(rect(), image);
    }

    QPen pen;
    // draw frame
    pen.setWidth(2);//1
    pen.setBrush(QColor(Qt::gray));
    painter.setPen(pen);
    painter.drawPath(m_colorWheelFrame);
    // draw picker
    pen.setWidth(2);
    pen.setBrush(m_pickerColor);
    painter.setPen(pen);
    painter.setBrush(QBrush());
    painter.drawEllipse(m_picker);
}


QColor ColorWheel::posToColor(const QPoint &pos)
{
    // The hue starts at twelve o'clock and increases counterclockwise.
    const QLineF radius(m_center, pos);
    const qreal angle = radius.angle() - 90.0;
    const qreal saturation = qMin(1.0, radius.length() / m_radius);
    return QColor::fromHsvF((angle < 0 ? angle + 360.0 : angle) / 360.0, saturation, 1.0);
}

QPoint ColorWheel::colorToPos(const QColor &color)
{
    const auto radius = QLineF::fromPolar(m_radius * color.saturationF(), 90 + color.hueF() * 360);
    return m_center + radius.p2().toPoint();
}

void ColorWheel::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && m_colorWheelFrame.contains(event->pos())) {
        m_mousePressed = true;
        m_picker.moveCenter(event->pos());
        update();

        m_currentColor = posToColor(event->pos());
        emit currentColorChanged(m_currentColor);
    }
}

void ColorWheel::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        m_mousePressed = false;
    }
}

void ColorWheel::mouseMoveEvent(QMouseEvent *event)
{
    if (m_mousePressed) {
        const QColor col = posToColor(event->pos());
        m_picker.moveCenter(colorToPos(col));
        update();
        if (col != m_currentColor) {
            m_currentColor = col;
            emit currentColorChanged(m_currentColor);
        }
    }
}

void ColorWheel::resizeEvent(QResizeEvent *event)
{
    Q_UNUSED(event)
    m_center = QPoint(width() / 2, height() / 2);
    m_radius = qMax(1.0f, std::min(width(), height()) / 2.0f - 2*m_margin);
    m_colorWheel = drawColorWheel();
    m_picker.moveCenter(colorToPos(m_currentColor));
    update();
}
