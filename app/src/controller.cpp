#include "controller.h"

#include "effects.h"
#include "i18n.h"
#include "icons.h"
#include "mainwindow.h"

#include <QActionGroup>
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMenu>
#include <QSettings>
#include <QStandardPaths>
#include <QSystemTrayIcon>
#include <malloc.h>

static QString autostartFile()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
           + QStringLiteral("/autostart/erazer-control.desktop");
}

Controller::Controller(bool startHidden, QObject *parent) : QObject(parent)
{
    load();
    m_applyTimer.setSingleShot(true);
    m_applyTimer.setInterval(90);   // coalesce slider / color-wheel drags
    connect(&m_applyTimer, &QTimer::timeout, this, &Controller::apply);

    if (trayAvailable()) buildTray();
    if (m_restoreOnStart) apply();

    if (!((startHidden || m_startMinimized) && trayAvailable())) showWindow();
}

Controller::~Controller() { delete m_window; }

bool Controller::trayAvailable() const { return QSystemTrayIcon::isSystemTrayAvailable(); }

QString Controller::deviceStatus() const
{
    return m_dev.ok() ? (m_dev.path().isEmpty() ? QString() : QStringLiteral("Connected (%1)").arg(m_dev.path()))
                      : m_dev.error();
}

// ---------- settings ----------

void Controller::load()
{
    QSettings s;
    m_on = s.value("light/on", true).toBool();
    m_effect = effectIndex(s.value("light/effect", "static").toString().toLatin1().constData());
    m_color = QColor(s.value("light/color", "#1ea7ff").toString());
    m_customColor = s.value("light/customColor", true).toBool();
    m_brightness = qBound(0, s.value("light/brightness", 100).toInt(), 100);
    m_startMinimized = s.value("app/startMinimized", false).toBool();
    m_closeToTray = s.value("app/closeToTray", true).toBool();
    m_restoreOnStart = s.value("app/restoreOnStart", true).toBool();
    m_language = s.value("app/language").toString();
    m_kbLayout = s.value("app/keyboardLayout").toString();
    I18n::setLanguage(m_language);
    QApplication::setLayoutDirection(I18n::rightToLeft() ? Qt::RightToLeft : Qt::LeftToRight);
}

void Controller::save()
{
    QSettings s;
    s.setValue("light/on", m_on);
    s.setValue("light/effect", kEffects[m_effect].id);
    s.setValue("light/color", m_color.name());
    s.setValue("light/customColor", m_customColor);
    s.setValue("light/brightness", m_brightness);
    s.setValue("app/startMinimized", m_startMinimized);
    s.setValue("app/closeToTray", m_closeToTray);
    s.setValue("app/restoreOnStart", m_restoreOnStart);
    s.setValue("app/language", m_language);
    s.setValue("app/keyboardLayout", m_kbLayout);
}

// ---------- lighting ----------

void Controller::scheduleApply()
{
    save();
    syncTray();
    Q_EMIT stateChanged();
    m_applyTimer.start();
}

void Controller::apply()
{
    const bool wasOk = m_dev.ok();
    if (!m_on) {
        m_dev.send(0x10);
    } else if (m_dev.send(0x11)) {   // effects only apply while the lights are on
        const FxInfo &fx = kEffects[m_effect];
        const bool useColor = fx.color && m_customColor;
        const QColor c = useColor ? m_color : QColor(0, 0, 0);
        const uint8_t level = uint8_t(qMin(255, int(m_brightness * 2.55)));
        QTimer::singleShot(250, this, [this, code = fx.code, useColor, c, level] {
            m_dev.send(code, useColor ? 0x01 : 0x00, c, level);
            Q_EMIT deviceStatusChanged();
        });
    }
    if (wasOk != m_dev.ok() || !m_dev.ok()) Q_EMIT deviceStatusChanged();
}

void Controller::setLightOn(bool on) { if (on != m_on) { m_on = on; scheduleApply(); } }
void Controller::setEffect(int i)
{
    if (i < 0 || i >= int(kEffects.size())) return;
    m_effect = i;
    m_on = true;
    scheduleApply();
}
void Controller::setColor(const QColor &c) { m_color = c; m_customColor = true; scheduleApply(); }
void Controller::resetColor() { m_customColor = false; scheduleApply(); }
void Controller::setBrightness(int pct) { m_brightness = qBound(0, pct, 100); scheduleApply(); }

// Only on request: every save may wear the keyboard's flash.
void Controller::saveToKeyboard()
{
    m_applyTimer.stop();
    apply();
    QTimer::singleShot(750, this, [this] {   // apply() sends the effect after 250 ms; let it settle
        const bool ok = m_dev.send(kSaveKeyboard);
        Q_EMIT deviceStatusChanged();
        Q_EMIT savedToKeyboard(ok);
    });
}

