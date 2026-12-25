#include "cli.h"

#include "device.h"
#include "effects.h"

#include <QColor>
#include <QCoreApplication>
#include <QLocalSocket>
#include <QSettings>
#include <QStringList>
#include <cstdio>
#include <cstring>
#include <unistd.h>

namespace {

const char *kHelp = R"(Keyboard lighting for the Medion Erazer Beast 18 X1 (BYD N16, USB 340e:8002)

Usage:
  erazer EFFECT [COLOR] [BRIGHTNESS]   set an effect (brightness 0-100)
  erazer off | on                      lights off / back on
  erazer color COLOR                   change the color, keep the effect
  erazer brightness N                  change the brightness, keep the effect
  erazer save                          keep the current lighting in the keyboard, from power-on
  erazer status                        show the current settings
  erazer list                          list effects
  erazer gui                           open the Erazer Control window

Effects with a color: static, breath, snake. COLOR is a name (red, green, blue,
white, yellow, orange, cyan, purple, pink), hex (ff8800, #ff8800) or r,g,b.

Examples:
  erazer static red 80
  erazer breath 00aaff
  erazer ripple
)";

struct Named { const char *name; QColor color; };
const Named kColors[] = {{"red", {255, 0, 0}},     {"green", {0, 255, 0}},   {"blue", {0, 0, 255}},
                         {"white", {255, 255, 255}}, {"yellow", {255, 200, 0}}, {"orange", {255, 80, 0}},
                         {"cyan", {0, 255, 255}},  {"purple", {160, 0, 255}}, {"pink", {255, 0, 120}}};

const char *const kAliases[][2] = {{"always", "static"}, {"gradual", "cycle"}, {"rainbow", "flow"},
                                   {"twinkle", "starlight"}, {"rain", "snake"}, {"reactive", "mark"},
                                   {"gradient", "radar"}};

int findEffect(QString name)
{
    name = name.toLower();
    for (const auto &a : kAliases)
        if (name == QLatin1String(a[0])) name = QLatin1String(a[1]);
    for (size_t i = 0; i < kEffects.size(); ++i)
        if (name == QLatin1String(kEffects[i].id)) return int(i);
    return -1;
}

bool parseColor(QString s, QColor &out)
{
    s = s.toLower();
    if (s.startsWith('#')) s.remove(0, 1);
    for (const Named &n : kColors)
        if (s == QLatin1String(n.name)) { out = n.color; return true; }
    if (s.contains(',')) {
        const QStringList p = s.split(',');
        if (p.size() != 3) return false;
        int v[3];
        for (int i = 0; i < 3; ++i) {
            bool ok = false;
            v[i] = p[i].toInt(&ok);
            if (!ok || v[i] < 0 || v[i] > 255) return false;
        }
        out = QColor(v[0], v[1], v[2]);
        return true;
    }
    if (s.size() == 6) {
        bool ok = false;
        const uint rgb = s.toUInt(&ok, 16);
        if (ok) { out = QColor::fromRgb(QRgb(0xff000000u | rgb)); return true; }
    }
    return false;
}

int fail(const QString &msg)
{
    fprintf(stderr, "erazer: %s\n", qPrintable(msg));
    return 1;
}

// Tell a running Erazer Control to reload its settings (or to show itself).
void notifyApp(const QByteArray &cmd)
{
    QLocalSocket s;
    s.connectToServer(QStringLiteral("erazer-control-%1").arg(getuid()));
    if (s.waitForConnected(200)) {
        s.write(cmd + '\n');
        s.waitForBytesWritten(200);
    }
}

}   // namespace

