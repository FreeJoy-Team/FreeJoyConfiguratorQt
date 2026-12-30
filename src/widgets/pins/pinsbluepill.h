#ifndef PINBLUEPILL_H
#define PINBLUEPILL_H

#include <QWidget>
#include "pincombobox.h"

QT_BEGIN_NAMESPACE
class QGridLayout;
class QPainter;
QT_END_NAMESPACE

namespace Ui {
class PinsBluePill;
}

class PinsBluePill : public QWidget
{
    Q_OBJECT

public:
    //! Boards sharing the Blue Pill pin layout
    enum class Variant { BluePill, BluePillPlus };

    explicit PinsBluePill(QWidget *parent = nullptr, Variant variant = Variant::BluePill);
    ~PinsBluePill();

    void addPinComboBox (QList<PinComboBox *> pinList);

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    Ui::PinsBluePill *ui;

    const Variant m_variant;

    void paintBluePill(QPainter &p, const QRect &area);
    void paintBluePillPlus(QPainter &p, const QRect &area);
};

#endif // PINBLUEPILL_H
