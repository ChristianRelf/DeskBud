#include "RuntimeLink.h"

#include <QCoreApplication>
#include <QDir>
#include <QJsonArray>
#include <QProcess>

namespace deskbud {

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

namespace {

constexpr int kProtocolVersion = 1;
const QStringList kBudRoles{u"id"_s, u"character"_s, u"name"_s, u"scale"_s, u"energy"_s, u"affection"_s, u"emotion"_s, u"asleep"_s, u"paused"_s};

QString runtimeProgram()
{
#ifdef Q_OS_WIN
    return QDir(QCoreApplication::applicationDirPath()).filePath(u"DeskBud.exe"_s);
#else
    return QDir(QCoreApplication::applicationDirPath()).filePath(u"DeskBud"_s);
#endif
}

} // namespace

// --- Active Buds ----------------------------------------------------------------------------------

void ActiveBudsModel::update(const QList<QVariantMap>& buds)
{
    const auto idOf = [](const QVariantMap& bud) { return bud.value(u"id"_s); };
    if (buds == m_buds) return;
    const qsizetype before = m_buds.size();
    for (qsizetype i = m_buds.size() - 1; i >= 0; --i) {
        if (std::ranges::find(buds, idOf(m_buds[i]), idOf) != buds.end()) continue;
        beginRemoveRows({}, static_cast<int>(i), static_cast<int>(i));
        m_buds.removeAt(i);
        endRemoveRows();
    }
    // The runtime only ever appends, so whatever remains is in the same order.
    for (qsizetype i = 0; i < buds.size(); ++i) {
        if (i >= m_buds.size()) {
            beginInsertRows({}, static_cast<int>(i), static_cast<int>(i));
            m_buds.append(buds[i]);
            endInsertRows();
        } else if (m_buds[i] != buds[i]) {
            m_buds[i] = buds[i];
            Q_EMIT dataChanged(index(static_cast<int>(i)), index(static_cast<int>(i)));
        }
    }
    if (m_buds.size() != before) Q_EMIT countChanged();
    ++m_revision;
    Q_EMIT revised();
}

QVariantMap ActiveBudsModel::find(const QString& budId) const
{
    const auto it = std::ranges::find_if(m_buds, [&](const QVariantMap& b) { return b.value(u"id"_s) == budId; });
    return it != m_buds.end() ? *it : m_buds.value(0);
}

int ActiveBudsModel::countOf(const QString& characterId) const
{
    return static_cast<int>(std::ranges::count_if(m_buds, [&](const QVariantMap& b) { return b.value(u"character"_s) == characterId; }));
}

QVariant ActiveBudsModel::data(const QModelIndex& index, int role) const
{
    const int field = role - Qt::UserRole;
    if (!index.isValid() || index.row() >= count() || field < 0 || field >= kBudRoles.size()) return {};
    return m_buds[index.row()].value(kBudRoles[field]);
}

QHash<int, QByteArray> ActiveBudsModel::roleNames() const
{
    QHash<int, QByteArray> names;
    // "id" is reserved in QML, so roles are prefixed: budId, budName and so on.
    for (int i = 0; i < kBudRoles.size(); ++i) names.insert(Qt::UserRole + i, "bud" + kBudRoles[i].left(1).toUpper().toLatin1() + kBudRoles[i].mid(1).toLatin1());
    return names;
}

// --- Link -----------------------------------------------------------------------------------------

RuntimeLink::RuntimeLink(QString socketName, QObject* parent) : QObject(parent), m_socketName(std::move(socketName))
{
    m_retry.setInterval(kReconnectMs);
    connect(&m_retry, &QTimer::timeout, this, &RuntimeLink::connectToRuntime);
    m_retry.start();

    m_startTimeout.setSingleShot(true);
    m_startTimeout.setInterval(10s);
    connect(&m_startTimeout, &QTimer::timeout, this, [this] {
        m_starting = false;
        Q_EMIT connectedChanged();
        if (!isConnected()) Q_EMIT problem(tr("Your Buds did not start"), tr("DeskBud is not answering. Its log file may explain why."));
    });
    connectToRuntime();
}

void RuntimeLink::connectToRuntime()
{
    if (m_channel) return;
    auto* socket = new QLocalSocket;
    m_channel = new JsonChannel(socket, this);
    connect(socket, &QLocalSocket::connected, this, [this] { m_channel->send({{u"type"_s, u"hello"_s}, {u"protocol"_s, kProtocolVersion}}); });
    connect(socket, &QLocalSocket::errorOccurred, this, [this, channel = m_channel] { if (channel == m_channel) disconnected(); });
    connect(m_channel, &JsonChannel::received, this, &RuntimeLink::receive);
    connect(m_channel, &JsonChannel::closed, this, &RuntimeLink::disconnected);
    socket->connectToServer(m_socketName);
}

void RuntimeLink::disconnected()
{
    if (!m_channel) return;
    m_channel->deleteLater();
    m_channel = nullptr;
    m_retry.start();
    if (!isConnected()) return;
    m_state = {};
    m_buds.update({});
    Q_EMIT stateChanged();
    Q_EMIT connectedChanged();
}

void RuntimeLink::startRuntime()
{
    if (isConnected() || m_starting) return;
    m_starting = QProcess::startDetached(runtimeProgram(), {u"--startup"_s});
    if (m_starting) m_startTimeout.start();
    else Q_EMIT problem(tr("Your Buds did not start"), tr("%1 could not be opened.").arg(QDir::toNativeSeparators(runtimeProgram())));
    Q_EMIT connectedChanged();
}

void RuntimeLink::receive(const QJsonObject& message)
{
    const QString type = message.value("type"_L1).toString();
    if (type == u"state") {
        const bool wasConnected = isConnected();
        m_state = message;
        QList<QVariantMap> buds;
        for (const QJsonValue& bud : message.value("buds"_L1).toArray()) {
            QVariantMap row = bud.toObject().toVariantMap();
            if (row.value(u"emotion"_s).toString() == u"neutral") row[u"emotion"_s] = tr("calm");
            buds.append(row);
        }
        m_buds.update(buds);
        Q_EMIT stateChanged();
        if (!wasConnected) {
            m_retry.stop();
            m_startTimeout.stop();
            m_starting = false;
            Q_EMIT connectedChanged();
        }
    } else if (type == u"problem") {
        Q_EMIT problem(message.value("title"_L1).toString(), message.value("message"_L1).toString());
    } else if (type == u"exiting") {
        Q_EMIT runtimeExited();
    } else if (type == u"incompatible") {
        m_retry.stop();
        Q_EMIT problem(tr("Please restart DeskBud"), tr("The running companion belongs to a different version of DeskBud."));
    }
}

void RuntimeLink::command(const QString& name, const QVariantMap& arguments)
{
    if (!isConnected()) return;
    QJsonObject message = QJsonObject::fromVariantMap(arguments);
    message.insert("type"_L1, u"command"_s);
    message.insert("name"_L1, name);
    m_channel->send(message);
}

void RuntimeLink::setSetting(const QString& key, const QVariant& value) { command(u"setting"_s, {{u"key"_s, key}, {u"value"_s, value}}); }

} // namespace deskbud
