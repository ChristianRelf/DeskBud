#include "RuntimeController.h"

#include "core/Clock.h"
#include "core/Log.h"

#include <QTime>
#include <QUuid>

namespace deskbud {

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

namespace {

constexpr auto kDefaultCharacter = "deskbud.bub"_L1;
constexpr std::size_t kMaxCompanions = 24;
constexpr float kBatteryIdleRate = 15.0f;
constexpr double kSaveInterval = 120.0;
constexpr float kMinScale = 0.25f;
constexpr float kMaxScale = 4.0f;

} // namespace

RuntimeController::RuntimeController(std::unique_ptr<DesktopPlatform> platform, std::unique_ptr<Database> database, QStringList characterDirectories)
    : m_platform(std::move(platform))
    , m_database(std::move(database))
    , m_library(std::move(characterDirectories))
    , m_settings(m_database->loadSettings())
    , m_desktop(usableMonitors())
{
    m_frameTimer.setSingleShot(true);
    m_frameTimer.setTimerType(Qt::PreciseTimer);
    connect(&m_frameTimer, &QTimer::timeout, this, &RuntimeController::tick);

    // Entering fullscreen does not always bring a new window forward, so check occasionally as well.
    m_housekeepingTimer.setTimerType(Qt::VeryCoarseTimer);
    connect(&m_housekeepingTimer, &QTimer::timeout, this, &RuntimeController::housekeeping);
    connect(m_platform.get(), &DesktopPlatform::foregroundChanged, this, &RuntimeController::updateVisibility);
    connect(m_platform.get(), &DesktopPlatform::monitorsChanged, this, &RuntimeController::refreshMonitors);
    for (const QString& limitation : m_platform->capabilities().limitations) qCInfo(lcPlatform).noquote() << limitation;
}

RuntimeController::~RuntimeController() = default;

void RuntimeController::start()
{
    m_lastSave = monotonicSeconds();
    observeSurroundings();
    for (CompanionState& state : m_database->loadCompanions()) addCompanion(std::move(state), true);
    if (m_windows.empty()) spawn(kDefaultCharacter);
    m_housekeepingTimer.start(2s);
    updateVisibility();
}

void RuntimeController::enableStatistics()
{
    if (!m_monitor) m_monitor = new PerformanceMonitor(*m_platform, this);
}

void RuntimeController::save()
{
    std::vector<CompanionState> states;
    for (const auto& window : m_windows) states.push_back(window->companion().snapshot(m_desktop));
    if (const auto result = m_database->saveCompanions(states); !result) qCWarning(lcStorage).noquote() << result.error().message;
    m_lastSave = monotonicSeconds();
}

// --- Companions -------------------------------------------------------------------------------

World RuntimeController::world() const
{
    return {.desktop = m_desktop,
            .cursor = m_platform->cursorPosition(),
            .physics = {.gravity = static_cast<float>(m_settings.gravity),
                        .throwStrength = static_cast<float>(m_settings.throwStrength),
                        .bounce = static_cast<float>(m_settings.bounce),
                        .wobble = static_cast<float>(m_settings.wobble),
                        .airResistance = static_cast<float>(m_settings.airResistance),
                        .grip = static_cast<float>(m_settings.grip),
                        .tumble = static_cast<float>(m_settings.tumble),
                        .topSpeed = static_cast<float>(m_settings.topSpeed),
                        .limbSwing = static_cast<float>(m_settings.limbSwing),
                        .secondaryMotion = !m_settings.reducedMotion},
            .autonomy = m_settings.autonomousMovement && !m_focusMode,
            .cursorAwareness = m_settings.cursorAwareness && !m_focusMode,
            .particles = m_settings.particles && !m_settings.reducedMotion,
            .habits = {.liveliness = static_cast<float>(m_settings.liveliness),
                       .walkSpeed = static_cast<float>(m_settings.walkSpeed),
                       .followCursor = m_settings.followCursor,
                       .naps = m_settings.naps,
                       .night = m_night && m_settings.sleepyAtNight,
                       .wander = m_settings.wandering,
                       .wanderDistance = static_cast<float>(m_settings.wanderDistance),
                       .tricks = m_settings.tricks,
                       .stamina = static_cast<float>(m_settings.stamina),
                       .napLength = static_cast<float>(m_settings.napLength),
                       .blinking = static_cast<float>(m_settings.blinking),
                       .noticeDistance = static_cast<float>(m_settings.noticeDistance),
                       .attention = static_cast<float>(m_settings.attention)},
            .touch = {.poke = m_settings.poking,
                      .pet = m_settings.petting,
                      .pickUp = m_settings.pickingUp,
                      .doubleClick = m_settings.doubleClick,
                      .patience = static_cast<float>(m_settings.patience),
                      .petEffort = static_cast<float>(m_settings.petEffort),
                      .holdDelay = m_settings.holdDelay,
                      .dragDistance = static_cast<float>(m_settings.dragDistance)},
            .effects = {.hearts = m_settings.hearts,
                        .dust = m_settings.dust,
                        .stars = m_settings.stars,
                        .snoozes = m_settings.snoozes,
                        .amount = static_cast<float>(m_settings.effectAmount),
                        .size = static_cast<float>(m_settings.effectSize),
                        .shadow = static_cast<float>(m_settings.shadowStrength)},
            .shadows = m_settings.shadows,
            .time = monotonicSeconds()};
}

bool RuntimeController::addCompanion(CompanionState state, bool restored)
{
    if (m_windows.size() >= kMaxCompanions) {
        Q_EMIT problem(tr("That's a full house"), tr("DeskBud supports up to %1 Buds at once.").arg(kMaxCompanions));
        return false;
    }
    auto character = m_library.load(state.characterId);
    if (!character) {
        qCWarning(lcAssets).noquote() << character.error().message;
        Q_EMIT problem(tr("This Bud could not be loaded"), character.error().message);
        return false;
    }
    if (state.instanceId.isEmpty()) state.instanceId = QUuid::createUuid().toString(QUuid::WithoutBraces);
    auto companion = std::make_unique<Companion>(std::move(*character), std::move(state), std::random_device{}());
    if (restored) companion->placeOnFloor(m_desktop);

    auto window = std::make_unique<CompanionWindow>(std::move(companion), *m_platform, [this] { return world(); }, m_settings.alwaysOnTop);
    CompanionWindow* added = window.get();
    applySettings(*added);
    connect(added, &CompanionWindow::attentionNeeded, this, &RuntimeController::requestFrame);
    // Queued because the menu can despawn the window whose input handler is still on the stack.
    connect(added, &CompanionWindow::menuRequested, this, [this, added](QPoint position) { Q_EMIT companionMenuRequested(added, position); }, Qt::QueuedConnection);
    m_windows.push_back(std::move(window));
    return true;
}

bool RuntimeController::spawn(const QString& characterId)
{
    CompanionState state;
    state.characterId = characterId;
    const auto variety = static_cast<float>(m_settings.sizeVariety);
    state.scale = std::clamp(static_cast<float>(m_settings.defaultScale) * (1.0f + Random().range(-variety, variety)), kMinScale, kMaxScale);
    if (!addCompanion(std::move(state), false)) return false;
    bringBack(*m_windows.back());
    updateVisibility();
    save();
    return true;
}

void RuntimeController::duplicate(CompanionWindow& window)
{
    CompanionState state = window.companion().snapshot(m_desktop);
    state.instanceId.clear();
    const Vec2 origin = window.companion().centre();
    if (!addCompanion(std::move(state), false)) return;
    Companion& copy = m_windows.back()->companion();
    copy.dropFrom(m_desktop.clampInside(origin + Vec2{copy.extent() * 0.4f, -copy.extent() * 0.3f}, copy.extent() * 0.3f), m_desktop);
    updateVisibility();
    save();
}

void RuntimeController::despawn(CompanionWindow& window)
{
    std::erase_if(m_windows, [&window](const auto& w) { return w.get() == &window; });
    save();
}

void RuntimeController::despawnAll()
{
    m_windows.clear();
    save();
}

void RuntimeController::resize(CompanionWindow& window, float scale)
{
    window.companion().setScale(std::clamp(scale, kMinScale, kMaxScale));
    window.present();
    requestFrame();
}

CompanionWindow* RuntimeController::findBud(const QString& instanceId) const
{
    const auto it = std::ranges::find_if(m_windows, [&](const auto& w) { return w->companion().state().instanceId == instanceId; });
    return it == m_windows.end() ? nullptr : it->get();
}

void RuntimeController::reloadCharacter(const QString& characterId)
{
    m_library.refresh(characterId);
    const auto character = m_library.load(characterId);
    if (!character) {
        Q_EMIT problem(tr("This Bud could not be loaded"), character.error().message);
        return;
    }
    for (const auto& window : m_windows) {
        if (window->companion().character().id != characterId) continue;
        window->companion().adopt(*character);
        window->present();
    }
    requestFrame();
}

void RuntimeController::removeCharacter(const QString& characterId)
{
    std::erase_if(m_windows, [&](const auto& w) { return w->companion().character().id == characterId; });
    m_library.refresh(characterId);
    save();
}

void RuntimeController::bringBack(CompanionWindow& window)
{
    const Rect& area = m_desktop.primary().workArea;
    Random random;
    window.companion().dropFrom({lerp(area.left, area.right, random.range(0.55f, 0.85f)), area.top + area.height() * 0.35f}, m_desktop);
    window.setPaused(false);
    requestFrame();
}

void RuntimeController::recover()
{
    changeSettings([](Settings& s) { s.clickThrough = false; });
    setHidden(false);
    setPaused(false);
    if (m_windows.empty()) spawn(kDefaultCharacter);
    else for (const auto& window : m_windows) bringBack(*window);
}

// --- Modes and settings --------------------------------------------------------------------------

void RuntimeController::setHidden(bool hidden)
{
    m_hidden = hidden;
    updateVisibility();
}

void RuntimeController::setPaused(bool paused)
{
    m_paused = paused;
    m_restarted = true;
    requestFrame();
}

void RuntimeController::setFocusMode(bool enabled)
{
    m_focusMode = enabled;
    for (const auto& window : m_windows) {
        if (enabled) window->companion().sleep();
        else window->companion().wakeUp();
    }
    requestFrame();
}

void RuntimeController::changeSettings(const std::function<void(Settings&)>& change)
{
    const Settings before = m_settings;
    change(m_settings);
    if (m_settings == before) return;
    if (const auto result = m_database->saveSettings(m_settings); !result) qCWarning(lcStorage).noquote() << result.error().message;
    for (const auto& window : m_windows) {
        if (m_settings.alwaysOnTop != before.alwaysOnTop) window->setAlwaysOnTop(m_settings.alwaysOnTop);
        applySettings(*window);
        window->present();
    }
    observeSurroundings(); // The hours of the night may have changed.
    refreshMonitors();
    updateVisibility();
    requestFrame();
}

void RuntimeController::applySettings(CompanionWindow& window)
{
    window.setInputEnabled(!m_settings.clickThrough);
    window.setBudOpacity(m_settings.opacity, m_settings.opacity * m_settings.sleepOpacity);
    window.setExcludedFromCapture(m_settings.hideInRecordings);
}

std::vector<Monitor> RuntimeController::usableMonitors() const
{
    std::vector<Monitor> monitors = m_platform->monitors();
    if (m_settings.mainMonitorOnly && std::ranges::any_of(monitors, &Monitor::primary)) std::erase_if(monitors, [](const Monitor& m) { return !m.primary; });
    for (Monitor& m : monitors) m.workArea.bottom -= std::min(static_cast<float>(m_settings.floorGap) * m.scale, m.workArea.height() * 0.5f);
    return monitors;
}

void RuntimeController::updateVisibility()
{
    const QStringList covered = m_settings.hideInFullscreen ? m_platform->fullscreenMonitors() : QStringList();
    bool appeared = false;
    for (const auto& window : m_windows) {
        const bool blocked = covered.contains(m_desktop.monitorNear(window->companion().centre()).id);
        const bool show = !m_hidden && !blocked;
        appeared = appeared || (show && !window->isShown());
        window->setShown(show);
    }
    if (appeared) requestFrame();
}

void RuntimeController::refreshMonitors()
{
    std::vector<Monitor> monitors = usableMonitors();
    if (monitors.empty() || monitors == m_desktop.monitors()) return; // Empty while displays are asleep.
    m_desktop = DesktopSpace(std::move(monitors));
    for (const auto& window : m_windows) {
        Companion& companion = window->companion();
        const Vec2 centre = companion.centre();
        if (!m_desktop.monitorNear(centre).bounds.contains(centre))
            companion.dropFrom(m_desktop.clampInside(centre, companion.extent() * 0.25f), m_desktop);
    }
    updateVisibility();
    requestFrame();
}

void RuntimeController::observeSurroundings()
{
    m_onBattery = m_platform->onBattery();
    m_night = m_settings.isNight(QTime::currentTime().hour());
}

void RuntimeController::housekeeping()
{
    observeSurroundings();
    updateVisibility();
    refreshMonitors(); // Taskbars that resize or hide do not always announce it.
    if (monotonicSeconds() - m_lastSave > kSaveInterval) save();
}

// --- Frame pacing -------------------------------------------------------------------------------

void RuntimeController::requestFrame()
{
    if (!m_frameTimer.isActive()) m_restarted = true;
    else if (m_frameTimer.interval() <= 17) return; // Already running at full speed.
    m_frameTimer.start(0);
}

void RuntimeController::tick()
{
    const double now = monotonicSeconds();
    const float dt = m_restarted ? 1.0f / 60.0f : static_cast<float>(std::min(now - m_lastTick, 0.5));
    m_restarted = false;
    m_lastTick = now;
    if (m_paused) return;

    const auto resting = static_cast<float>(m_settings.restingFrameRate);
    const bool saving = m_onBattery && m_settings.batterySaver;
    const auto sleeping = static_cast<float>(m_settings.sleepingFrameRate);
    const auto batteryRate = static_cast<float>(m_settings.batteryFrameRate);
    const float idleRate = saving ? std::min(kBatteryIdleRate, resting) : resting;
    float fastest = 0.0f;
    int vertices = 0;
    for (const auto& window : m_windows) {
        const float refresh = m_desktop.monitorNear(window->companion().centre()).refreshRate;
        const float limit = m_settings.frameLimit > 0 ? static_cast<float>(m_settings.frameLimit) : refresh;
        const float activeRate = std::min({refresh, limit, saving ? batteryRate : refresh});
        fastest = std::max(fastest, window->advance(dt, activeRate, std::min(idleRate, activeRate), sleeping));
        vertices += window->vertexCount();
    }
    if (m_monitor) {
        m_monitor->setCompanions(static_cast<int>(m_windows.size()), vertices);
        m_monitor->frameAdvanced(monotonicSeconds() - now);
    }
    schedule(fastest);
}

void RuntimeController::schedule(float rate)
{
    if (rate <= 0.0f) return; // Nothing visible is moving; requestFrame() starts again.
    const double spent = monotonicSeconds() - m_lastTick;
    m_frameTimer.start(std::max(0, static_cast<int>(std::floor((1.0 / rate - spent) * 1000.0))));
}

} // namespace deskbud
