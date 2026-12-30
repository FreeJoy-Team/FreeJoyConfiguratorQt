#include "pinsbluepill.h"
#include "ui_pinsbluepill.h"
#include <QComboBox>

PinsBluePill::PinsBluePill(QWidget *parent, Variant variant) :
    QWidget(parent),
    ui(new Ui::PinsBluePill),
    m_variant(variant)
{
    ui->setupUi(this);

    ui->gridLayout->setHorizontalSpacing(8);

    if (m_variant == Variant::BluePillPlus) {
        ui->boardArea->setAccessibleName("WeAct BluePill Plus STM32F103CBT6");
        // the top right pin is 5V on this board, but GND on the Blue Pill
        ui->text_GND_4->setText("5V");
        ui->text_GND_4->setProperty("pinRole", ui->text_5V_2->property("pinRole"));
        ui->label_GND_3->setText("5V");
    }
}

void PinsBluePill::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    // proportions of the boards drawn in bluepillboard.cpp
    const int boardWidth = m_variant == Variant::BluePillPlus ? height() * 51 / 125 : height() * 7 / 20;
    ui->boardArea->setMaximumWidth(qMax(ui->boardArea->minimumWidth(), boardWidth));
}

PinsBluePill::~PinsBluePill()
{
    delete ui;
}

void PinsBluePill::addPinComboBox(QList<PinComboBox *> pinList)
{
    QElapsedTimer timer;
    timer.start();
    int tmp = 0;
    int labelColumn;
    int pinsColumn;
    // left layout
    labelColumn = 1;
    pinsColumn = 0;
    QComboBox *prevCBox = nullptr;
    for (int i = 0; i < ui->layoutG_pinsLeft->rowCount(); ++i) {
        // continue if no label or pin row not empty
        if (!ui->layoutG_pinsLeft->itemAtPosition(i, labelColumn) || ui->layoutG_pinsLeft->itemAtPosition(i, pinsColumn)) {
            continue;
        }
        // search label in column 1
        QLabel *label = qobject_cast<QLabel *>(ui->layoutG_pinsLeft->itemAtPosition(i, labelColumn)->widget());
        if (label) {
            // add widget to column 0
            for (int k = 0; k < pinList.size(); ++k) {
                if (pinList[k]->objectName() == label->text()) {// clone pinList and remove item if addWidget?
                    ui->layoutG_pinsLeft->addWidget(pinList[k], i, pinsColumn);
                    tmp++;
                    // tab order
                    QComboBox *child = pinList[k]->findChild<QComboBox*>();
                    if (!prevCBox) {
                        child->setTabOrder(this, child);
                        prevCBox = child;
                    } else {
                        child->setTabOrder(prevCBox, child);
                        prevCBox = child;
                    }
                    break;
                }
            }
        }
    }
    // right layout
    labelColumn = 0;
    pinsColumn = 1;
    for (int i = 0; i < ui->layoutG_pinsRight->rowCount(); ++i) {
        // continue if no label or pin row not empty
        if (!ui->layoutG_pinsRight->itemAtPosition(i, labelColumn) || ui->layoutG_pinsRight->itemAtPosition(i, pinsColumn)) {
            continue;
        }
        // search label in column 0
        QLabel *label = qobject_cast<QLabel *>(ui->layoutG_pinsRight->itemAtPosition(i, labelColumn)->widget());
        if (label) {
            // add widget to column 1
            for (int k = 0; k < pinList.size(); ++k) {
                if (pinList[k]->objectName() == label->text()) {// clone pinList and remove item if addWidget?
                    ui->layoutG_pinsRight->addWidget(pinList[k], i, pinsColumn);
                    tmp++;
                    // tab order
                    QComboBox *child = pinList[k]->findChild<QComboBox*>();
                    if (!prevCBox) {
                        child->setTabOrder(this, child);
                        prevCBox = child;
                    } else {
                        child->setTabOrder(prevCBox, child);
                        prevCBox = child;
                    }
                    break;
                }
            }
        }
    }
    Q_ASSERT(tmp == PINS_COUNT);
}
