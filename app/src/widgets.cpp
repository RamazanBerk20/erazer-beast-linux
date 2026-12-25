#include "widgets.h"

#include "icons.h"

#include <QPainter>
#include <QStyle>

ToggleSwitch::ToggleSwitch(QWidget *parent) : QAbstractButton(parent)
{
    setCheckable(true);
    setCursor(Qt::PointingHandCursor);
}

void ToggleSwitch::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const QRectF r = QRectF(rect()).adjusted(1, 1, -1, -1);
    p.setPen(QPen(isChecked() ? kAccent : kMuted, 1.5));
    p.setBrush(isChecked() ? kAccent.darker(160) : QColor(30, 30, 34));
    p.drawRoundedRect(r, r.height() / 2, r.height() / 2);
    const double d = r.height() - 6;
    const double x = isChecked() ? r.right() - d - 3 : r.left() + 3;
    p.setPen(Qt::NoPen);
    p.setBrush(isChecked() ? kAccent : kMuted);
    p.drawEllipse(QRectF(x, r.top() + 3, d, d));
}

ModeTile::ModeTile(Fx fx, const QString &label, QWidget *parent) : QAbstractButton(parent), m_fx(fx)
{
    setText(label);
    setCheckable(true);
    setAutoExclusive(true);
    setCursor(Qt::PointingHandCursor);
    setMinimumSize(84, 78);
}

void ModeTile::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const bool on = isChecked();
    const QColor fg = !isEnabled() ? QColor(70, 70, 76) : on ? kAccent : m_hover ? kText : kMuted;
    const QRectF r = QRectF(rect()).adjusted(1, 1, -1, -1);
    p.setPen(QPen(on ? kAccent : m_hover ? QColor(110, 110, 118) : QColor(70, 70, 76), on ? 2 : 1.2));
    p.setBrush(on ? QColor(14, 30, 44) : QColor(18, 18, 22));
    p.drawRoundedRect(r, 7, 7);
    const double s = qMin(r.width(), r.height()) * 0.5;
    Icons::paintEffect(p, m_fx, QRectF(r.center().x() - s / 2, r.top() + r.height() * 0.12, s, s), fg);
    QFont f = font();
    f.setPointSizeF(f.pointSizeF() * 0.95);
    p.setFont(f);
    p.setPen(fg);
    p.drawText(QRectF(r.left(), r.top() + r.height() * 0.62, r.width(), r.height() * 0.22), Qt::AlignCenter, text());
    p.setPen(QPen(fg, 2.2, Qt::SolidLine, Qt::RoundCap));
    const double y = r.bottom() - r.height() * 0.1;
    p.drawLine(QPointF(r.center().x() - 8, y), QPointF(r.center().x() + 8, y));
}

NavButton::NavButton(int icon, const QString &label, QWidget *parent) : QAbstractButton(parent), m_icon(icon)
{
    setText(label);
    setCheckable(true);
    setAutoExclusive(true);
    setCursor(Qt::PointingHandCursor);
    setMinimumHeight(100);
}

void NavButton::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const QRectF r(rect());
    if (isChecked()) {
        QLinearGradient g(r.topLeft(), r.bottomLeft());
        g.setColorAt(0.0, QColor(20, 20, 24));
        g.setColorAt(0.65, QColor(20, 20, 24));
        g.setColorAt(1.0, kAccent.darker(130));
        p.fillRect(r, g);
    }
    const QColor fg = isChecked() ? kAccent : kMuted;
    const double s = 38;
    Icons::paintNav(p, m_icon, QRectF(r.center().x() - s / 2, r.top() + 16, s, s), fg);
    p.setPen(fg);
    p.drawText(QRectF(r.left(), r.top() + 58, r.width(), r.height() - 58), Qt::AlignHCenter | Qt::AlignTop, text());
}

RingGauge::RingGauge(QWidget *parent) : QWidget(parent)
{
    setMinimumSize(220, 120);
    m_anim.setEasingCurve(QEasingCurve::OutCubic);
    connect(&m_anim, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
        m_value = v.toDouble();
        update();
    });
}

void RingGauge::setValue(double pct, const QString &big, const QString &small)
{
    m_anim.stop();
    m_anim.setStartValue(m_value);
    m_anim.setEndValue(qBound(0.0, pct, 100.0));
    // Shorter than the 1.5 s poll; jumps straight there when desktop animations are off.
    m_anim.setDuration(style()->styleHint(QStyle::SH_Widget_Animation_Duration, nullptr, this) > 0 ? 600 : 0);
    m_anim.start();
    m_big = big;
    m_small = small;
    update();
}

void RingGauge::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const double d = qMin(height() - 8.0, 110.0);
    const QRectF ring(6, (height() - d) / 2, d, d);
    p.setPen(QPen(QColor(48, 48, 54), 9, Qt::SolidLine, Qt::FlatCap));
    p.drawEllipse(ring);
    p.setPen(QPen(kAccent, 9, Qt::SolidLine, Qt::FlatCap));
    p.drawArc(ring, 90 * 16, int(-m_value / 100.0 * 360 * 16));
    QFont f = font();
    f.setPointSizeF(f.pointSizeF() * 1.9);
    f.setBold(true);
    p.setFont(f);
    p.setPen(kAccent);
    const double tx = ring.right() + 18;
    // numbers like "9.3 / 30.7 GB" must keep their order in right-to-left languages
    const int ltr = Qt::TextForceLeftToRight;
    p.drawText(QRectF(tx, ring.top(), width() - tx, d * 0.55), Qt::AlignLeft | Qt::AlignBottom | ltr, m_big);
    f.setPointSizeF(font().pointSizeF() * 0.95);
    f.setBold(false);
    p.setFont(f);
    p.setPen(kText);
    p.drawText(QRectF(tx, ring.top() + d * 0.58, width() - tx, d * 0.4), Qt::AlignLeft | Qt::AlignTop | ltr, m_small);
}
