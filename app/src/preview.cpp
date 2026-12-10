#include "preview.h"

#include "i18n.h"

#include <QMouseEvent>
#include <QPainter>
#include <QtMath>

using KbLayout::Glyph;

namespace {
// Small deterministic hash -> [0,1)
double hash(uint32_t x)
{
    x ^= x >> 16; x *= 0x7feb352d; x ^= x >> 15; x *= 0x846ca68b; x ^= x >> 16;
    return (x & 0xffffff) / double(0x1000000);
}
double frac(double x) { return x - std::floor(x); }
QColor hueColor(double h) { return QColor::fromHsvF(frac(h), 1.0, 1.0); }
}   // namespace

KeyboardPreview::KeyboardPreview(const QString &layout, QWidget *parent)
    : QWidget(parent), m_layout(KbLayout::build(layout))
{
    m_clock.start();
    m_timer.setInterval(40);   // 25 fps is smooth enough and keeps CPU low
    m_timer.setTimerType(Qt::CoarseTimer);
    connect(&m_timer, &QTimer::timeout, this, [this] { update(); });
    QSizePolicy sp(QSizePolicy::Expanding, QSizePolicy::Preferred);
    sp.setHeightForWidth(true);
    setSizePolicy(sp);
    setMinimumSize(520, 170);
    setCursor(Qt::PointingHandCursor);
    setToolTip(I18n::tr("Click keys (or type) to try reactive modes"));
    setLayoutDirection(Qt::LeftToRight);   // keyboards are not mirrored in RTL languages
}

int KeyboardPreview::heightForWidth(int w) const
{
    return int(w * (m_layout.height + 0.6) / (m_layout.width + 0.6));
}

void KeyboardPreview::setEffect(int index) { m_effect = index; m_presses.clear(); updateTimer(); update(); }
void KeyboardPreview::setLightOn(bool on) { m_on = on; updateTimer(); update(); }
void KeyboardPreview::setColor(const QColor &c, bool custom) { m_color = c; m_custom = custom; update(); }
void KeyboardPreview::setBrightness(int pct) { m_brightness = pct; update(); }

void KeyboardPreview::updateTimer()
{
    const bool moving = m_on && kEffects[m_effect].fx != Fx::Static;
    if (moving && isVisible()) m_timer.start();
    else m_timer.stop();
}

void KeyboardPreview::press(int key)
{
    const double t = m_clock.elapsed() / 1000.0;
    m_presses.push_back({key, t, hash(uint32_t(t * 1000) + key)});
    if (m_presses.size() > 24) m_presses.remove(0, m_presses.size() - 24);
}

void KeyboardPreview::pressEvdev(int evcode)
{
    for (int i = 0; i < m_layout.keys.size(); ++i)
        if (m_layout.keys[i].evcode == evcode) {
            m_lastUser = m_clock.elapsed() / 1000.0;
            press(i);
            return;
        }
}

void KeyboardPreview::mousePressEvent(QMouseEvent *e)
{
    const double scale = (width() - 4.0) / m_layout.width;
    const double oy = (height() - m_layout.height * scale) / 2;
    const QPointF k((e->position().x() - 2) / scale, (e->position().y() - oy) / scale);
    for (int i = 0; i < m_layout.keys.size(); ++i)
        if (m_layout.keys[i].shape.contains(k)) {
            m_lastUser = m_clock.elapsed() / 1000.0;
            press(i);
            return;
        }
}

