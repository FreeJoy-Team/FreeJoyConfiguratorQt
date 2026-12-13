#include "centered_cbox.h"

#include <QStylePainter>

CenteredCBox::CenteredCBox(QWidget *parent)
    : QComboBox(parent)
{
}

void CenteredCBox::paintEvent(QPaintEvent *)
{
    QStylePainter painter(this);
    QStyleOptionComboBox option;
    initStyleOption(&option);
    painter.drawComplexControl(QStyle::CC_ComboBox, option);

    // Keep the number visible in narrow fields such as Timer 1 and Shift 2.
    const QRect field = style()->subControlRect(QStyle::CC_ComboBox, &option,
                                                QStyle::SC_ComboBoxEditField, this);
    const auto text = fontMetrics().elidedText(option.currentText, Qt::ElideMiddle, field.width());
    painter.setPen(option.palette.color(QPalette::ButtonText));
    painter.drawText(field, Qt::AlignCenter | Qt::TextSingleLine, text);
}
