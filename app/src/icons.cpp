#include "icons.h"

#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QtMath>

namespace Icons {

QIcon appIcon()
{
    // Built from embedded PNGs (no theme name): the tray then sends the image itself instead
    // of a name that plasmashell may not resolve until it restarts.
    static const QIcon embedded = [] {
        QIcon i;
        for (int s : {16, 22, 24, 32, 48, 64, 128}) i.addFile(QStringLiteral(":/icons/%1.png").arg(s), QSize(s, s));
        return i;
    }();
    if (!embedded.availableSizes().isEmpty()) return embedded;
    QIcon icon;
    // Fallback: a small keyboard glyph in the accent color.
    QPixmap pm(64, 64);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(20, 20, 24));
    p.drawRoundedRect(QRectF(2, 12, 60, 40), 8, 8);
    p.setBrush(QColor(30, 167, 255));
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 6; ++c) p.drawRoundedRect(QRectF(8 + c * 8.4, 18 + r * 8.5, 6, 6), 1.5, 1.5);
    p.drawRoundedRect(QRectF(16, 43, 32, 5), 2, 2);
    p.end();
    icon.addPixmap(pm);
    return icon;
}

void paintEffect(QPainter &p, Fx fx, const QRectF &r, const QColor &col)
{
    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    QPen pen(col, qMax(1.5, r.width() / 22.0), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);
    const QPointF c = r.center();
    const double w = r.width(), h = r.height(), u = qMin(w, h);

    switch (fx) {
    case Fx::Static: {
        p.drawEllipse(c, u * 0.17, u * 0.17);
        for (int i = 0; i < 8; ++i) {
            const double a = i * M_PI / 4;
            p.drawLine(c + QPointF(qCos(a), qSin(a)) * u * 0.27, c + QPointF(qCos(a), qSin(a)) * u * 0.4);
        }
        break;
    }
    case Fx::Breath:
        for (int i = 1; i <= 3; ++i) {
            QColor cc = col;
            cc.setAlphaF(1.0 - (i - 1) * 0.3);
            p.setPen(QPen(cc, pen.widthF()));
            p.drawEllipse(c, u * 0.12 * i, u * 0.12 * i);
        }
        break;
    case Fx::Cycle: {
        const QRectF a(c.x() - u * 0.32, c.y() - u * 0.32, u * 0.64, u * 0.64);
        p.drawArc(a, 30 * 16, 280 * 16);
        const QPointF tip = c + QPointF(qCos(qDegreesToRadians(-30.0)), qSin(qDegreesToRadians(-30.0))) * u * 0.32;
        p.drawLine(tip, tip + QPointF(-u * 0.13, -u * 0.02));
        p.drawLine(tip, tip + QPointF(u * 0.01, -u * 0.13));
        break;
    }
    case Fx::Flow: {   // rainbow arcs
        for (int i = 0; i < 3; ++i) {
            const double rr = u * (0.38 - i * 0.1);
            p.drawArc(QRectF(c.x() - rr, c.y() - rr * 0.6, rr * 2, rr * 2), 0, 180 * 16);
        }
        break;
    }
    case Fx::Wave: {
        QPainterPath path;
        for (int k = 0; k < 2; ++k) {
            const double y0 = c.y() - u * 0.08 + k * u * 0.2;
            path.moveTo(r.left() + w * 0.12, y0);
            for (int i = 1; i <= 24; ++i) {
                const double x = r.left() + w * 0.12 + w * 0.76 * i / 24.0;
                path.lineTo(x, y0 - qSin(i / 24.0 * 2 * M_PI) * u * 0.09);
            }
        }
        p.drawPath(path);
        break;
    }
    case Fx::Starlight: {
        const QPointF pts[] = {{-0.2, -0.18}, {0.2, -0.05}, {-0.05, 0.22}};
        const double sz[] = {0.13, 0.1, 0.08};
        for (int i = 0; i < 3; ++i) {
            const QPointF q = c + pts[i] * u;
            p.drawLine(q - QPointF(0, sz[i] * u), q + QPointF(0, sz[i] * u));
            p.drawLine(q - QPointF(sz[i] * u, 0), q + QPointF(sz[i] * u, 0));
        }
        break;
    }
    case Fx::Ripple: {
        const QPointF o = c + QPointF(0, u * 0.18);
        p.drawEllipse(o, u * 0.04, u * 0.04);
        for (int i = 1; i <= 3; ++i) {
            const double rr = u * 0.12 * i;
            p.drawArc(QRectF(o.x() - rr, o.y() - rr, rr * 2, rr * 2), 25 * 16, 130 * 16);
        }
        break;
    }
    case Fx::Snake: {
        QPainterPath path(QPointF(r.left() + w * 0.15, c.y() + u * 0.2));
        path.lineTo(c.x() - u * 0.1, c.y() + u * 0.2);
        path.lineTo(c.x() - u * 0.1, c.y() - u * 0.05);
        path.lineTo(c.x() + u * 0.15, c.y() - u * 0.05);
        path.lineTo(c.x() + u * 0.15, c.y() - u * 0.25);
        p.drawPath(path);
        p.setBrush(col);
        p.drawEllipse(QPointF(c.x() + u * 0.15, c.y() - u * 0.27), u * 0.05, u * 0.05);
        break;
    }
    case Fx::Mark: {
        const QRectF key(c.x() - u * 0.17, c.y() - u * 0.12, u * 0.34, u * 0.3);
        p.drawRoundedRect(key, u * 0.05, u * 0.05);
        for (int i = 0; i < 3; ++i) {
            const double a = qDegreesToRadians(-150.0 + i * 60);
            p.drawLine(c + QPointF(qCos(a), qSin(a)) * u * 0.3, c + QPointF(qCos(a), qSin(a)) * u * 0.42);
        }
        break;
    }
    case Fx::Radar: {
        const QPointF o = c + QPointF(-u * 0.25, u * 0.25);
        for (int i = 1; i <= 3; ++i) {
            const double rr = u * 0.17 * i;
            p.drawArc(QRectF(o.x() - rr, o.y() - rr, rr * 2, rr * 2), 0, 90 * 16);
        }
        p.drawLine(o, o + QPointF(u * 0.38, -u * 0.38));
        break;
    }
    }
    p.restore();
}

