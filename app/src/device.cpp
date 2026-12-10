#include "device.h"

#include <QDir>
#include <QFile>
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>

KeyboardDevice::~KeyboardDevice() { close(); }

QString KeyboardDevice::findHidraw()
{
    const QDir dir(QStringLiteral("/sys/class/hidraw"));
    for (const QString &name : dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        QFile f(dir.filePath(name + QStringLiteral("/device/uevent")));
        if (!f.open(QIODevice::ReadOnly)) continue;
        const QByteArray ev = f.readAll().toUpper();
        if (ev.contains("HID_ID=0003:0000340E:00008002") && ev.contains("/INPUT1\n"))
            return QStringLiteral("/dev/") + name;
    }
    return {};
}

bool KeyboardDevice::open()
{
    if (m_fd >= 0) return true;
    m_path = findHidraw();
    if (m_path.isEmpty()) {
        m_error = QStringLiteral("Keyboard RGB controller (340e:8002) not found");
        return false;
    }
    m_fd = ::open(m_path.toLocal8Bit().constData(), O_WRONLY | O_CLOEXEC);
    if (m_fd < 0) {
        m_error = errno == EACCES
            ? QStringLiteral("No permission for %1. Run: sudo ./install.sh --udev").arg(m_path)
            : QStringLiteral("Cannot open %1: %2").arg(m_path, QString::fromLocal8Bit(strerror(errno)));
        return false;
    }
    m_error.clear();
    return true;
}

void KeyboardDevice::close()
{
    if (m_fd >= 0) ::close(m_fd);
    m_fd = -1;
}

bool KeyboardDevice::send(uint8_t cmd, uint8_t flags, QColor color, uint8_t level)
{
    // Layout from Medion's Control Center (TxBuf):
    // [0] id 6 | [1] (group<<4)|index | [2] flags | [6] pack seq | [7..10] R G B L | [63] sum([1..62])
    uint8_t p[64] = {};
    p[0] = 0x06;
    p[1] = cmd;
    p[2] = flags;
    p[6] = 0x11;
    p[7] = uint8_t(color.red());
    p[8] = uint8_t(color.green());
    p[9] = uint8_t(color.blue());
    p[10] = level;
    unsigned sum = 0;
    for (int i = 1; i < 63; ++i) sum += p[i];
    p[63] = uint8_t(sum);

    for (int attempt = 0; attempt < 2; ++attempt) {
        if (!open()) return false;
        if (::write(m_fd, p, sizeof p) == ssize_t(sizeof p)) return true;
        m_error = QStringLiteral("Write failed: %1").arg(QString::fromLocal8Bit(strerror(errno)));
        close();   // device may have been re-enumerated (resume); retry once
    }
    return false;
}