// ---------- app settings ----------

bool Controller::autostart() const { return QFile::exists(autostartFile()); }

void Controller::setAutostart(bool on)
{
    const QString path = autostartFile();
    if (!on) { QFile::remove(path); return; }
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile f(path);
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        f.write(QStringLiteral("[Desktop Entry]\nType=Application\nName=Erazer Control\n"
                               "Comment=Keyboard lighting for the Erazer Beast 18 X1\n"
                               "Exec=\"%1\" --minimized\nIcon=erazer-control\nTerminal=false\n"
                               "X-GNOME-Autostart-enabled=true\n")
                    .arg(QApplication::applicationFilePath()).toUtf8());
    }
}

void Controller::setStartMinimized(bool on) { m_startMinimized = on; save(); }
void Controller::setCloseToTray(bool on) { m_closeToTray = on; save(); }
void Controller::setRestoreOnStart(bool on) { m_restoreOnStart = on; save(); }

void Controller::setLanguage(const QString &code)
{
    if (code == m_language) return;
    m_language = code;
    save();
    I18n::setLanguage(code);
    QApplication::setLayoutDirection(I18n::rightToLeft() ? Qt::RightToLeft : Qt::LeftToRight);
    buildTrayMenu();
    rebuildWindow();
}

void Controller::setKeyboardLayout(const QString &layout)
{
    if (layout == m_kbLayout) return;
    m_kbLayout = layout;
    save();
    rebuildWindow();
}

void Controller::reload()
{
    load();
    syncTray();
    Q_EMIT stateChanged();
}

void Controller::rebuildWindow()
{
    if (!m_window) return;
    const int page = m_window->page();
    const QRect geo = m_window->geometry();
    delete m_window;
    m_window = new MainWindow(this);
    m_window->setGeometry(geo);
    m_window->setPage(page);
    m_window->show();
}

// ---------- window lifecycle ----------

void Controller::showWindow()
{
    if (!m_window) m_window = new MainWindow(this);
    m_window->show();
    m_window->raise();
    m_window->activateWindow();
}

void Controller::hideWindow()
{
    if (m_window) m_window->close();
}

void Controller::showPage(int page)
{
    showWindow();
    m_window->setPage(page);
}

void Controller::toggleWindow()
{
    if (m_window && m_window->isVisible() && m_window->isActiveWindow()) m_window->close();
    else showWindow();
}

void Controller::windowClosed()
{
    if (!(m_closeToTray && m_tray)) { quit(); return; }
    // Free the whole widget tree while living in the tray, then give the
    // memory back to the OS: idle RAM drops to roughly the Qt baseline.
    if (m_window) m_window->deleteLater();
    QTimer::singleShot(200, [] { malloc_trim(0); });
}

void Controller::quit()
{
    m_applyTimer.stop();
    QApplication::quit();
}

// ---------- tray ----------

void Controller::buildTray()
{
    m_tray = new QSystemTrayIcon(Icons::appIcon(), this);
    m_tray->setToolTip(QStringLiteral("Erazer Control"));
    buildTrayMenu();
    connect(m_tray, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason r) {
        if (r == QSystemTrayIcon::Trigger) toggleWindow();
    });
    syncTray();
    m_tray->show();
}

void Controller::buildTrayMenu()
{
    if (!m_tray) return;
    QMenu *old = m_menu;
    m_menu = new QMenu;
    m_menu->addAction(I18n::tr("Open Erazer Control"), this, &Controller::showWindow);
    m_menu->addSeparator();
    m_onAction = m_menu->addAction(I18n::tr("Keyboard light"));
    m_onAction->setCheckable(true);
    connect(m_onAction, &QAction::toggled, this, &Controller::setLightOn);
    QMenu *modes = m_menu->addMenu(I18n::tr("Mode"));
    m_modeGroup = new QActionGroup(modes);
    for (size_t i = 0; i < kEffects.size(); ++i) {
        QAction *a = modes->addAction(I18n::tr(kEffects[i].label));
        a->setCheckable(true);
        a->setData(int(i));
        m_modeGroup->addAction(a);
    }
    connect(m_modeGroup, &QActionGroup::triggered, this, [this](QAction *a) { setEffect(a->data().toInt()); });
    m_menu->addSeparator();
    m_menu->addAction(I18n::tr("Quit"), this, &Controller::quit);
    m_tray->setContextMenu(m_menu);
    delete old;
    syncTray();
}

void Controller::syncTray()
{
    if (!m_tray) return;
    const QSignalBlocker b(m_onAction);
    m_onAction->setChecked(m_on);
    const auto acts = m_modeGroup->actions();
    if (m_effect < acts.size()) acts[m_effect]->setChecked(true);
}
