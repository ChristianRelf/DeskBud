#include "StudioService.h"

#include "core/Clock.h"
#include "core/Log.h"

#include <QCoreApplication>
#include <QDir>
#include <QJsonArray>
#include <QProcess>
#include <QThread>

namespace deskbud {

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

namespace {

constexpr int kProtocolVersion = 1;
constexpr double kMeasureInterval = 2.0;

QString studioProgram()
{
#ifdef Q_OS_WIN
    return QDir(QCoreApplication::applicationDirPath()).filePath(u"DeskBudStudio.exe"_s);
#else
    return QDir(QCoreApplication::applicationDirPath()).filePath(u"DeskBudStudio"_s);
#endif
}

// Coarse values keep slow drifts from producing a message every tick.
double rounded(double value, double step) { return std::round(value / step) * step; }

} // namespace

StudioService::StudioService(RuntimeController& controller, const QString& socketName, QObject* parent)
    : QObject(parent), m_controller(controller)
{
    m_timer.setInterval(200ms);
    connect(&m_timer, &QTimer::timeout, this, &StudioService::publish);
    connect(&m_server, &JsonChannelServer::received, this, &StudioService::handle);
    connect(&controller, &RuntimeController::problem, this, [this](const QString& title, const QString& message) {
        m_server.broadcast({{u"type"_s, u"problem"_s}, {u"title"_s, title}, {u"message"_s, message}});
    });
    m_server.listen(socketName);
}

bool StudioService::isStudioInstalled() { return QFileInfo::exists(studioProgram()); }

void StudioService::openStudio(const QString& page)
{
    const QStringList arguments = page.isEmpty() ? QStringList() : QStringList{u"--page"_s, page};
    if (!QProcess::startDetached(studioProgram(), arguments)) Q_EMIT problem(tr("DeskBud Studio did not open"), tr("%1 could not be started.").arg(studioProgram()));
}

void StudioService::announceExit()
{
    m_server.broadcast({{u"type"_s, u"exiting"_s}});
    m_server.flush();
}

void StudioService::measure()
{
    const double now = monotonicSeconds();
    if (now - m_lastMeasured < kMeasureInterval) return;
    const DesktopPlatform::ProcessUsage usage = m_controller.platform().processUsage();
    // The first sample after a pause only sets the starting point.
    if (now - m_lastMeasured < kMeasureInterval * 2.0) {
        const double cpu = (usage.cpuSeconds - m_lastUsage.cpuSeconds) / (now - m_lastMeasured) / QThread::idealThreadCount() * 100.0;
        m_usage = {{u"cpu"_s, rounded(cpu, 0.1)}, {u"memory"_s, rounded(usage.memoryMb, 1.0)}};
    }
    m_lastUsage = usage;
    m_lastMeasured = now;
}

QJsonObject StudioService::state() const
{
    QJsonArray buds;
    for (const auto& window : m_controller.windows()) {
        const Companion& bud = window->companion();
        const bool asleep = bud.posture() == Companion::Posture::Sleeping;
        buds.append(QJsonObject{{u"id"_s, bud.state().instanceId},
                                {u"character"_s, bud.character().id},
                                {u"name"_s, bud.character().name},
                                {u"scale"_s, rounded(bud.state().scale, 0.01)},
                                {u"energy"_s, rounded(bud.mood().energy(), 0.01)},
                                {u"affection"_s, rounded(bud.mood().affection(), 0.01)},
                                {u"emotion"_s, emotionName(bud.mood().emotion(asleep))},
                                {u"asleep"_s, asleep},
                                {u"paused"_s, window->isPaused()}});
    }
    const PlatformCapabilities can = m_controller.platform().capabilities();
    return {{u"type"_s, u"state"_s},
            {u"version"_s, QCoreApplication::applicationVersion()},
            {u"buds"_s, buds},
            {u"hidden"_s, m_controller.isHidden()},
            {u"paused"_s, m_controller.isPaused()},
            {u"focus"_s, m_controller.isFocusMode()},
            {u"settings"_s, m_controller.settings().toJson()},
            {u"launchAtStartup"_s, m_controller.platform().launchesAtStartup()},
            {u"monitors"_s, static_cast<int>(m_controller.platform().monitors().size())},
            {u"usage"_s, m_usage},
            {u"capabilities"_s, QJsonObject{{u"fullscreenDetection"_s, can.fullscreenDetection},
                                            {u"launchAtStartup"_s, can.launchAtStartup},
                                            {u"captureExclusion"_s, can.captureExclusion},
                                            {u"limitations"_s, QJsonArray::fromStringList(can.limitations)}}}};
}

void StudioService::publish()
{
    if (!m_server.hasClients()) {
        m_timer.stop();
        return;
    }
    measure();
    if (QJsonObject current = state(); current != m_published) {
        m_published = std::move(current);
        m_server.broadcast(m_published);
    }
}

void StudioService::handle(JsonChannel* channel, const QJsonObject& message)
{
    const QString type = message.value("type"_L1).toString();
    if (type == u"hello") {
        if (message.value("protocol"_L1).toInt() != kProtocolVersion) {
            channel->send({{u"type"_s, u"incompatible"_s}});
            return;
        }
        m_published = state();
        channel->send(m_published);
        m_timer.start();
    } else if (type == u"command") {
        run(message.value("name"_L1).toString(), message);
        publish(); // Show the result without waiting for the next tick.
    }
}

void StudioService::run(const QString& command, const QJsonObject& arguments)
{
    const QString character = arguments.value("character"_L1).toString();
    const bool on = arguments.value("on"_L1).toBool();
    if (command == u"spawn") m_controller.spawn(character);
    else if (command == u"despawnAll") m_controller.despawnAll();
    else if (command == u"hide") m_controller.setHidden(on);
    else if (command == u"pause") m_controller.setPaused(on);
    else if (command == u"focus") m_controller.setFocusMode(on);
    else if (command == u"recover") m_controller.recover();
    else if (command == u"reloadCharacter") m_controller.reloadCharacter(character);
    else if (command == u"removeCharacter") m_controller.removeCharacter(character);
    else if (command == u"setting")
        m_controller.changeSettings([&](Settings& s) { s.assign(arguments.value("key"_L1).toString(), arguments.value("value"_L1)); });
    else if (command == u"resetSettings") m_controller.changeSettings([](Settings& s) { s = {}; });
    else if (command == u"launchAtStartup") {
        if (!m_controller.platform().setLaunchAtStartup(on))
            m_server.broadcast({{u"type"_s, u"problem"_s}, {u"title"_s, tr("Startup setting not changed")},
                                {u"message"_s, tr("DeskBud could not update your startup applications.")}});
    } else if (CompanionWindow* bud = m_controller.findBud(arguments.value("bud"_L1).toString())) {
        if (command == u"despawn") m_controller.despawn(*bud);
        else if (command == u"duplicate") m_controller.duplicate(*bud);
        else if (command == u"bringBack") m_controller.bringBack(*bud);
        else if (command == u"sleep") bud->companion().sleep();
        else if (command == u"wake") bud->companion().wakeUp();
        else if (command == u"pauseBud") bud->setPaused(on);
        else if (command == u"scale") m_controller.resize(*bud, static_cast<float>(arguments.value("value"_L1).toDouble(1.0)));
        else if (command == u"perform") {
            bud->companion().wakeUp();
            bud->companion().perform(arguments.value("action"_L1).toString());
        }
        m_controller.requestFrame();
    }
}

} // namespace deskbud
