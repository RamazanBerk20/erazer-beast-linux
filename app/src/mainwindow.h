#pragma once
#include <QTimer>
#include <QVector>
#include <QWidget>

class Controller;
class ColorWheel;
class KeyboardPreview;
class ModeTile;
class RingGauge;
class SysStats;
class ToggleSwitch;
class QLabel;
class QSlider;
class QStackedWidget;
class QPushButton;
class QCheckBox;

class MainWindow : public QWidget {
    Q_OBJECT
public:
    explicit MainWindow(Controller *ctl);
    ~MainWindow() override;
    void setPage(int page);
    int page() const;

protected:
    void closeEvent(QCloseEvent *e) override;
    void keyPressEvent(QKeyEvent *e) override;

private:
    QWidget *buildOverview();
    QWidget *buildLight();
    QWidget *buildSettings();
    void syncFromController();
    void refreshStats();

    Controller *m_ctl;
    QStackedWidget *m_pages = nullptr;
    class QButtonGroup *m_nav = nullptr;

    // overview
    SysStats *m_stats = nullptr;
    QTimer m_statsTimer;
    RingGauge *m_cpu = nullptr, *m_gpu = nullptr, *m_mem = nullptr, *m_vram = nullptr;
    QLabel *m_cpuName = nullptr, *m_gpuName = nullptr, *m_extra = nullptr;

    // light
    ToggleSwitch *m_toggle = nullptr;
    QVector<ModeTile *> m_tiles;
    ColorWheel *m_wheel = nullptr;
    QPushButton *m_default = nullptr, *m_save = nullptr;
    QLabel *m_colorNote = nullptr, *m_hex = nullptr;
    QSlider *m_bright = nullptr;
    QLabel *m_brightLabel = nullptr;
    KeyboardPreview *m_preview = nullptr;
    QLabel *m_modeHint = nullptr, *m_status = nullptr;

    // settings
    QCheckBox *m_autostart = nullptr, *m_minimized = nullptr, *m_tray = nullptr, *m_restore = nullptr;
};
