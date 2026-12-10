#pragma once
#include <QImage>
#include <QWidget>

// Hue ring around a saturation/value square (like the official Control Center).
class ColorWheel : public QWidget {
    Q_OBJECT
public:
    explicit ColorWheel(QWidget *parent = nullptr);
    QColor color() const { return QColor::fromHsvF(m_h, m_s, m_v); }
    void setColor(const QColor &c);
    QSize sizeHint() const override { return {200, 200}; }
    bool hasHeightForWidth() const override { return true; }
    int heightForWidth(int w) const override { return w; }

Q_SIGNALS:
    void colorChanged(const QColor &c);   // while dragging and on release

protected:
    void paintEvent(QPaintEvent *) override;
    void resizeEvent(QResizeEvent *) override;
    void mousePressEvent(QMouseEvent *) override;
    void mouseMoveEvent(QMouseEvent *) override;
    void mouseReleaseEvent(QMouseEvent *) override { m_drag = None; }
    void changeEvent(QEvent *) override;

private:
    enum Drag { None, Ring, Square };
    void handle(const QPointF &pos);
    QRectF squareRect() const;
    void rebuildRing();
    void rebuildSquare();
    double m_h = 0.55, m_s = 0.9, m_v = 1.0;
    Drag m_drag = None;
    QImage m_ring, m_square;
    double m_outer = 0, m_inner = 0;
};
