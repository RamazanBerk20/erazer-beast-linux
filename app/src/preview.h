#pragma once
#include "effects.h"
#include "kblayout.h"

#include <QElapsedTimer>
#include <QTimer>
#include <QVector>
#include <QWidget>

// Painted 18" keyboard (legends follow the keyboard layout) that simulates each
// lighting effect. Animates at 25 fps only while visible and only for moving effects.
class KeyboardPreview : public QWidget {
    Q_OBJECT
public:
    explicit KeyboardPreview(const QString &layout, QWidget *parent = nullptr);
    void setEffect(int index);
    void setLightOn(bool on);
    void setColor(const QColor &c, bool custom);
    void setBrightness(int pct);
    void pressEvdev(int evcode);   // simulate a physical key press
    QString layoutName() const { return m_layout.name; }
    QSize sizeHint() const override { return {760, 250}; }
    bool hasHeightForWidth() const override { return true; }
    int heightForWidth(int w) const override;

protected:
    void paintEvent(QPaintEvent *) override;
    void showEvent(QShowEvent *) override { updateTimer(); }
    void hideEvent(QHideEvent *) override { m_timer.stop(); }
    void mousePressEvent(QMouseEvent *) override;

private:
    struct Press {
        int key;
        double t;
        double hue;
    };
    void updateTimer();
    void press(int key);
    QColor keyColor(int i, double t, double &intensity) const;
    void paintGlyph(QPainter &p, KbLayout::Glyph g, const QRectF &r, const QColor &c) const;

    KbLayout::Layout m_layout;
    QVector<Press> m_presses;
    QTimer m_timer;
    QElapsedTimer m_clock;
    double m_lastAuto = 0, m_lastUser = -10;
    int m_effect = 0;
    bool m_on = true;
    QColor m_color{30, 167, 255};
    bool m_custom = true;
    int m_brightness = 100;
};
