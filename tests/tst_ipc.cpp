#include "ipc/JsonChannel.h"

#include <QSignalSpy>
#include <QTest>
#include <QUuid>

using namespace deskbud;
using namespace Qt::StringLiterals;

class IpcTest : public QObject {
    Q_OBJECT

    QString m_name;
    std::unique_ptr<JsonChannelServer> m_server;

    QLocalSocket* connectSocket()
    {
        auto* socket = new QLocalSocket;
        socket->connectToServer(m_name);
        return socket->waitForConnected(2000) ? socket : nullptr;
    }

private Q_SLOTS:
    void init()
    {
        m_name = u"deskbud-test-"_s + QUuid::createUuid().toString(QUuid::WithoutBraces);
        m_server = std::make_unique<JsonChannelServer>();
        QVERIFY(m_server->listen(m_name));
    }
    void cleanup() { m_server.reset(); }

    void messagesTravelBothWays()
    {
        QSignalSpy arrived(m_server.get(), &JsonChannelServer::received);
        JsonChannel client(connectSocket());
        QSignalSpy answers(&client, &JsonChannel::received);
        client.send({{u"type"_s, u"hello"_s}, {u"text"_s, u"line one\nline two ✨"_s}});
        client.send({{u"type"_s, u"second"_s}});
        QTRY_COMPARE(arrived.count(), 2);
        QCOMPARE(arrived.at(0).at(1).toJsonObject()["text"_L1].toString(), u"line one\nline two ✨"_s);
        m_server->broadcast({{u"type"_s, u"state"_s}});
        QTRY_COMPARE(answers.count(), 1);
        QCOMPARE(answers.at(0).at(0).toJsonObject()["type"_L1].toString(), u"state"_s);
    }

    void unusableInputNeverArrives_data()
    {
        QTest::addColumn<QByteArray>("bytes");
        QTest::newRow("not json") << QByteArray("hello there\n");
        QTest::newRow("not an object") << QByteArray("[1,2,3]\n");
        QTest::newRow("endless line") << QByteArray(JsonChannel::kMaxMessageBytes + 4096, 'x');
    }
    void unusableInputNeverArrives()
    {
        QFETCH(QByteArray, bytes);
        QSignalSpy arrived(m_server.get(), &JsonChannelServer::received);
        std::unique_ptr<QLocalSocket> socket(connectSocket());
        QVERIFY(socket);
        socket->write(bytes);
        socket->flush();
        QTest::qWait(300);
        QCOMPARE(arrived.count(), 0);

        // Others are still served.
        JsonChannel client(connectSocket());
        client.send({{u"type"_s, u"hello"_s}});
        QTRY_COMPARE(arrived.count(), 1);
    }
};

QTEST_GUILESS_MAIN(IpcTest)
#include "tst_ipc.moc"
