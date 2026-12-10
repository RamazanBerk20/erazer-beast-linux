#include "colorwheel.h"

#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QtMath>

ColorWheel::ColorWheel(QWidget *parent) : QWidget(parent)
{
    setMinimumSize(150, 150);
    setCursor(Qt::CrossCursor);
    QSizePolicy sp(QSizePolicy::Preferred, QSizePolicy::Preferred);
    sp.setHeightForWidth(true);
    setSizePolicy(sp);
}

void ColorWheel::setColor(const QColor &c)
{
    float h, s, v;
    c.getHsvF(&h, &s, &v);
    if (h >= 0) m_h = h;
    m_s = s;
    m_v = v;
    rebuildSquare();
    update();
}

QRectF ColorWheel::squareRect() const
{
    const double side = m_inner * 1.32;
    const QPointF c = QRectF(rect()).center();
    return {c.x() - side / 2, c.y() - side / 2, side, side};
}

void ColorWheel::resizeEvent(QResizeEvent *)
{
    rebuildRing();
    rebuildSquare();
}

void ColorWheel::changeEvent(QEvent *e)
{
    if (e->type() == QEvent::EnabledChange) update();
    QWidget::changeEvent(e);
}

void ColorWheel::rebuildRing()
{
    const int s = qMin(width(), height());
    m_outer = s / 2.0 - 2;
    m_inner = m_outer * 0.82;
    const qreal dpr = devicePixelRatioF();
    m_ring = QImage(QSize(s, s) * dpr, QImage::Format_ARGB32_Premultiplied);
    m_ring.setDevicePixelRatio(dpr);
    m_ring.fill(Qt::transparent);
    QPainter p(&m_ring);
    p.setRenderHint(QPainter::Antialiasing);
    QConicalGradient g(QPointF(s / 2.0, s / 2.0), 0);
    for (int i = 0; i <= 12; ++i) g.setColorAt(i / 12.0, QColor::fromHsvF(fmod(i / 12.0, 1.0), 1, 1));   // counter-clockwise, like handle()
    QPainterPath path;
    path.addEllipse(QPointF(s / 2.0, s / 2.0), m_outer, m_outer);
    path.addEllipse(QPointF(s / 2.0, s / 2.0), m_inner, m_inner);
    p.fillPath(path, g);
}

void ColorWheel::rebuildSquare()
{
    const int n = 64;   // small, smoothly scaled up: cheap to regenerate on every hue change
    m_square = QImage(n, n, QImage::Format_RGB32);
    for (int y = 0; y < n; ++y) {
        auto *line = reinterpret_cast<QRgb *>(m_square.scanLine(y));
        for (int x = 0; x < n; ++x)
            line[x] = QColor::fromHsvF(m_h, x / double(n - 1), 1.0 - y / double(n - 1)).rgb();
    }
}

void ColorWheel::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    if (!isEnabled()) p.setOpacity(0.25);
    const QPointF c = QRectF(rect()).center();
    const int s = qMin(width(), height());
    p.drawImage(QPointF(c.x() - s / 2.0, c.y() - s / 2.0), m_ring);
    const QRectF sq = squareRect();
    p.drawImage(sq, m_square);

    // markers
    p.setBrush(Qt::NoBrush);
    const double a = m_h * 2 * M_PI;
    const QPointF hp = c + QPointF(qCos(a), -qSin(a)) * (m_inner + m_outer) / 2;
    p.setPen(QPen(Qt::white, 2.2));
    p.drawEllipse(hp, (m_outer - m_inner) / 2 + 1, (m_outer - m_inner) / 2 + 1);
    const QPointF sp(sq.left() + m_s * sq.width(), sq.top() + (1 - m_v) * sq.height());
    p.setPen(QPen(m_v > 0.5 ? Qt::black : Qt::white, 2));
    p.drawEllipse(sp, 6, 6);
}

void ColorWheel::mousePressEvent(QMouseEvent *e)
{
    const QPointF c = QRectF(rect()).center();
    const double d = QLineF(c, e->position()).length();
    if (squareRect().adjusted(-6, -6, 6, 6).contains(e->position())) m_drag = Square;
    else if (d >= m_inner - 6 && d <= m_outer + 6) m_drag = Ring;
    else m_drag = None;
    handle(e->position());
}

void ColorWheel::mouseMoveEvent(QMouseEvent *e)
{
    if (m_drag != None) handle(e->position());
}

void ColorWheel::handle(const QPointF &pos)
{
    if (m_drag == Ring) {
        const QPointF c = QRectF(rect()).center();
        double a = qAtan2(-(pos.y() - c.y()), pos.x() - c.x());
        if (a < 0) a += 2 * M_PI;
        m_h = a / (2 * M_PI);
        rebuildSquare();
    } else if (m_drag == Square) {
        const QRectF sq = squareRect();
        m_s = qBound(0.0, (pos.x() - sq.left()) / sq.width(), 1.0);
        m_v = qBound(0.0, 1.0 - (pos.y() - sq.top()) / sq.height(), 1.0);
    } else {
        return;
    }
    update();
    Q_EMIT colorChanged(color());
}
