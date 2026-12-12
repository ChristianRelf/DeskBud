#include "core/Log.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QMutex>

#include <cstdio>
#include <memory>

namespace deskbud {

Q_LOGGING_CATEGORY(lcRuntime, "deskbud.runtime", QtInfoMsg)
Q_LOGGING_CATEGORY(lcAssets, "deskbud.assets", QtInfoMsg)
Q_LOGGING_CATEGORY(lcStorage, "deskbud.storage", QtInfoMsg)
Q_LOGGING_CATEGORY(lcPlatform, "deskbud.platform", QtInfoMsg)

namespace {

constexpr qint64 kMaxLogBytes = 1024 * 1024;

// The Qt message handler is a process-wide C callback, so its sink has to live here.
QMutex sinkMutex;
std::unique_ptr<QFile> sink;

const char* levelName(QtMsgType type)
{
    switch (type) {
    case QtDebugMsg: return "debug";
    case QtInfoMsg: return "info";
    case QtWarningMsg: return "warn";
    case QtCriticalMsg: return "error";
    case QtFatalMsg: return "fatal";
    }
    return "info";
}

void writeMessage(QtMsgType type, const QMessageLogContext& context, const QString& message)
{
    const QByteArray line = QStringLiteral("%1 [%2] %3: %4\n")
                                .arg(QDateTime::currentDateTime().toString(Qt::ISODateWithMs),
                                     QLatin1String(levelName(type)),
                                     QLatin1String(context.category ? context.category : "default"), message)
                                .toUtf8();
    const QMutexLocker lock(&sinkMutex);
    std::fwrite(line.constData(), 1, static_cast<std::size_t>(line.size()), stderr);
    if (sink) {
        sink->write(line);
        sink->flush();
    }
}

} // namespace

void installFileLogging(const QString& directory)
{
    QDir().mkpath(directory);
    const QString path = directory + QStringLiteral("/deskbud.log");
    if (QFileInfo(path).size() > kMaxLogBytes) {
        QFile::remove(path + QStringLiteral(".1"));
        QFile::rename(path, path + QStringLiteral(".1"));
    }
    auto file = std::make_unique<QFile>(path);
    if (file->open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
        const QMutexLocker lock(&sinkMutex);
        sink = std::move(file);
    }
    qInstallMessageHandler(writeMessage);
}

} // namespace deskbud
