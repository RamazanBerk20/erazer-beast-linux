#include "kblayout.h"

#include <QFile>
#include <QLocale>
#include <QRegularExpression>
#include <QSettings>
#include <QStandardPaths>
#include <xkbcommon/xkbcommon.h>

namespace KbLayout {

QVector<QPair<QString, QString>> choices()
{
    return {{"us", "English (US)"}, {"gb", "English (UK)"}, {"tr", "Türkçe Q"}, {"tr(f)", "Türkçe F"},
            {"de", "Deutsch"}, {"fr", "Français"}, {"es", "Español"}, {"ru", "Русский"},
            {"ara", "العربية"}, {"jp", "日本語"}, {"kr", "한국어"}, {"cn", "中文"}};
}

QString detectSystemLayout()
{
    // 1. KDE keyboard settings
    QSettings kde(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/kxkbrc",
                  QSettings::IniFormat);
    QString layout = kde.value("Layout/LayoutList").toString().section(',', 0, 0).trimmed();
    QString variant = kde.value("Layout/VariantList").toString().section(',', 0, 0).trimmed();
    // 2. systemd-localed X11 keyboard
    if (layout.isEmpty()) {
        QFile f("/etc/X11/xorg.conf.d/00-keyboard.conf");
        if (f.open(QIODevice::ReadOnly)) {
            const QString s = QString::fromUtf8(f.readAll());
            const auto m = QRegularExpression(R"re(Option\s+"XkbLayout"\s+"([^",]+))re").match(s);
            if (m.hasMatch()) layout = m.captured(1);
            const auto v = QRegularExpression(R"re(Option\s+"XkbVariant"\s+"([^",]*))re").match(s);
            if (v.hasMatch()) variant = v.captured(1);
        }
    }
    // 3. guess from the locale's territory
    if (layout.isEmpty()) {
        const QString t = QLocale::territoryToCode(QLocale::system().territory()).toLower();
        static const QHash<QString, QString> map{{"tr", "tr"}, {"de", "de"}, {"at", "de"}, {"fr", "fr"},
                                                 {"es", "es"}, {"ru", "ru"}, {"gb", "gb"}, {"jp", "jp"},
                                                 {"kr", "kr"}, {"sa", "ara"}, {"eg", "ara"}};
        layout = map.value(t, "us");
    }
    return variant.isEmpty() ? layout : layout + '(' + variant + ')';
}

namespace {

struct Spec {
    double x, y, w, h;
    int code;
    const char *label;
    Glyph glyph;
};

QString deadKeyLegend(xkb_keysym_t sym)
{
    switch (sym) {
    case XKB_KEY_dead_grave: return "`";
    case XKB_KEY_dead_acute: return QStringLiteral("´");
    case XKB_KEY_dead_circumflex: return "^";
    case XKB_KEY_dead_tilde: return "~";
    case XKB_KEY_dead_diaeresis: return QStringLiteral("¨");
    case XKB_KEY_dead_cedilla: return QStringLiteral("¸");
    case XKB_KEY_dead_abovering: return QStringLiteral("°");
    case XKB_KEY_dead_caron: return QStringLiteral("ˇ");
    default: return {};
    }
}

class Xkb {
public:
    explicit Xkb(const QString &layoutSpec)
    {
        QString layout = layoutSpec, variant;
        if (const int p = layoutSpec.indexOf('('); p > 0) {
            layout = layoutSpec.left(p);
            variant = layoutSpec.mid(p + 1).chopped(1);
        }
        m_layout = layout.toLatin1();
        m_variant = variant.toLatin1();
        m_ctx = xkb_context_new(XKB_CONTEXT_NO_FLAGS);
        if (!m_ctx) return;
        xkb_rule_names names{nullptr, "pc105", m_layout.constData(), m_variant.constData(), nullptr};
        m_map = xkb_keymap_new_from_names(m_ctx, &names, XKB_KEYMAP_COMPILE_NO_FLAGS);
    }
    ~Xkb()
    {
        if (m_map) xkb_keymap_unref(m_map);
        if (m_ctx) xkb_context_unref(m_ctx);
    }
    bool ok() const { return m_map; }

    QString symText(int evcode, int level) const
    {
        const xkb_keysym_t *syms = nullptr;
        const int n = xkb_keymap_key_get_syms_by_level(m_map, xkb_keycode_t(evcode + 8), 0, level, &syms);
        if (n <= 0) return {};
        char buf[16] = {};
        if (xkb_keysym_to_utf8(syms[0], buf, sizeof buf) > 1) {
            const QString s = QString::fromUtf8(buf);
            if (!s.isEmpty() && s[0].isPrint()) return s;
        }
        return deadKeyLegend(syms[0]);
    }

    // Legend as printed on a keycap: letters in upper case (level 2 handles
    // Turkish i/İ and ı/I correctly), other keys show their base symbol.
    QString legend(int evcode) const
    {
        const QString base = symText(evcode, 0);
        if (base.size() == 1 && base[0].isLetter()) {
            const QString shifted = symText(evcode, 1);
            if (shifted.size() == 1 && shifted[0].isUpper()) return shifted;
            return base.toUpper();
        }
        return base;
    }

private:
    QByteArray m_layout, m_variant;
    xkb_context *m_ctx = nullptr;
    xkb_keymap *m_map = nullptr;
};

}   // namespace

Layout build(const QString &requested)
{
    Layout out;
    out.name = requested.isEmpty() ? detectSystemLayout() : requested;
    const bool ansi = out.name == "us" || out.name.startsWith("us(") || out.name == "kr" || out.name == "cn";
    using G = Glyph;
    QVector<Spec> s;
    auto row = [&s](double y, double h, std::initializer_list<Spec> keys) {
        double x = 0;
        for (Spec k : keys) {
            if (k.code == -2) { x += k.w; continue; }   // spacer
            k.x = x; k.y = y; k.h = h;
            s.push_back(k);
            x += k.w;
        }
    };
    const Spec gap{0, 0, 0.25, 0, -2, nullptr, G::None};
    // F-row: 20 slightly narrower keys across the full 19.25u width
    const double kF = 19.25 / 20;
    row(0, 0.75, {{0, 0, kF, 0, 1, "Esc", G::None}, {0, 0, kF, 0, 59, "F1", G::None}, {0, 0, kF, 0, 60, "F2", G::None},
                  {0, 0, kF, 0, 61, "F3", G::None}, {0, 0, kF, 0, 62, "F4", G::None}, {0, 0, kF, 0, 63, "F5", G::None},
                  {0, 0, kF, 0, 64, "F6", G::None}, {0, 0, kF, 0, 65, "F7", G::None}, {0, 0, kF, 0, 66, "F8", G::None},
                  {0, 0, kF, 0, 67, "F9", G::None}, {0, 0, kF, 0, 68, "F10", G::None}, {0, 0, kF, 0, 87, "F11", G::None},
                  {0, 0, kF, 0, 88, "F12", G::None}, {0, 0, kF, 0, 99, "Prt", G::None}, {0, 0, kF, 0, 110, "Ins", G::None},
                  {0, 0, kF, 0, 111, "Del", G::None}, {0, 0, kF, 0, 102, "Home", G::None}, {0, 0, kF, 0, 107, "End", G::None},
                  {0, 0, kF, 0, 104, "PgUp", G::None}, {0, 0, kF, 0, 109, "PgDn", G::None}});
    const double r1 = 1.0, r2 = 2.0, r3 = 3.0, r4 = 4.0, r5 = 5.0;
    row(r1, 1, {{0, 0, 1, 0, 41, nullptr, G::None}, {0, 0, 1, 0, 2, nullptr, G::None}, {0, 0, 1, 0, 3, nullptr, G::None},
                {0, 0, 1, 0, 4, nullptr, G::None}, {0, 0, 1, 0, 5, nullptr, G::None}, {0, 0, 1, 0, 6, nullptr, G::None},
                {0, 0, 1, 0, 7, nullptr, G::None}, {0, 0, 1, 0, 8, nullptr, G::None}, {0, 0, 1, 0, 9, nullptr, G::None},
                {0, 0, 1, 0, 10, nullptr, G::None}, {0, 0, 1, 0, 11, nullptr, G::None}, {0, 0, 1, 0, 12, nullptr, G::None},
                {0, 0, 1, 0, 13, nullptr, G::None}, {0, 0, 2, 0, 14, nullptr, G::Backspace}, gap,
                {0, 0, 1, 0, 69, "Num", G::None}, {0, 0, 1, 0, 98, "/", G::None}, {0, 0, 1, 0, 55, "*", G::None},
                {0, 0, 1, 0, 74, "-", G::None}});
    // Row 2: in ISO the Enter key starts here (added below as an L-shape)
    if (ansi)
        row(r2, 1, {{0, 0, 1.5, 0, 15, nullptr, G::Tab}, {0, 0, 1, 0, 16, nullptr, G::None}, {0, 0, 1, 0, 17, nullptr, G::None},
                    {0, 0, 1, 0, 18, nullptr, G::None}, {0, 0, 1, 0, 19, nullptr, G::None}, {0, 0, 1, 0, 20, nullptr, G::None},
                    {0, 0, 1, 0, 21, nullptr, G::None}, {0, 0, 1, 0, 22, nullptr, G::None}, {0, 0, 1, 0, 23, nullptr, G::None},
                    {0, 0, 1, 0, 24, nullptr, G::None}, {0, 0, 1, 0, 25, nullptr, G::None}, {0, 0, 1, 0, 26, nullptr, G::None},
                    {0, 0, 1, 0, 27, nullptr, G::None}, {0, 0, 1.5, 0, 43, nullptr, G::None}, gap,
                    {0, 0, 1, 0, 71, "7", G::None}, {0, 0, 1, 0, 72, "8", G::None}, {0, 0, 1, 0, 73, "9", G::None}});
    else
        row(r2, 1, {{0, 0, 1.5, 0, 15, nullptr, G::Tab}, {0, 0, 1, 0, 16, nullptr, G::None}, {0, 0, 1, 0, 17, nullptr, G::None},
                    {0, 0, 1, 0, 18, nullptr, G::None}, {0, 0, 1, 0, 19, nullptr, G::None}, {0, 0, 1, 0, 20, nullptr, G::None},
                    {0, 0, 1, 0, 21, nullptr, G::None}, {0, 0, 1, 0, 22, nullptr, G::None}, {0, 0, 1, 0, 23, nullptr, G::None},
                    {0, 0, 1, 0, 24, nullptr, G::None}, {0, 0, 1, 0, 25, nullptr, G::None}, {0, 0, 1, 0, 26, nullptr, G::None},
                    {0, 0, 1, 0, 27, nullptr, G::None}, {0, 0, 1.5, 0, -2, nullptr, G::None}, gap,
                    {0, 0, 1, 0, 71, "7", G::None}, {0, 0, 1, 0, 72, "8", G::None}, {0, 0, 1, 0, 73, "9", G::None}});
    if (ansi)
        row(r3, 1, {{0, 0, 1.75, 0, 58, nullptr, G::Caps}, {0, 0, 1, 0, 30, nullptr, G::None}, {0, 0, 1, 0, 31, nullptr, G::None},
                    {0, 0, 1, 0, 32, nullptr, G::None}, {0, 0, 1, 0, 33, nullptr, G::None}, {0, 0, 1, 0, 34, nullptr, G::None},
                    {0, 0, 1, 0, 35, nullptr, G::None}, {0, 0, 1, 0, 36, nullptr, G::None}, {0, 0, 1, 0, 37, nullptr, G::None},
                    {0, 0, 1, 0, 38, nullptr, G::None}, {0, 0, 1, 0, 39, nullptr, G::None}, {0, 0, 1, 0, 40, nullptr, G::None},
                    {0, 0, 2.25, 0, 28, nullptr, G::Enter}, gap,
                    {0, 0, 1, 0, 75, "4", G::None}, {0, 0, 1, 0, 76, "5", G::None}, {0, 0, 1, 0, 77, "6", G::None}});
    else
        row(r3, 1, {{0, 0, 1.75, 0, 58, nullptr, G::Caps}, {0, 0, 1, 0, 30, nullptr, G::None}, {0, 0, 1, 0, 31, nullptr, G::None},
                    {0, 0, 1, 0, 32, nullptr, G::None}, {0, 0, 1, 0, 33, nullptr, G::None}, {0, 0, 1, 0, 34, nullptr, G::None},
                    {0, 0, 1, 0, 35, nullptr, G::None}, {0, 0, 1, 0, 36, nullptr, G::None}, {0, 0, 1, 0, 37, nullptr, G::None},
                    {0, 0, 1, 0, 38, nullptr, G::None}, {0, 0, 1, 0, 39, nullptr, G::None}, {0, 0, 1, 0, 40, nullptr, G::None},
                    {0, 0, 1, 0, 43, nullptr, G::None}, {0, 0, 1.25, 0, -2, nullptr, G::None}, gap,
                    {0, 0, 1, 0, 75, "4", G::None}, {0, 0, 1, 0, 76, "5", G::None}, {0, 0, 1, 0, 77, "6", G::None}});
    if (ansi)
        row(r4, 1, {{0, 0, 2.25, 0, 42, nullptr, G::Shift}, {0, 0, 1, 0, 44, nullptr, G::None}, {0, 0, 1, 0, 45, nullptr, G::None},
                    {0, 0, 1, 0, 46, nullptr, G::None}, {0, 0, 1, 0, 47, nullptr, G::None}, {0, 0, 1, 0, 48, nullptr, G::None},
                    {0, 0, 1, 0, 49, nullptr, G::None}, {0, 0, 1, 0, 50, nullptr, G::None}, {0, 0, 1, 0, 51, nullptr, G::None},
                    {0, 0, 1, 0, 52, nullptr, G::None}, {0, 0, 1, 0, 53, nullptr, G::None}, {0, 0, 1.75, 0, 54, nullptr, G::Shift},
                    {0, 0, 1, 0, 103, nullptr, G::Up}, gap,
                    {0, 0, 1, 0, 79, "1", G::None}, {0, 0, 1, 0, 80, "2", G::None}, {0, 0, 1, 0, 81, "3", G::None}});
    else
        row(r4, 1, {{0, 0, 1.25, 0, 42, nullptr, G::Shift}, {0, 0, 1, 0, 86, nullptr, G::None}, {0, 0, 1, 0, 44, nullptr, G::None},
                    {0, 0, 1, 0, 45, nullptr, G::None}, {0, 0, 1, 0, 46, nullptr, G::None}, {0, 0, 1, 0, 47, nullptr, G::None},
                    {0, 0, 1, 0, 48, nullptr, G::None}, {0, 0, 1, 0, 49, nullptr, G::None}, {0, 0, 1, 0, 50, nullptr, G::None},
                    {0, 0, 1, 0, 51, nullptr, G::None}, {0, 0, 1, 0, 52, nullptr, G::None}, {0, 0, 1, 0, 53, nullptr, G::None},
                    {0, 0, 1.75, 0, 54, nullptr, G::Shift}, {0, 0, 1, 0, 103, nullptr, G::Up}, gap,
                    {0, 0, 1, 0, 79, "1", G::None}, {0, 0, 1, 0, 80, "2", G::None}, {0, 0, 1, 0, 81, "3", G::None}});
    row(r5, 1, {{0, 0, 1.25, 0, 29, "Ctrl", G::None}, {0, 0, 1, 0, -1, "Fn", G::None}, {0, 0, 1.25, 0, 125, "Win", G::None},
                {0, 0, 1.25, 0, 56, "Alt", G::None}, {0, 0, 4.25, 0, 57, "", G::None}, {0, 0, 1, 0, 100, "AltGr", G::None},
                {0, 0, 1, 0, 97, "Ctrl", G::None}, {0, 0, 1, 0, -2, nullptr, G::None},
                {0, 0, 1, 0, 105, nullptr, G::Left}, {0, 0, 1, 0, 108, nullptr, G::Down}, {0, 0, 1, 0, 106, nullptr, G::Right},
                gap, {0, 0, 2, 0, 82, "0", G::None}, {0, 0, 1, 0, 83, ".", G::None}});

    // Numpad + / Enter span two rows; numpad column x = 15.25 + 3
    const double npX = 15.25 + 3;
    s.push_back({npX, r2, 1, 2, 78, "+", G::None});
    s.push_back({npX, r4, 1, 2, 96, nullptr, G::Enter});

    const double gapIn = 0.12;
    Xkb xkb(out.name);
    for (const Spec &k : s) {
        Key key;
        key.box = QRectF(k.x + gapIn / 2, k.y + gapIn / 2, k.w - gapIn, k.h - gapIn);
        key.shape.addRoundedRect(key.box, 0.1, 0.1);
        key.evcode = k.code;
        key.glyph = k.glyph;
        if (k.label) key.label = QString::fromUtf8(k.label);
        else if (k.glyph == G::None && xkb.ok()) key.label = xkb.legend(k.code);
        out.keys.push_back(key);
    }
    if (!ansi) {   // ISO Enter: 1.5u on row 2, 1.25u on row 3, joined into an L-shape
        Key enter;
        const double right = 15.0 - gapIn / 2;
        QPainterPath top, bottom;
        top.addRoundedRect(QRectF(13.5 + gapIn / 2, r2 + gapIn / 2, right - 13.5 - gapIn / 2, 1 - gapIn), 0.1, 0.1);
        bottom.addRoundedRect(QRectF(13.75 + gapIn / 2, r2 + 0.5, right - 13.75 - gapIn / 2, 1.5 - gapIn / 2), 0.1, 0.1);
        enter.shape = top.united(bottom).simplified();
        enter.box = enter.shape.boundingRect();
        enter.evcode = 28;
        enter.glyph = G::Enter;
        out.keys.push_back(enter);
    }
    out.width = npX + 1;
    out.height = 6.0;
    for (Key &k : out.keys) {
        k.u = k.box.center().x() / out.width;
        k.v = k.box.center().y() / out.height;
    }
    return out;
}

}   // namespace KbLayout
