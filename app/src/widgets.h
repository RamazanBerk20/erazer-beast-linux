#pragma once
#include "effects.h"

#include <QAbstractButton>
#include <QVariantAnimation>
#include <QWidget>

inline const QColor kAccent(30, 167, 255);
inline const QColor kText(220, 220, 224);
inline const QColor kMuted(130, 130, 138);

// iOS-style on/off switch.
class ToggleSwitch : public QAbstractButton {
    Q_OBJECT
public:
    explicit ToggleSwitch(QWidget *parent = nullptr);
    QSize sizeHint() const override { return {46, 24}; }

protected:
    void paintEvent(QPaintEvent *) override;
};

// Square mode tile: glyph + label + accent underline when selected.
class ModeTile : public QAbstractButton {
    Q_OBJECT
public:
    ModeTile(Fx fx, const QString &label, QWidget *parent = nullptr);
    QSize sizeHint() const override { return {96, 86}; }

protected:
    void paintEvent(QPaintEvent *) override;
    void enterEvent(QEnterEvent *) override { m_hover = true; update(); }
    void leaveEvent(QEvent *) override { m_hover = false; update(); }

private:
    Fx m_fx;
    bool m_hover = false;
};

// Left sidebar navigation button.
class NavButton : public QAbstractButton {
    Q_OBJECT
public:
    NavButton(int icon, const QString &label, QWidget *parent = nullptr);
    QSize sizeHint() const override { return {150, 112}; }

protected:
    void paintEvent(QPaintEvent *) override;

private:
    int m_icon;
};

// Circular usage gauge.
class RingGauge : public QWidget {
    Q_OBJECT
public:
    explicit RingGauge(QWidget *parent = nullptr);
    void setValue(double pct, const QString &big, const QString &small = {});
    QSize sizeHint() const override { return {260, 130}; }

protected:
    void paintEvent(QPaintEvent *) override;

private:
    double m_value = 0;   // drawn value, follows the animation
    QVariantAnimation m_anim;
    QString m_big, m_small;
};
