#pragma once

#include <QJsonObject>
#include <QLocalServer>
#include <QLocalSocket>
#include <QObject>

#include <vector>

namespace deskbud {

// Exchanges JSON objects, one per line, over a local socket.
class JsonChannel : public QObject {
    Q_OBJECT
public:
    static constexpr qint64 kMaxMessageBytes = 1024 * 1024;

    explicit JsonChannel(QLocalSocket* socket, QObject* parent = nullptr); // Takes ownership of the socket.

    void send(const QJsonObject& message);
    void close() { m_socket->disconnectFromServer(); }
    [[nodiscard]] bool isOpen() const { return m_socket->state() == QLocalSocket::ConnectedState; }
    // Delivers pending messages before the process exits.
    void flush();

Q_SIGNALS:
    void received(const QJsonObject& message);
    void closed();

private:
    void read();

    QLocalSocket* m_socket;
};

// Accepts channels from other processes of the same user.
class JsonChannelServer : public QObject {
    Q_OBJECT
public:
    explicit JsonChannelServer(QObject* parent = nullptr);

    bool listen(const QString& name);
    void broadcast(const QJsonObject& message);
    void flush();
    [[nodiscard]] bool hasClients() const { return !m_channels.empty(); }

Q_SIGNALS:
    void connected(JsonChannel* channel);
    void received(JsonChannel* channel, const QJsonObject& message);

private:
    static constexpr std::size_t kMaxClients = 8;

    void accept();

    QLocalServer m_server;
    std::vector<JsonChannel*> m_channels; // Children of this object.
};

} // namespace deskbud