QColor KeyboardPreview::keyColor(int i, double t, double &a) const
{
    const KbLayout::Key &k = m_layout.keys[i];
    a = 1.0;
    switch (kEffects[m_effect].fx) {
    case Fx::Static:
        return m_custom ? m_color : QColor(0, 255, 60);
    case Fx::Breath: {
        const double period = 5.0;
        a = 0.5 - 0.5 * qCos(2 * M_PI * t / period);
        return m_custom ? m_color : hueColor(std::floor(t / period) * 0.27 + 0.33);
    }
    case Fx::Cycle:
        return hueColor(t / 19.5);
    case Fx::Flow:
        return hueColor(k.u * 0.9 - t / 6.0);
    case Fx::Wave: {
        const double c = frac(t / 3.5) * 1.5 - 0.25;
        a = 0.1 + 0.9 * qExp(-(k.u - c) * (k.u - c) / (2 * 0.07 * 0.07));
        return QColor(0, 255, 70);
    }
    case Fx::Starlight: {
        const double phase = hash(uint32_t(i) * 7919u);
        const double cycle = (t + phase * 9.0) / 2.6;
        const double f = frac(cycle);
        a = f < 0.3 ? qSin(M_PI * f / 0.3) : 0.0;
        return hueColor(hash(uint32_t(i) * 131u + uint32_t(std::floor(cycle))));
    }
    case Fx::Ripple: {
        a = 0;
        QColor out(0, 0, 0);
        for (const Press &p : m_presses) {
            const double dt = t - p.t;
            if (dt < 0 || dt > 1.6) continue;
            const KbLayout::Key &o = m_layout.keys[p.key];
            const double dx = (k.u - o.u) * m_layout.width, dy = (k.v - o.v) * m_layout.height;
            const double d = qSqrt(dx * dx + dy * dy);
            const double w = qMax(0.0, 1.0 - qAbs(d - dt * 9.0) / 1.1) * (1.0 - dt / 1.6);
            if (w > a) { a = w; out = hueColor(p.hue + d * 0.03); }
        }
        return out;
    }
    case Fx::Snake: {
        const int row = int(k.v * 6);
        const double head = frac(t * 0.32 + hash(uint32_t(row) * 97u)) * 1.4 - 0.1;
        const double dist = head - k.u;
        a = dist >= 0 && dist < 0.28 ? 1.0 - dist / 0.28 : 0.0;
        return m_custom ? m_color : QColor(0, 255, 70);
    }
    case Fx::Mark: {
        a = 0;
        QColor out;
        for (const Press &p : m_presses) {
            if (p.key != i) continue;
            const double dt = t - p.t;
            if (dt >= 0 && dt < 2.2) { a = 1.0 - dt / 2.2; out = hueColor(p.hue); }
        }
        return out;
    }
    case Fx::Radar: {   // a rainbow sweeping around the keyboard's centre
        const double dx = (k.u - 0.5) * m_layout.width, dy = (k.v - 0.5) * m_layout.height;
        return hueColor(qAtan2(dy, dx) / (2 * M_PI) - t / 4.0);
    }
    }
    return {};
}

