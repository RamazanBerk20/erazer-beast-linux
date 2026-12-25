#pragma once
#include "device.h"

#include <QColor>
#include <QObject>
#include <QPointer>
#include <QTimer>

class QSystemTrayIcon;
class QMenu;
class QActionGroup;
class QAction;
class MainWindow;

// Owns lighting state, settings, the tray icon and the (on-demand) main window.
class Controller : public QObject {
    Q_OBJECT
public:
    explicit Controller(bool startHidden, QObject *parent = nullptr);
    ~Controller() override;

    bool lightOn() const { return m_on; }
    int effect() const { return m_effect; }
    QColor color() const { return m_color; }
    int brightness() const { return m_brightness; }
    bool hasCustomColor() const { return m_customColor; }
    QString deviceStatus() const;

    bool autostart() const;
    bool startMinimized() const { return m_startMinimized; }
    bool closeToTray() const { return m_closeToTray; }
    bool restoreOnStart() const { return m_restoreOnStart; }
    bool trayAvailable() const;
    QString language() const { return m_language; }        // "" = system
    QString keyboardLayout() const { return m_kbLayout; }  // "" = detect

public Q_SLOTS:
    void setLightOn(bool on);
    void setEffect(int index);
    void setColor(const QColor &c);
    void resetColor();
    void setBrightness(int pct);
    void saveToKeyboard();   // keeps the lighting across power-off
    void setAutostart(bool on);
    void setStartMinimized(bool on);
    void setCloseToTray(bool on);
    void setRestoreOnStart(bool on);
    void setLanguage(const QString &code);
    void setKeyboardLayout(const QString &layout);
    void reload();   // settings changed by the `erazer` CLI
    void showWindow();
    void hideWindow();
    void showPage(int page);
    void toggleWindow();
    void windowClosed();   // called by MainWindow::closeEvent
    void quit();

Q_SIGNALS:
    void stateChanged();
    void deviceStatusChanged();
    void savedToKeyboard(bool ok);

private:
    void load();
    void save();
    void scheduleApply();
    void apply();
    void buildTray();
    void buildTrayMenu();
    void rebuildWindow();
    void syncTray();

    KeyboardDevice m_dev;
    QTimer m_applyTimer;
    QPointer<MainWindow> m_window;
    QSystemTrayIcon *m_tray = nullptr;
    QMenu *m_menu = nullptr;
    QAction *m_onAction = nullptr;
    QActionGroup *m_modeGroup = nullptr;

    bool m_on = true;
    int m_effect = 0;
    QColor m_color{30, 167, 255};
    bool m_customColor = true;
    int m_brightness = 100;
    bool m_startMinimized = false;
    bool m_closeToTray = true;
    bool m_restoreOnStart = true;
    QString m_language, m_kbLayout;
};
