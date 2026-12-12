#pragma once

#include "RuntimeController.h"
#include "ipc/JsonChannel.h"

namespace deskbud {

// Lets DeskBud Studio observe and control the runtime. State is pushed whenever it changes, and only
// while Studio is connected.
class StudioService : public QObject {
    Q_OBJECT
public:
    StudioService(RuntimeController& controller, const QString& socketName, QObject* parent = nullptr);

    // Opens Studio, or brings it forward; `page` is a page name such as "settings" or "edit:<character id>".
    void openStudio(const QString& page = {});
    [[nodiscard]] static bool isStudioInstalled();
    void announceExit(); // Closes Studio together with the runtime.

Q_SIGNALS:
    void problem(const QString& title, const QString& message);

private:
    [[nodiscard]] QJsonObject state() const;
    void publish();
    void measure();
    void handle(JsonChannel* channel, const QJsonObject& message);
    void run(const QString& command, const QJsonObject& arguments);

    RuntimeController& m_controller;
    JsonChannelServer m_server;
    QTimer m_timer;
    QJsonObject m_published;

    DesktopPlatform::ProcessUsage m_lastUsage;
    double m_lastMeasured = 0.0;
    QJsonObject m_usage;
};

} // namespace deskbud