void KeyboardPreview::paintGlyph(QPainter &p, Glyph g, const QRectF &r, const QColor &c) const
{
    const double s = qMin(r.height(), r.width()) * 0.32;
    const QPointF m = r.center();
    p.save();
    p.setPen(QPen(c, qMax(1.2, s * 0.16), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);
    auto arrow = [&](QPointF from, QPointF to) {   // line with an arrow head at `to`
        p.drawLine(from, to);
        const QLineF l(to, from);
        QLineF h1 = l, h2 = l;
        h1.setLength(s * 0.55); h2.setLength(s * 0.55);
        h1.setAngle(l.angle() + 40); h2.setAngle(l.angle() - 40);
        p.drawLine(h1); p.drawLine(h2);
    };
    switch (g) {
    case Glyph::Backspace: {   // ⌫ : a key outline pointing left with an × inside
        QPolygonF poly;
        const double w = s * 2.2, h = s * 1.3;
        poly << QPointF(m.x() - w / 2, m.y()) << QPointF(m.x() - w / 2 + h / 2, m.y() - h / 2)
             << QPointF(m.x() + w / 2, m.y() - h / 2) << QPointF(m.x() + w / 2, m.y() + h / 2)
             << QPointF(m.x() - w / 2 + h / 2, m.y() + h / 2);
        p.drawPolygon(poly);
        const QPointF x(m.x() + w * 0.12, m.y());
        const double d = h * 0.22;
        p.drawLine(x + QPointF(-d, -d), x + QPointF(d, d));
        p.drawLine(x + QPointF(-d, d), x + QPointF(d, -d));
        break;
    }
    case Glyph::Enter: {   // ↵
        const QPointF top(m.x() + s, m.y() - s * 0.8), corner(m.x() + s, m.y() + s * 0.3);
        p.drawLine(top, corner);
        arrow(corner, QPointF(m.x() - s * 1.1, corner.y()));
        break;
    }
    case Glyph::Shift: {   // ⇧ outline
        QPolygonF poly;
        poly << QPointF(m.x(), m.y() - s) << QPointF(m.x() + s, m.y()) << QPointF(m.x() + s * 0.45, m.y())
             << QPointF(m.x() + s * 0.45, m.y() + s * 0.9) << QPointF(m.x() - s * 0.45, m.y() + s * 0.9)
             << QPointF(m.x() - s * 0.45, m.y()) << QPointF(m.x() - s, m.y());
        p.drawPolygon(poly);
        break;
    }
    case Glyph::Tab:   // ⇥ over ⇤
        arrow(QPointF(m.x() - s, m.y() - s * 0.4), QPointF(m.x() + s, m.y() - s * 0.4));
        p.drawLine(QPointF(m.x() + s * 1.1, m.y() - s * 0.8), QPointF(m.x() + s * 1.1, m.y()));
        arrow(QPointF(m.x() + s, m.y() + s * 0.5), QPointF(m.x() - s, m.y() + s * 0.5));
        p.drawLine(QPointF(m.x() - s * 1.1, m.y() + s * 0.1), QPointF(m.x() - s * 1.1, m.y() + s * 0.9));
        break;
    case Glyph::Caps: {   // ⇪
        QPolygonF poly;
        poly << QPointF(m.x(), m.y() - s) << QPointF(m.x() + s * 0.9, m.y() - s * 0.1)
             << QPointF(m.x() + s * 0.4, m.y() - s * 0.1) << QPointF(m.x() + s * 0.4, m.y() + s * 0.45)
             << QPointF(m.x() - s * 0.4, m.y() + s * 0.45) << QPointF(m.x() - s * 0.4, m.y() - s * 0.1)
             << QPointF(m.x() - s * 0.9, m.y() - s * 0.1);
        p.drawPolygon(poly);
        p.drawLine(QPointF(m.x() - s * 0.4, m.y() + s * 0.85), QPointF(m.x() + s * 0.4, m.y() + s * 0.85));
        break;
    }
    case Glyph::Up: arrow(QPointF(m.x(), m.y() + s), QPointF(m.x(), m.y() - s)); break;
    case Glyph::Down: arrow(QPointF(m.x(), m.y() - s), QPointF(m.x(), m.y() + s)); break;
    case Glyph::Left: arrow(QPointF(m.x() + s, m.y()), QPointF(m.x() - s, m.y())); break;
    case Glyph::Right: arrow(QPointF(m.x() - s, m.y()), QPointF(m.x() + s, m.y())); break;
    case Glyph::None: break;
    }
    p.restore();
}

void KeyboardPreview::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const double t = m_clock.elapsed() / 1000.0;
    const Fx fx = kEffects[m_effect].fx;

    // Reactive modes: fake presses when the user isn't clicking or typing.
    if (m_on && (fx == Fx::Ripple || fx == Fx::Mark) && t - m_lastUser > 3.0 && t - m_lastAuto > 0.75) {
        m_lastAuto = t;
        press(int(hash(uint32_t(t * 977)) * m_layout.keys.size()));
    }

    const double scale = (width() - 4.0) / m_layout.width;
    const double oy = (height() - m_layout.height * scale) / 2;
    p.translate(2, oy);
    p.fillRect(QRectF(-2, -0.3 * scale, m_layout.width * scale + 4, (m_layout.height + 0.6) * scale), QColor(12, 12, 14));

    QFont f = font();
    f.setPixelSize(qMax(7, int(scale * 0.27)));
    p.setFont(f);
    const double br = m_brightness / 100.0;
    QTransform toPx = QTransform::fromScale(scale, scale);
    for (int i = 0; i < m_layout.keys.size(); ++i) {
        const KbLayout::Key &k = m_layout.keys[i];
        const QPainterPath shape = toPx.map(k.shape);
        const QRectF r = toPx.mapRect(k.box);
        double a = 0;
        const QColor c = m_on ? keyColor(i, t, a) : QColor();
        a *= br;
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(28, 28, 32));
        p.drawPath(shape);
        const bool lit = a > 0.01 && c.isValid();
        if (lit) {
            QColor glow = c;
            glow.setAlphaF(qMin(1.0, a) * 0.45);
            p.setBrush(glow);
            p.drawPath(shape);
            QColor edge = c;
            edge.setAlphaF(qMin(1.0, a) * 0.9);
            p.setPen(QPen(edge, qMax(1.0, scale * 0.04)));
            p.setBrush(Qt::NoBrush);
            p.drawPath(shape);
        }
        QColor lc = QColor(85, 85, 92);
        if (lit && a > 0.05) {
            lc = c.lighter(100 + int(60 * a));
            lc.setAlphaF(0.35 + 0.65 * qMin(1.0, a));
        }
        // ISO Enter: put the legend in the upper, wider part of the L-shape
        const QRectF legendRect = k.box.height() > 1.2 && k.evcode == 28
                                      ? QRectF(r.left(), r.top(), r.width(), r.height() / 2)
                                      : r;
        if (k.glyph != Glyph::None) {
            paintGlyph(p, k.glyph, legendRect, lc);
        } else if (!k.label.isEmpty()) {
            p.setPen(lc);
            p.drawText(legendRect, Qt::AlignCenter, k.label);
        }
    }
}