namespace Cli {

bool wanted(int argc, char **argv)
{
    const char *base = strrchr(argv[0], '/');
    base = base ? base + 1 : argv[0];
    if (strcmp(base, "erazer") == 0) return true;
    return argc > 1 && argv[1][0] != '-';   // erazer-control <command>
}

int run(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QStringList args = app.arguments().mid(1);
    if (args.isEmpty() || args[0] == "-h" || args[0] == "--help" || args[0] == "help") {
        fputs(kHelp, stdout);
        return args.isEmpty() ? 1 : 0;
    }
    if (args[0] == "--version") { puts(APP_VERSION); return 0; }

    QSettings st(QStringLiteral("erazer-control"), QStringLiteral("erazer-control"));
    bool on = st.value("light/on", true).toBool();
    int effect = qMax(0, findEffect(st.value("light/effect", "static").toString()));
    QColor color(st.value("light/color", "#1ea7ff").toString());
    bool custom = st.value("light/customColor", true).toBool();
    int pct = qBound(0, st.value("light/brightness", 100).toInt(), 100);

    const QString cmd = args.takeFirst().toLower();
    if (cmd == "list") {
        for (const FxInfo &fx : kEffects)
            printf("  %-10s %s%s\n", fx.id, fx.hint, fx.color ? "  [color]" : "");
        return 0;
    }
    if (cmd == "status") {
        printf("light: %s\neffect: %s\ncolor: %s\nbrightness: %d%%\n", on ? "on" : "off", kEffects[effect].id,
               kEffects[effect].color ? (custom ? qPrintable(color.name()) : "default") : "(effect picks its own)", pct);
        return 0;
    }
    if (cmd == "gui") {
        notifyApp("show");
        execlp("erazer-control", "erazer-control", (char *)nullptr);   // starts it if it isn't running
        return 0;
    }

    if (cmd == "save" && !on) return fail("the lights are off; turn them on first");
    if (cmd == "off") on = false;
    else if (cmd == "save") {}   // re-send the current lighting, then store it
    else if (cmd == "on") on = true;
    else if (cmd == "brightness") {
        bool ok = false;
        const int v = args.value(0).toInt(&ok);
        if (!ok || v < 0 || v > 100) return fail("brightness must be 0-100");
        pct = v;
        on = true;
    } else if (cmd == "color") {
        if (!parseColor(args.value(0), color)) return fail("unknown color '" + args.value(0) + "'");
        if (!kEffects[effect].color) return fail(QStringLiteral("'%1' picks its own colors").arg(kEffects[effect].id));
        custom = true;
        on = true;
    } else {
        const int fx = findEffect(cmd);
        if (fx < 0) return fail("unknown command or effect '" + cmd + "' (try: erazer --help)");
        effect = fx;
        on = true;
        bool gotColor = false;
        for (const QString &a : args) {
            bool isNum = false;
            const int v = a.toInt(&isNum);
            if (isNum && a.size() <= 3) {
                if (v < 0 || v > 100) return fail("brightness must be 0-100");
                pct = v;
            } else if (parseColor(a, color)) {
                gotColor = true;
            } else {
                return fail("unknown color '" + a + "'");
            }
        }
        if (gotColor) {
            if (!kEffects[effect].color)
                fprintf(stderr, "note: '%s' picks its own colors; the color is ignored\n", kEffects[effect].id);
            else custom = true;
        }
    }

    KeyboardDevice dev;
    const FxInfo &fx = kEffects[effect];
    bool ok;
    if (!on) {
        ok = dev.send(0x10);
    } else {
        ok = dev.send(0x11);   // effects only apply while the lights are on
        usleep(250000);
        const bool useColor = fx.color && custom;
        ok = ok && dev.send(fx.code, useColor ? 0x01 : 0x00, useColor ? color : QColor(0, 0, 0),
                            uint8_t(qMin(255, int(pct * 2.55))));
    }
    if (ok && cmd == "save") {
        usleep(500000);   // let the effect settle before storing it
        ok = dev.send(kSaveKeyboard);
    }
    if (!ok) return fail(dev.error());

    st.setValue("light/on", on);
    st.setValue("light/effect", fx.id);
    st.setValue("light/color", color.name());
    st.setValue("light/customColor", custom);
    st.setValue("light/brightness", pct);
    st.sync();
    notifyApp("reload");

    if (cmd == "save") printf("saved to the keyboard: ");
    if (!on) puts("off");
    else if (fx.color && custom) printf("%s %s @ %d%%\n", fx.id, qPrintable(color.name()), pct);
    else printf("%s @ %d%%\n", fx.id, pct);
    return 0;
}

}   // namespace Cli
