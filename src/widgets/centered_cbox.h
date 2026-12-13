#ifndef CENTEREDCBOX_H
#define CENTEREDCBOX_H

#include <QComboBox>

class CenteredCBox : public QComboBox
{
    //Q_OBJECT
public:
    explicit CenteredCBox(QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;
};

#endif // CENTEREDCBOX_H
