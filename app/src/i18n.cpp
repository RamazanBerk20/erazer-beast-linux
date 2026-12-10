#include "i18n.h"

#include <QHash>
#include <QLocale>

namespace I18n {
namespace {

// Column order of translations.inc
const char *const kCodes[] = {"tr", "es", "fr", "de", "ru", "ar", "zh", "ja", "ko"};
constexpr int kCount = 9;

struct Entry {
    const char *en;
    const char *t[kCount];
};

const Entry kTable[] = {
#include "translations.inc"
};

int g_column = -1;   // -1 = English
QString g_code = QStringLiteral("en");

const QHash<QByteArray, int> &index()
{
    static const QHash<QByteArray, int> idx = [] {
        QHash<QByteArray, int> h;
        for (int i = 0; i < int(sizeof kTable / sizeof kTable[0]); ++i) h.insert(QByteArray(kTable[i].en), i);
        return h;
    }();
    return idx;
}

}   // namespace

QVector<Language> languages()
{
    return {{"en", "English"}, {"tr", "Türkçe"}, {"es", "Español"}, {"fr", "Français"}, {"de", "Deutsch"},
            {"ru", "Русский"}, {"ar", "العربية"}, {"zh", "中文"}, {"ja", "日本語"}, {"ko", "한국어"}};
}

void setLanguage(const QString &code)
{
    QString c = code.isEmpty() ? QLocale::system().name().left(2) : code;
    g_column = -1;
    g_code = QStringLiteral("en");
    for (int i = 0; i < kCount; ++i)
        if (c == QLatin1String(kCodes[i])) { g_column = i; g_code = c; }
}

QString current() { return g_code; }
bool rightToLeft() { return g_code == QLatin1String("ar"); }

QString tr(const char *english)
{
    if (g_column >= 0) {
        const auto it = index().constFind(QByteArray::fromRawData(english, int(qstrlen(english))));
        if (it != index().constEnd()) {
            const char *t = kTable[*it].t[g_column];
            if (t && *t) return QString::fromUtf8(t);
        }
    }
    return QString::fromUtf8(english);
}

}   // namespace I18n