void paintNav(QPainter &p, int which, const QRectF &r, const QColor &col)
{
    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(col, 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);
    const QPointF c = r.center();
    const double u = qMin(r.width(), r.height());
    if (which == 0) {   // chip with gauge
        p.drawRoundedRect(QRectF(c.x() - u * 0.32, c.y() - u * 0.32, u * 0.64, u * 0.64), 4, 4);
        for (int i = 0; i < 4; ++i) {
            const double o = -u * 0.21 + i * u * 0.14;
            p.drawLine(QPointF(c.x() + o, c.y() - u * 0.32), QPointF(c.x() + o, c.y() - u * 0.44));
            p.drawLine(QPointF(c.x() + o, c.y() + u * 0.32), QPointF(c.x() + o, c.y() + u * 0.44));
            p.drawLine(QPointF(c.x() - u * 0.32, c.y() + o), QPointF(c.x() - u * 0.44, c.y() + o));
            p.drawLine(QPointF(c.x() + u * 0.32, c.y() + o), QPointF(c.x() + u * 0.44, c.y() + o));
        }
        p.drawArc(QRectF(c.x() - u * 0.17, c.y() - u * 0.17, u * 0.34, u * 0.34), -30 * 16, 240 * 16);
        p.drawLine(c, c + QPointF(u * 0.1, -u * 0.08));
    } else if (which == 1) {   // laptop with glow
        p.drawRoundedRect(QRectF(c.x() - u * 0.32, c.y() - u * 0.12, u * 0.64, u * 0.36), 3, 3);
        p.drawLine(QPointF(c.x() - u * 0.44, c.y() + u * 0.32), QPointF(c.x() + u * 0.44, c.y() + u * 0.32));
        for (int i = 0; i < 5; ++i) {
            const double a = qDegreesToRadians(-160.0 + i * 35);
            const QPointF o = c + QPointF(0, u * 0.02);
            p.drawLine(o + QPointF(qCos(a), qSin(a)) * u * 0.2, o + QPointF(qCos(a), qSin(a)) * u * 0.3);
        }
    } else {   // gear
        p.drawEllipse(c, u * 0.13, u * 0.13);
        for (int i = 0; i < 8; ++i) {
            const double a = i * M_PI / 4;
            p.drawLine(c + QPointF(qCos(a), qSin(a)) * u * 0.26, c + QPointF(qCos(a), qSin(a)) * u * 0.38);
        }
        p.drawEllipse(c, u * 0.26, u * 0.26);
    }
    p.restore();
}

}   // namespace Icons
