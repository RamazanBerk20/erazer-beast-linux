#include "sysstats.h"

#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <dlfcn.h>

static QByteArray readFile(const QString &path)
{
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

SysStats::SysStats()
{
    // CPU name
    for (const QByteArray &line : readFile(QStringLiteral("/proc/cpuinfo")).split('\n'))
        if (line.startsWith("model name")) {
            m_cpuName = QString::fromUtf8(line.mid(line.indexOf(':') + 1)).trimmed();
            m_cpuName.remove(QStringLiteral("(R)")).remove(QStringLiteral("(TM)"));
            m_cpuName = m_cpuName.simplified();
            break;
        }

    // CPU package temperature (coretemp temp1)
    const QDir hw(QStringLiteral("/sys/class/hwmon"));
    for (const QString &h : hw.entryList(QDir::Dirs | QDir::NoDotAndDotDot))
        if (readFile(hw.filePath(h + QStringLiteral("/name"))).trimmed() == "coretemp")
            m_cpuTempPath = hw.filePath(h + QStringLiteral("/temp1_input"));

    // NVIDIA GPU: runtime-PM state + model name (neither wakes the GPU)
    const QDir drv(QStringLiteral("/sys/bus/pci/drivers/nvidia"));
    for (const QString &dev : drv.entryList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::System)) {
        if (!dev.contains(':')) continue;
        m_gpuPmPath = drv.filePath(dev + QStringLiteral("/power/runtime_status"));
        const QByteArray info = readFile(QStringLiteral("/proc/driver/nvidia/gpus/%1/information").arg(dev));
        for (const QByteArray &line : info.split('\n'))
            if (line.startsWith("Model:")) m_gpuName = QString::fromUtf8(line.mid(6)).trimmed();
        break;
    }
    m_gpuName.remove(QStringLiteral("NVIDIA ")).remove(QStringLiteral(" Laptop GPU"));

    // Performance / fan mode exposed through Intel DPTF
    const QDir plat(QStringLiteral("/sys/devices/platform"));
    for (const QString &d : plat.entryList({QStringLiteral("INTC*")}, QDir::Dirs))
        if (QFile::exists(plat.filePath(d + QStringLiteral("/odvp0"))))
            m_odvpPath = plat.filePath(d + QStringLiteral("/odvp0"));
}

SysStats::~SysStats()
{
    if (m_nvml) dlclose(m_nvml);
}

bool SysStats::nvmlRead(Stats &s)
{
    using InitFn = int (*)();
    using HandleFn = int (*)(unsigned, void **);
    struct Util { unsigned gpu, memory; };
    using UtilFn = int (*)(void *, Util *);
    using TempFn = int (*)(void *, int, unsigned *);
    struct Mem { unsigned long long total, free, used; };
    using MemFn = int (*)(void *, Mem *);

    if (!m_nvml) m_nvml = dlopen("libnvidia-ml.so.1", RTLD_LAZY | RTLD_LOCAL);
    if (!m_nvml) return false;
    auto init = reinterpret_cast<InitFn>(dlsym(m_nvml, "nvmlInit_v2"));
    auto shutdown = reinterpret_cast<InitFn>(dlsym(m_nvml, "nvmlShutdown"));
    auto handle = reinterpret_cast<HandleFn>(dlsym(m_nvml, "nvmlDeviceGetHandleByIndex_v2"));
    auto getUtil = reinterpret_cast<UtilFn>(dlsym(m_nvml, "nvmlDeviceGetUtilizationRates"));
    auto getTemp = reinterpret_cast<TempFn>(dlsym(m_nvml, "nvmlDeviceGetTemperature"));
    auto getMem = reinterpret_cast<MemFn>(dlsym(m_nvml, "nvmlDeviceGetMemoryInfo"));
    if (!init || !shutdown || !handle || !getUtil || !getTemp || init() != 0) return false;
    void *dev = nullptr;
    Util u{};
    unsigned t = 0;
    bool ok = handle(0, &dev) == 0 && getUtil(dev, &u) == 0;
    if (ok) {
        s.gpuUtil = int(u.gpu);
        if (getTemp(dev, 0, &t) == 0) s.gpuTemp = int(t);
        Mem m{};
        if (getMem && getMem(dev, &m) == 0) {
            s.vramUsedGb = m.used / 1073741824.0;
            m_vramTotalGb = s.vramTotalGb = m.total / 1073741824.0;
        }
    }
    shutdown();   // release /dev/nvidia* so the GPU can suspend again
    return ok;
}

Stats SysStats::read()
{
    Stats s;

    // CPU usage from /proc/stat deltas
    const QByteArray stat = readFile(QStringLiteral("/proc/stat"));
    const QList<QByteArray> f = stat.left(stat.indexOf('\n')).simplified().split(' ');
    if (f.size() >= 8) {
        uint64_t total = 0;
        for (int i = 1; i < f.size(); ++i) total += f[i].toULongLong();
        const uint64_t idle = f[4].toULongLong() + f[5].toULongLong();
        if (m_prevTotal && total > m_prevTotal)
            s.cpu = 100.0 * (1.0 - double(idle - m_prevIdle) / double(total - m_prevTotal));
        m_prevIdle = idle;
        m_prevTotal = total;
    }

    // Memory
    uint64_t memTotal = 0, memAvail = 0;
    for (const QByteArray &line : readFile(QStringLiteral("/proc/meminfo")).split('\n')) {
        if (line.startsWith("MemTotal:")) memTotal = line.simplified().split(' ').value(1).toULongLong();
        else if (line.startsWith("MemAvailable:")) memAvail = line.simplified().split(' ').value(1).toULongLong();
    }
    if (memTotal) {
        s.memTotalGb = memTotal / 1048576.0;
        s.memUsedGb = (memTotal - memAvail) / 1048576.0;
        s.mem = 100.0 * (memTotal - memAvail) / memTotal;
    }

    if (!m_cpuTempPath.isEmpty()) {
        const QByteArray t = readFile(m_cpuTempPath).trimmed();
        if (!t.isEmpty()) s.cpuTemp = t.toInt() / 1000;
    }

    if (!m_gpuPmPath.isEmpty()) {
        const QByteArray pm = readFile(m_gpuPmPath).trimmed();
        if (pm == "active") nvmlRead(s);
        else s.gpuSleeping = true;
        if (s.vramTotalGb == 0) s.vramTotalGb = m_vramTotalGb;
    }

    if (!m_odvpPath.isEmpty()) {
        const QByteArray m = readFile(m_odvpPath).trimmed();
        if (!m.isEmpty()) s.fanMode = m.toInt();
    }
    return s;
}
