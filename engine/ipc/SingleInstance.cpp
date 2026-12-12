#include "ipc/SingleInstance.h"

#include "core/Log.h"

#include <QLocalSocket>
#include <QTimer>

namespace deskbud {

using namespace Qt::StringLiterals;

namespace {
constexpr int kTimeoutMs = 1500;
constexpr qint64 kMaxMessageBytes = 4096;
}

SingleInstance::SingleInstance(const QString& name, QObject* parent) : QObject(parent), m_name(name)
{
    // Other users on the machine must not be able to send commands.
    m_server.setSocketOptions(QLocalServer::UserAccessOption);
    connect(&m_server, &QLocalServer::newConnection, this, &SingleInstance::accept);
}

bool SingleInstance::claim(const QStringList& commands)
{
    QLocalSocket socket;
    socket.connectToServer(m_name);
    if (socket.waitForConnected(kTimeoutMs)) {
        socket.write(commands.join(u'\n').toUtf8() + '\n');
        socket.waitForBytesWritten(kTimeoutMs);
        socket.disconnectFromServer();
        if (socket.state() != QLocalSocket::UnconnectedState) socket.waitForDisconnected(kTimeoutMs);
        return false;
    }
    // Nobody answered, so any leftover socket file belongs to a crashed process.
    QLocalServer::removeServer(m_name);
    if (!m_server.listen(m_name)) qCWarning(lcRuntime).noquote() << "Single instance server:" << m_server.errorString();
    return true;
}

void SingleInstance::accept()
{
    while (QLocalSocket* socket = m_server.nextPendingConnection()) {
        connect(socket, &QLocalSocket::disconnected, socket, &QObject::deleteLater);
        QTimer::singleShot(kTimeoutMs, socket, &QLocalSocket::abort);
        const auto read = [this, socket] {
            if (socket->bytesAvailable() > kMaxMessageBytes) {
                socket->abort();
                return;
            }
            while (socket->canReadLine()) {
                const QString command = QString::fromUtf8(socket->readLine()).trimmed();
                if (!command.isEmpty()) Q_EMIT commandReceived(command);
            }
        };
        connect(socket, &QLocalSocket::readyRead, this, read);
        read();
    }
}

} // namespace deskbud
