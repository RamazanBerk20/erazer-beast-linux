#pragma once
#include "effects.h"

#include <QColor>
#include <QIcon>

class QPainter;
class QRectF;

namespace Icons {
QIcon appIcon();
// Line-art glyph for an effect, drawn into rect.
void paintEffect(QPainter &p, Fx fx, const QRectF &rect, const QColor &color);
void paintNav(QPainter &p, int which, const QRectF &rect, const QColor &color);   // 0 overview, 1 light, 2 settings
}
