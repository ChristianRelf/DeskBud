#include "ipc/JsonChannel.h"

#include "core/Log.h"

#include <QJsonDocument>

namespace deskbud {

JsonChannel::JsonChannel(QLocalSocket* socket, QObject* parent) : QObject(parent), m_socket(socket)
{
    m_socket->setParent(this);
    connect(m_socket, &QLocalSocket::readyRead, this, &JsonChannel::read);
    connect(m_socket, &QLocalSocket::disconnected, this, &JsonChannel::closed);
}

void JsonChannel::send(const QJsonObject& message)
{
    if (isOpen()) m_socket->write(QJsonDocument(message).toJson(QJsonDocument::Compact) + '\n');
}

void JsonChannel::flush()
{
    while (isOpen() && m_socket->bytesToWrite() > 0 && m_socket->waitForBytesWritten(200)) { }
}

void JsonChannel::read()
{
    while (m_socket->canReadLine()) {
        const QJsonDocument document = QJsonDocument::fromJson(m_socket->readLine(kMaxMessageBytes));
        if (!document.isObject()) {
            qCWarning(lcRuntime) << "Closing a local connection that sent an invalid message";
            m_socket->abort();
            return;
        }
        Q_EMIT received(document.object());
    }
    if (m_socket->bytesAvailable() > kMaxMessageBytes) m_socket->abort();
}

JsonChannelServer::JsonChannelServer(QObject* parent) : QObject(parent)
{
    m_server.setSocketOptions(QLocalServer::UserAccessOption);
    connect(&m_server, &QLocalServer::newConnection, this, &JsonChannelServer::accept);
}

bool JsonChannelServer::listen(const QString& name)
{
    QLocalServer::removeServer(name); // The caller is the single instance, so a leftover is from a crash.
    if (m_server.listen(name)) return true;
    qCWarning(lcRuntime).noquote() << "Local connection unavailable:" << m_server.errorString();
    return false;
}

void JsonChannelServer::accept()
{
    while (QLocalSocket* socket = m_server.nextPendingConnection()) {
        if (m_channels.size() >= kMaxClients) {
            socket->abort();
            socket->deleteLater();
            continue;
        }
        auto* channel = new JsonChannel(socket, this);
        m_channels.push_back(channel);
        connect(channel, &JsonChannel::received, this, [this, channel](const QJsonObject& message) { Q_EMIT received(channel, message); });
        connect(channel, &JsonChannel::closed, this, [this, channel] {
            std::erase(m_channels, channel);
            channel->deleteLater();
        });
        Q_EMIT connected(channel);
    }
}

void JsonChannelServer::broadcast(const QJsonObject& message)
{
    for (JsonChannel* channel : m_channels) channel->send(message);
}

void JsonChannelServer::flush()
{
    for (JsonChannel* channel : m_channels) channel->flush();
}

} // namespace deskbud
