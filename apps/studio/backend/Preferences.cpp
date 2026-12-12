#include "Preferences.h"

#include <QDesktopServices>
#include <QDir>
#include <QGuiApplication>
#include <QStyleHints>
#include <QUrl>

namespace deskbud {

using namespace Qt::StringLiterals;

namespace {

void applyScheme(const QString& theme)
{
    // Also decides the colour of the native title bar.
    QGuiApplication::styleHints()->setColorScheme(theme == u"light"  ? Qt::ColorScheme::Light
                                                  : theme == u"dark" ? Qt::ColorScheme::Dark
                                                                     : Qt::ColorScheme::Unknown);
}

} // namespace

Preferences::Preferences(const QString& dataPath, QObject* parent)
    : QObject(parent), m_dataPath(QDir::toNativeSeparators(dataPath)), m_store(dataPath + u"/studio.ini"_s, QSettings::IniFormat)
{
    applyScheme(theme());
}

QString Preferences::theme() const { return m_store.value(u"appearance/theme"_s, u"dark"_s).toString(); }

void Preferences::setTheme(const QString& theme)
{
    if (theme == this->theme()) return;
    m_store.setValue(u"appearance/theme"_s, theme);
    applyScheme(theme);
    Q_EMIT changed();
}

QColor Preferences::accent() const
{
    const QColor stored(m_store.value(u"appearance/accent"_s).toString());
    return stored.isValid() ? stored : QColor(0xA7, 0x8B, 0xFA);
}

void Preferences::setAccent(const QColor& accent)
{
    if (accent == this->accent()) return;
    m_store.setValue(u"appearance/accent"_s, accent.name());
    Q_EMIT changed();
}

void Preferences::store(const QString& key, const QVariant& value)
{
    if (m_store.value(key) == value) return;
    m_store.setValue(key, value);
    Q_EMIT changed();
}

void Preferences::openDataFolder() const { QDesktopServices::openUrl(QUrl::fromLocalFile(m_dataPath)); }

} // namespace deskbud
