#pragma once
#include <QString>
#include <QVector>

// Tiny compiled-in translation table: no .qm files to load or ship.
// English source strings are the keys.
namespace I18n {

struct Language {
    const char *code;     // "en", "tr", ...
    const char *native;   // name shown in the language picker
};
QVector<Language> languages();

// "" = follow the system locale.
void setLanguage(const QString &code);
QString current();             // effective code, e.g. "tr"
bool rightToLeft();
QString tr(const char *english);

}   // namespace I18n
