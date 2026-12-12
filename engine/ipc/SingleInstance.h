#pragma once

#include <QLocalServer>
#include <QObject>
#include <QStringList>

namespace deskbud {

// Keeps one runtime per user and lets later launches pass commands to it.
class SingleInstance : public QObject {
    Q_OBJECT
public:
    explicit SingleInstance(const QString& name, QObject* parent = nullptr);

    // True when this process is the first; otherwise `commands` were delivered to the running one.
    [[nodiscard]] bool claim(const QStringList& commands);

Q_SIGNALS:
    void commandReceived(const QString& command);

private:
    void accept();

    QString m_name;
    QLocalServer m_server;
};

} // namespace deskbud
