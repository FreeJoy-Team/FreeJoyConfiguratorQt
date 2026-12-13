#ifndef LEDRGB_H
#define LEDRGB_H

#include "common_defines.h"
#include <QStyledItemDelegate>
#include <array>

struct LedRGB
{
    QColor color = Qt::black;
    int button = 0;
    bool inverted = false;
    bool pressed = false;
};

using LedStrip = std::array<LedRGB, NUM_RGB_LEDS>;

class LedStripDelegate final : public QStyledItemDelegate
{
public:
    LedStripDelegate(const LedStrip &leds, QObject *parent);

    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override;

    void setPreview(int effect, int brightness, int count);
    void advanceFrame();
    void resetFlow();

private:
    const LedStrip &m_leds;
    int m_effect = -1;
    int m_count = 0;
    int m_brightness = 0;
    int m_frame = 0;
    int m_stepsPerColor = 0;
    QColor rainbowColor(int row) const;
};

#endif
