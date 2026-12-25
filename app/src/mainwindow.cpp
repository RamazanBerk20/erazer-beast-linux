#include "mainwindow.h"

#include "colorwheel.h"
#include "controller.h"
#include "effects.h"
#include "i18n.h"
#include "kblayout.h"
#include "preview.h"
#include "sysstats.h"
#include "widgets.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QCloseEvent>
#include <QComboBox>
#include <QGridLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QStackedWidget>

#define T(s) I18n::tr(s)

static const char *kStyle = R"(
QWidget#root { background: #0b0b0d; }
QWidget { color: #dcdce0; }
QFrame#sidebar { background: #141418; }
QLabel#h1 { font-size: 15px; font-weight: 600; }
QLabel#muted { color: #82828a; }
QLabel#status { color: #ff8a65; }
QLabel#brand { color: #ffffff; font-size: 15px; font-weight: 700; font-style: italic; }
QPushButton#pill { background: #f0f0f2; color: #111; border: none; border-radius: 10px; padding: 3px 12px; }
QPushButton#pill:disabled { background: #3a3a40; color: #77777d; }
QPushButton#pill:hover { background: #ffffff; }
QSlider::groove:horizontal { height: 4px; background: #3a3a40; border-radius: 2px; }
QSlider::sub-page:horizontal { background: #1ea7ff; border-radius: 2px; }
QSlider::add-page:horizontal { background: #3a3a40; border-radius: 2px; }
QSlider::handle:horizontal { background: #1ea7ff; width: 14px; height: 14px; margin: -5px 0; border-radius: 7px; }
QCheckBox { spacing: 10px; padding: 4px 0; }
QCheckBox::indicator { width: 16px; height: 16px; border: 1px solid #6a6a72; border-radius: 4px; background: #18181c; }
QCheckBox::indicator:checked { background: #1ea7ff; border-color: #1ea7ff; }
QComboBox { background: #18181c; border: 1px solid #3a3a40; border-radius: 6px; padding: 4px 10px; min-width: 220px; }
QComboBox:hover { border-color: #1ea7ff; }
QComboBox QAbstractItemView { background: #18181c; selection-background-color: #1ea7ff; border: 1px solid #3a3a40; }
)";

static QLabel *heading(const QString &text, QWidget *parent)
{
    auto *l = new QLabel(text, parent);
    l->setObjectName(QStringLiteral("h1"));
    return l;
}

MainWindow::MainWindow(Controller *ctl) : m_ctl(ctl)
{
    setObjectName(QStringLiteral("root"));
    setAttribute(Qt::WA_StyledBackground);
    setWindowTitle(QStringLiteral("Erazer Control"));
    setStyleSheet(QString::fromLatin1(kStyle));
    resize(1000, 720);
    setMinimumSize(900, 640);

    auto *root = new QHBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // Sidebar
    auto *side = new QFrame(this);
    side->setObjectName(QStringLiteral("sidebar"));
    side->setFixedWidth(150);
    auto *sl = new QVBoxLayout(side);
    sl->setContentsMargins(0, 18, 0, 12);
    sl->setSpacing(0);
    auto *brand = new QLabel(QStringLiteral("erazer\nControl"), side);
    brand->setObjectName(QStringLiteral("brand"));
    brand->setAlignment(Qt::AlignCenter);
    sl->addWidget(brand);
    sl->addSpacing(24);
    m_nav = new QButtonGroup(this);
    const QStringList names = {T("System\nOverview"), T("Light"), T("Settings")};
    for (int i = 0; i < 3; ++i) {
        auto *b = new NavButton(i, names[i], side);
        m_nav->addButton(b, i);
        sl->addWidget(b);
    }
    sl->addStretch();
    auto *ver = new QLabel(QStringLiteral("v" APP_VERSION " · ") + T("unofficial"), side);
    ver->setObjectName(QStringLiteral("muted"));
    ver->setAlignment(Qt::AlignCenter);
    sl->addWidget(ver);
    root->addWidget(side);

    m_pages = new QStackedWidget(this);
    m_pages->addWidget(buildOverview());
    m_pages->addWidget(buildLight());
    m_pages->addWidget(buildSettings());
    root->addWidget(m_pages, 1);

    connect(m_nav, &QButtonGroup::idClicked, m_pages, &QStackedWidget::setCurrentIndex);
    connect(m_pages, &QStackedWidget::currentChanged, this, [this](int i) {
        if (i == 0) { refreshStats(); m_statsTimer.start(); }
        else m_statsTimer.stop();
    });
    m_nav->button(1)->setChecked(true);
    m_pages->setCurrentIndex(1);

    connect(ctl, &Controller::stateChanged, this, &MainWindow::syncFromController);
    auto showStatus = [this] {
        const QString s = m_ctl->deviceStatus();
        m_status->setText(s.startsWith(QStringLiteral("Connected")) ? QString() : s);
    };
    connect(ctl, &Controller::deviceStatusChanged, this, showStatus);
    syncFromController();
    showStatus();

    // Developer aid for docs/screenshots: ERAZER_CONTROL_SCREENSHOT=/path/prefix saves a PNG of
    // each page (only this window is captured).
    if (const QString shot = qEnvironmentVariable("ERAZER_CONTROL_SCREENSHOT"); !shot.isEmpty()) {
        for (int i = 0; i < 3; ++i)
            QTimer::singleShot(1200 + i * 900, this, [this, shot, i] {
                setPage(i);
                QTimer::singleShot(600, this, [this, shot, i] {
                    const QString f = QStringLiteral("%1-%2.png").arg(shot).arg(i);
                    if (!grab().save(f)) qWarning("screenshot failed: %s", qPrintable(f));
                });
            });
    }
}

MainWindow::~MainWindow() { delete m_stats; }

void MainWindow::setPage(int page)
{
    if (page < 0 || page >= m_pages->count()) return;
    m_nav->button(page)->setChecked(true);
    m_pages->setCurrentIndex(page);
}

int MainWindow::page() const { return m_pages->currentIndex(); }

// ---------------------------------------------------------------- overview

QWidget *MainWindow::buildOverview()
{
    auto *page = new QWidget;
    auto *g = new QGridLayout(page);
    g->setContentsMargins(40, 34, 40, 30);
    g->setHorizontalSpacing(40);
    g->setVerticalSpacing(8);

    m_stats = new SysStats;
    auto title = [page](const QString &name, const QString &detail) {
        auto *w = new QWidget(page);
        auto *h = new QHBoxLayout(w);
        h->setContentsMargins(0, 0, 0, 0);
        h->addWidget(new QLabel(QStringLiteral("<span style='color:#1ea7ff'>●</span>&nbsp; <b>%1</b>").arg(name), w));
        h->addSpacing(8);
        auto *d = new QLabel(detail, w);
        d->setObjectName(QStringLiteral("muted"));
        h->addWidget(d);
        h->addStretch();
        return w;
    };
    // row 0/1: CPU | GPU, row 2/3: Memory | VRAM, row 4/5: Thermals
    g->addWidget(title(QStringLiteral("CPU"), m_stats->cpuName()), 0, 0);
    g->addWidget(title(QStringLiteral("GPU"), m_stats->gpuName()), 0, 1);
    g->addWidget(m_cpu = new RingGauge(page), 1, 0);
    g->addWidget(m_gpu = new RingGauge(page), 1, 1);
    g->addWidget(title(T("Memory"), QString()), 2, 0);
    g->addWidget(title(QStringLiteral("VRAM"), QString()), 2, 1);
    g->addWidget(m_mem = new RingGauge(page), 3, 0);
    g->addWidget(m_vram = new RingGauge(page), 3, 1);
    g->addWidget(title(T("Thermals"), QString()), 4, 0);
    m_extra = new QLabel(page);
    m_extra->setTextFormat(Qt::RichText);
    m_extra->setContentsMargins(22, 2, 0, 0);
    g->addWidget(m_extra, 5, 0, 1, 2);
    g->setRowStretch(6, 1);

    m_statsTimer.setInterval(1500);
    connect(&m_statsTimer, &QTimer::timeout, this, &MainWindow::refreshStats);
    return page;
}

void MainWindow::refreshStats()
{
    const Stats s = m_stats->read();
    const QString off = T("Off"), asleep = T("powered down (idle)");
    m_cpu->setValue(s.cpu, QStringLiteral("%1%").arg(qRound(s.cpu)),
                    s.cpuTemp >= 0 ? QStringLiteral("%1 °C").arg(s.cpuTemp) : QString());
    if (s.gpuSleeping) m_gpu->setValue(0, off, asleep);
    else if (s.gpuUtil >= 0)
        m_gpu->setValue(s.gpuUtil, QStringLiteral("%1%").arg(s.gpuUtil),
                        s.gpuTemp >= 0 ? QStringLiteral("%1 °C").arg(s.gpuTemp) : QString());
    else m_gpu->setValue(0, QStringLiteral("–"), T("no data"));
    m_mem->setValue(s.mem, QStringLiteral("%1%").arg(qRound(s.mem)),
                    QStringLiteral("%1 / %2 GB").arg(s.memUsedGb, 0, 'f', 1).arg(s.memTotalGb, 0, 'f', 1));
    if (s.gpuSleeping)
        m_vram->setValue(0, off, s.vramTotalGb > 0 ? QStringLiteral("0 / %1 GB").arg(s.vramTotalGb, 0, 'f', 1) : asleep);
    else if (s.vramTotalGb > 0)
        m_vram->setValue(100.0 * s.vramUsedGb / s.vramTotalGb,
                         QStringLiteral("%1%").arg(qRound(100.0 * s.vramUsedGb / s.vramTotalGb)),
                         QStringLiteral("%1 / %2 GB").arg(s.vramUsedGb, 0, 'f', 1).arg(s.vramTotalGb, 0, 'f', 1));
    else m_vram->setValue(0, QStringLiteral("–"), T("no data"));

    const QString none = QStringLiteral("–");
    // Isolate values (U+2066 LRI … U+2069 PDI) so "60 °C" stays intact inside RTL text.
    auto iso = [](const QString &v) { return QChar(0x2066) + v + QChar(0x2069); };
    QString t;
    t += T("CPU package") + QStringLiteral(": <b>%1</b>&nbsp;&nbsp;&nbsp;&nbsp;")
             .arg(iso(s.cpuTemp >= 0 ? QStringLiteral("%1 °C").arg(s.cpuTemp) : none));
    t += QStringLiteral("GPU: <b>%1</b>&nbsp;&nbsp;&nbsp;&nbsp;")
             .arg(s.gpuSleeping ? T("asleep") : iso(s.gpuTemp >= 0 ? QStringLiteral("%1 °C").arg(s.gpuTemp) : none));
    t += T("Fan mode") + QStringLiteral(": <b>%1</b><br><span style='color:#82828a'>%2</span>")
             .arg(s.fanMode >= 0 ? QString::number(s.fanMode) : none, T("Change it with the fan buttons above the keyboard."));
    m_extra->setText(t);
}

// ---------------------------------------------------------------- light

QWidget *MainWindow::buildLight()
{
    auto *page = new QWidget;
    auto *v = new QVBoxLayout(page);
    v->setContentsMargins(36, 28, 36, 20);
    v->setSpacing(14);

    auto *top = new QHBoxLayout;
    top->setSpacing(36);
    v->addLayout(top);

    // left: light switch + modes
    auto *left = new QVBoxLayout;
    left->setSpacing(12);
    auto *lightRow = new QHBoxLayout;
    lightRow->addWidget(heading(T("Light"), page));
    lightRow->addSpacing(14);
    m_toggle = new ToggleSwitch(page);
    lightRow->addWidget(m_toggle);
    lightRow->addStretch();
    left->addLayout(lightRow);
    left->addSpacing(6);
    left->addWidget(heading(T("Mode"), page));
    auto *grid = new QGridLayout;
    grid->setSpacing(12);
    for (size_t i = 0; i < kEffects.size(); ++i) {
        auto *t = new ModeTile(kEffects[i].fx, T(kEffects[i].label), page);
        t->setToolTip(T(kEffects[i].hint));
        grid->addWidget(t, int(i) / 4, int(i) % 4);
        connect(t, &QAbstractButton::clicked, this, [this, i] { m_ctl->setEffect(int(i)); });
        m_tiles.push_back(t);
    }
    left->addLayout(grid);
    m_modeHint = new QLabel(page);
    m_modeHint->setObjectName(QStringLiteral("muted"));
    m_modeHint->setWordWrap(true);
    left->addWidget(m_modeHint);
    left->addStretch();
    top->addLayout(left, 3);

    // right: color + brightness
    auto *right = new QVBoxLayout;
    right->setSpacing(10);
    auto *colorRow = new QHBoxLayout;
    colorRow->addWidget(heading(T("Color"), page));
    colorRow->addSpacing(10);
    m_default = new QPushButton(T("Default"), page);
    m_default->setObjectName(QStringLiteral("pill"));
    m_default->setCursor(Qt::PointingHandCursor);
    m_default->setToolTip(T("Let the keyboard pick its own colors"));
    colorRow->addWidget(m_default);
    colorRow->addStretch();
    m_hex = new QLabel(page);
    m_hex->setObjectName(QStringLiteral("muted"));
    colorRow->addWidget(m_hex);
    right->addLayout(colorRow);
    m_wheel = new ColorWheel(page);
    m_wheel->setFixedSize(210, 210);
    right->addWidget(m_wheel, 0, Qt::AlignHCenter);
    m_colorNote = new QLabel(page);
    m_colorNote->setObjectName(QStringLiteral("muted"));
    m_colorNote->setWordWrap(true);
    right->addWidget(m_colorNote);
    right->addSpacing(6);
    auto *bRow = new QHBoxLayout;
    bRow->addWidget(heading(T("Brightness"), page));
    bRow->addStretch();
    m_brightLabel = new QLabel(page);
    m_brightLabel->setStyleSheet(QStringLiteral("color:#1ea7ff; font-size:18px; font-weight:700;"));
    bRow->addWidget(m_brightLabel);
    right->addLayout(bRow);
    m_bright = new QSlider(Qt::Horizontal, page);
    m_bright->setRange(0, 100);
    m_bright->setPageStep(10);
    right->addWidget(m_bright);
    right->addSpacing(6);
    m_save = new QPushButton(T("Save to keyboard"), page);
    m_save->setObjectName(QStringLiteral("pill"));
    m_save->setCursor(Qt::PointingHandCursor);
    m_save->setToolTip(T("Show this lighting from the moment the laptop powers on"));
    right->addWidget(m_save, 0, Qt::AlignLeft);
    right->addStretch();
    top->addLayout(right, 2);

    m_preview = new KeyboardPreview(m_ctl->keyboardLayout(), page);
    v->addWidget(m_preview);
    m_status = new QLabel(page);
    m_status->setObjectName(QStringLiteral("status"));
    v->addWidget(m_status);

    connect(m_toggle, &QAbstractButton::toggled, m_ctl, &Controller::setLightOn);
    connect(m_wheel, &ColorWheel::colorChanged, m_ctl, &Controller::setColor);
    connect(m_default, &QPushButton::clicked, m_ctl, &Controller::resetColor);
    connect(m_bright, &QSlider::valueChanged, m_ctl, &Controller::setBrightness);
    connect(m_save, &QPushButton::clicked, this, [this] {
        m_save->setEnabled(false);
        m_ctl->saveToKeyboard();
    });
    connect(m_ctl, &Controller::savedToKeyboard, m_save, [this](bool ok) {
        if (ok) m_save->setText(T("Saved"));
        QTimer::singleShot(2000, m_save, [this] {
            m_save->setText(T("Save to keyboard"));
            m_save->setEnabled(m_ctl->lightOn());
        });
    });
    return page;
}

void MainWindow::syncFromController()
{
    const int fx = m_ctl->effect();
    const FxInfo &info = kEffects[fx];
    {
        const QSignalBlocker b1(m_toggle), b2(m_wheel), b3(m_bright);
        m_toggle->setChecked(m_ctl->lightOn());
        m_tiles[fx]->setChecked(true);
        m_wheel->setColor(m_ctl->color());
        m_bright->setValue(m_ctl->brightness());
    }
    m_toggle->update();
    for (ModeTile *t : m_tiles) t->setEnabled(m_ctl->lightOn());
    m_wheel->setEnabled(info.color && m_ctl->lightOn());
    m_save->setEnabled(m_ctl->lightOn());
    m_default->setEnabled(info.color && m_ctl->hasCustomColor());
    m_brightLabel->setText(QStringLiteral("%1%").arg(m_ctl->brightness()));
    m_hex->setText(info.color ? (m_ctl->hasCustomColor() ? m_ctl->color().name().toUpper() : T("default")) : QString());
    m_colorNote->setText(info.color ? QString() : T("This mode picks its own colors."));
    m_modeHint->setText(T(info.hint) + (info.reactive ? QStringLiteral(" — ") + T("click the keys below or type to try it.")
                                                       : QString()));
    m_preview->setLightOn(m_ctl->lightOn());
    m_preview->setEffect(fx);
    m_preview->setColor(m_ctl->color(), m_ctl->hasCustomColor());
    m_preview->setBrightness(m_ctl->brightness());
}

// ---------------------------------------------------------------- settings

QWidget *MainWindow::buildSettings()
{
    auto *page = new QWidget;
    auto *v = new QVBoxLayout(page);
    v->setContentsMargins(40, 36, 40, 36);
    v->setSpacing(6);

    v->addWidget(heading(T("Language and keyboard"), page));
    auto *form = new QGridLayout;
    form->setHorizontalSpacing(16);
    form->setVerticalSpacing(8);
    auto *lang = new QComboBox(page);
    lang->addItem(T("System default"), QString());
    for (const I18n::Language &l : I18n::languages()) lang->addItem(QString::fromUtf8(l.native), QString::fromLatin1(l.code));
    lang->setCurrentIndex(qMax(0, lang->findData(m_ctl->language())));
    auto *kb = new QComboBox(page);
    kb->addItem(T("Automatic (%1)").arg(KbLayout::detectSystemLayout()), QString());
    for (const auto &c : KbLayout::choices()) kb->addItem(c.second, c.first);
    kb->setCurrentIndex(qMax(0, kb->findData(m_ctl->keyboardLayout())));
    form->addWidget(new QLabel(T("App language"), page), 0, 0);
    form->addWidget(lang, 0, 1);
    form->addWidget(new QLabel(T("Keyboard layout in the preview"), page), 1, 0);
    form->addWidget(kb, 1, 1);
    form->setColumnStretch(2, 1);
    v->addLayout(form);
    v->addSpacing(16);

    v->addWidget(heading(T("Startup"), page));
    m_autostart = new QCheckBox(T("Start at login"), page);
    m_minimized = new QCheckBox(T("Start minimized to the tray"), page);
    m_restore = new QCheckBox(T("Restore keyboard lighting when the app starts"), page);
    v->addWidget(m_autostart);
    v->addWidget(m_minimized);
    v->addWidget(m_restore);
    v->addSpacing(16);
    v->addWidget(heading(T("Window"), page));
    m_tray = new QCheckBox(T("Closing the window keeps the app running in the tray"), page);
    v->addWidget(m_tray);
    if (!m_ctl->trayAvailable()) {
        m_tray->setEnabled(false);
        m_minimized->setEnabled(false);
        auto *n = new QLabel(T("No system tray found, so tray options are unavailable."), page);
        n->setObjectName(QStringLiteral("muted"));
        v->addWidget(n);
    }
    v->addSpacing(16);
    v->addWidget(heading(T("Device"), page));
    auto *dev = new QLabel(page);
    dev->setObjectName(QStringLiteral("muted"));
    v->addWidget(dev);
    auto updateDev = [this, dev] {
        const QString s = m_ctl->deviceStatus();
        dev->setText(s.isEmpty() ? QStringLiteral("BYD N16 (340e:8002)") : s);
    };
    updateDev();
    connect(m_ctl, &Controller::deviceStatusChanged, dev, updateDev);
    auto *cli = new QLabel(T("Command line: run <b>erazer --help</b> in a terminal."), page);
    cli->setObjectName(QStringLiteral("muted"));
    v->addWidget(cli);
    v->addSpacing(16);
    auto *about = new QLabel(
        T("Unofficial lighting control for the Medion Erazer Beast 18 X1. Not affiliated with Medion.") + "<br>" +
            T("Animation speed is fixed in the keyboard firmware.") +
            "<br><a style='color:#1ea7ff' href='https://github.com/RamazanBerk20/erazer-beast-linux'>"
            "github.com/RamazanBerk20/erazer-beast-linux</a>",
        page);
    about->setObjectName(QStringLiteral("muted"));
    about->setOpenExternalLinks(true);
    about->setWordWrap(true);
    v->addWidget(about);
    v->addStretch();

    m_autostart->setChecked(m_ctl->autostart());
    m_minimized->setChecked(m_ctl->startMinimized());
    m_restore->setChecked(m_ctl->restoreOnStart());
    m_tray->setChecked(m_ctl->closeToTray());
    connect(m_autostart, &QCheckBox::toggled, m_ctl, &Controller::setAutostart);
    connect(m_minimized, &QCheckBox::toggled, m_ctl, &Controller::setStartMinimized);
    connect(m_restore, &QCheckBox::toggled, m_ctl, &Controller::setRestoreOnStart);
    connect(m_tray, &QCheckBox::toggled, m_ctl, &Controller::setCloseToTray);
    // Rebuilding the window deletes these combo boxes, so switch after the signal returns.
    connect(lang, &QComboBox::activated, this, [this, lang] {
        const QString code = lang->currentData().toString();
        QMetaObject::invokeMethod(m_ctl, [ctl = m_ctl, code] { ctl->setLanguage(code); }, Qt::QueuedConnection);
    });
    connect(kb, &QComboBox::activated, this, [this, kb] {
        const QString code = kb->currentData().toString();
        QMetaObject::invokeMethod(m_ctl, [ctl = m_ctl, code] { ctl->setKeyboardLayout(code); }, Qt::QueuedConnection);
    });
    return page;
}

// ---------------------------------------------------------------- events

void MainWindow::closeEvent(QCloseEvent *e)
{
    e->accept();
    m_statsTimer.stop();
    m_ctl->windowClosed();
}

void MainWindow::keyPressEvent(QKeyEvent *e)
{
    if (m_pages->currentIndex() != 1 || e->isAutoRepeat()) return QWidget::keyPressEvent(e);
    // X11 / Wayland native scan codes are evdev codes + 8.
    if (e->nativeScanCode() > 8) m_preview->pressEvdev(int(e->nativeScanCode()) - 8);
}
