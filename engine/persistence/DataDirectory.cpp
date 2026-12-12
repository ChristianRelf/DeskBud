#include "persistence/DataDirectory.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QStandardPaths>

namespace deskbud {

using namespace Qt::StringLiterals;

DataDirectory DataDirectory::locate()
{
    const QString custom = qEnvironmentVariable("DESKBUD_DATA_DIR");
    return {custom.isEmpty() ? QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) : QDir(custom).absolutePath()};
}

QString DataDirectory::characters() const { return path + u"/characters"_s; }
QString DataDirectory::staging() const { return path + u"/staging"_s; }

QStringList DataDirectory::characterSearchPath() const
{
    const QString program = QCoreApplication::applicationDirPath();
    return {characters(), program + u"/resources/characters"_s, program + u"/../share/deskbud/characters"_s};
}

QString DataDirectory::socketName(const QString& purpose) const
{
    const QByteArray hash = QCryptographicHash::hash(path.toUtf8(), QCryptographicHash::Sha1).toHex().left(12);
    return u"deskbud-%1-%2"_s.arg(QString::fromLatin1(hash), purpose);
}

} // namespace deskbud
