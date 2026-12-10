#pragma once
#include <QColor>
#include <QString>
#include <cstdint>

// Writes 64-byte reports to the RGB interface (USB interface 1) of the
// BYD N16 keyboard controller (340e:8002) through its hidraw node.
class KeyboardDevice {
public:
    ~KeyboardDevice();
    bool send(uint8_t cmd, uint8_t flags = 0, QColor color = {}, uint8_t level = 0);
    QString path() const { return m_path; }
    QString error() const { return m_error; }
    bool ok() const { return m_error.isEmpty(); }

private:
    bool open();
    void close();
    static QString findHidraw();
    int m_fd = -1;
    QString m_path;
    QString m_error;
};
