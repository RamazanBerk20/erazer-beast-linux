#pragma once
#include <QString>
#include <cstdint>

// Cheap system readings from /proc and /sys. The NVIDIA GPU is only queried
// (through NVML, loaded on demand) while it is already awake, so polling
// never keeps the dGPU out of runtime suspend.
struct Stats {
    double cpu = 0;          // %
    double mem = 0;          // %
    double memUsedGb = 0, memTotalGb = 0;
    int cpuTemp = -1;        // °C
    int gpuTemp = -1;        // °C
    int gpuUtil = -1;        // %, -1 = unknown
    bool gpuSleeping = false;
    double vramUsedGb = 0, vramTotalGb = 0;   // total stays known after the first wake-up
    int fanMode = -1;        // EC TMMD via DPTF odvp0
};

class SysStats {
public:
    SysStats();
    ~SysStats();
    Stats read();
    QString cpuName() const { return m_cpuName; }
    QString gpuName() const { return m_gpuName; }

private:
    bool nvmlRead(Stats &s);
    double m_vramTotalGb = 0;
    uint64_t m_prevIdle = 0, m_prevTotal = 0;
    QString m_cpuName, m_gpuName;
    QString m_cpuTempPath, m_gpuPmPath, m_odvpPath;
    void *m_nvml = nullptr;
};
