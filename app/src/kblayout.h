#pragma once
#include <QPainterPath>
#include <QString>
#include <QVector>

// Physical key layout of the Beast 18 X1 keyboard plus localized legends.
namespace KbLayout {

enum class Glyph { None, Backspace, Enter, Shift, Tab, Caps, Up, Down, Left, Right };

struct Key {
    QPainterPath shape;   // in key units
    QRectF box;           // bounding box of shape
    int evcode = -1;      // Linux evdev key code, -1 = none (Fn)
    QString label;
    Glyph glyph = Glyph::None;
    double u = 0, v = 0;  // normalized centre
};

struct Layout {
    QVector<Key> keys;
    double width = 0, height = 0;   // in key units
    QString name;                   // xkb layout used for legends, e.g. "tr"
};

// layout: xkb layout name ("us", "tr", "de"...), empty = detect from the system.
Layout build(const QString &layout = {});
QString detectSystemLayout();
// Layouts offered in the settings, with display names.
QVector<QPair<QString, QString>> choices();

}   // namespace KbLayout
