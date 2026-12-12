#include "persistence/DataDirectory.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QStandardPaths>

namespace deskbud {

using namespace Qt::StringLiterals;

namespace {

// Where installers and the build put the content that comes with DeskBud.
QStringList shipped(const QString& kind)
{
    const QString program = QCoreApplication::applicationDirPath();
    return {program + u"/resources/"_s + kind, program + u"/../share/deskbud/"_s + kind};
}

} // namespace

DataDirectory DataDirectory::locate()
{
    const QString custom = qEnvironmentVariable("DESKBUD_DATA_DIR");
    return {custom.isEmpty() ? QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) : QDir(custom).absolutePath()};
}

QString DataDirectory::characters() const { return path + u"/characters"_s; }
QString DataDirectory::staging() const { return path + u"/staging"_s; }

QString DataDirectory::animations() const { return path + u"/animations"_s; }
QStringList DataDirectory::characterSearchPath() const { return QStringList(characters()) + shipped(u"characters"_s); }
QStringList DataDirectory::animationSearchPath() const { return QStringList(animations()) + shipped(u"animations"_s); }

QString DataDirectory::socketName(const QString& purpose) const
{
    const QByteArray hash = QCryptographicHash::hash(path.toUtf8(), QCryptographicHash::Sha1).toHex().left(12);
    return u"deskbud-%1-%2"_s.arg(QString::fromLatin1(hash), purpose);
}

} // namespace deskbud
