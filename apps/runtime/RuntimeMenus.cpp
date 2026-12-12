#include "RuntimeMenus.h"

#include <QActionGroup>
#include <QWindow>

namespace deskbud {

using namespace Qt::StringLiterals;

namespace {

QString describe(const Companion& companion)
{
    switch (companion.mood().emotion(companion.posture() == Companion::Posture::Sleeping)) {
    case Emotion::Sleeping: return RuntimeMenus::tr("Fast asleep");
    case Emotion::Happy:
    case Emotion::Excited:
    case Emotion::Playful: return RuntimeMenus::tr("Feeling happy");
    case Emotion::Annoyed: return RuntimeMenus::tr("A little grumpy");
    case Emotion::Tired:
    case Emotion::Bored: return RuntimeMenus::tr("Getting sleepy");
    case Emotion::Sad: return RuntimeMenus::tr("Feeling down");
    case Emotion::Surprised: return RuntimeMenus::tr("Surprised");
    default: return RuntimeMenus::tr("Content");
    }
}

} // namespace

RuntimeMenus::RuntimeMenus(RuntimeController& controller, StudioService& studio, QObject* parent)
    : QObject(parent), m_controller(controller), m_studio(studio), m_tray(QIcon(u":/icons/app.svg"_s))
{
    m_tray.setToolTip(u"DeskBud"_s);
    m_tray.setContextMenu(&m_trayMenu);
    connect(&m_trayMenu, &QMenu::aboutToShow, this, &RuntimeMenus::fillTrayMenu);
    // A plain click opens the same menu, so recovery never depends on knowing to right-click.
    connect(&m_tray, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason reason) {
        if (reason != QSystemTrayIcon::Trigger) return;
        m_trayMenu.popup(QCursor::pos());
        if (QWindow* handle = m_trayMenu.windowHandle()) m_controller.platform().activatePopup(*handle);
    });
    connect(&controller, &RuntimeController::companionMenuRequested, this, &RuntimeMenus::openCompanionMenu);
    connect(&controller, &RuntimeController::problem, this, &RuntimeMenus::showMessage);
    connect(&studio, &StudioService::problem, this, &RuntimeMenus::showMessage);
    fillTrayMenu();
    m_tray.show();
}

void RuntimeMenus::showMessage(const QString& title, const QString& message) { m_tray.showMessage(title, message, m_tray.icon(), 6000); }

bool RuntimeMenus::isActive(const CompanionWindow* window) const
{
    return std::ranges::any_of(m_controller.windows(), [window](const auto& w) { return w.get() == window; });
}

void RuntimeMenus::setClickThrough(bool enabled)
{
    m_controller.changeSettings([enabled](Settings& s) { s.clickThrough = enabled; });
    if (enabled)
        showMessage(tr("Click-through is on"),
                    tr("Clicks now pass through your Buds. Turn this off from the DeskBud tray icon, or by starting DeskBud again."));
}

void RuntimeMenus::openCompanionMenu(CompanionWindow* window, QPoint position)
{
    if (!isActive(window)) return;
    const Vec2 at{static_cast<float>(position.x()), static_cast<float>(position.y())};
    const DesktopSpace desktop(m_controller.platform().monitors());
    const MenuStyle style(desktop.isEmpty() ? 1.0 : desktop.monitorNear(at).scale);
    Companion& companion = window->companion();

    auto* menu = new QMenu;
    menu->setAttribute(Qt::WA_DeleteOnClose);
    style.apply(*menu);
    style.addHeader(*menu, companion.character().name, window->isPaused() ? tr("Paused") : describe(companion));
    // Actions may run after the companion is gone, so each one checks first.
    const auto add = [this, window, &style](QMenu& target, const QString& title, const QString& icon, auto action) {
        return target.addAction(icon.isEmpty() ? QIcon() : style.icon(icon), title, this, [this, window, action] {
            if (isActive(window)) action();
        });
    };

    const bool asleep = companion.posture() == Companion::Posture::Sleeping;
    const bool paused = window->isPaused();
    if (!companion.character().menuActions.empty() && !paused) {
        QMenu* interact = style.addSubmenu(*menu, tr("Interact"), u"interact"_s);
        for (const MenuAction& action : companion.character().menuActions)
            add(*interact, action.label, {}, [this, window, slot = action.slot] {
                window->companion().wakeUp();
                window->companion().perform(slot);
                m_controller.requestFrame();
            });
    }
    add(*menu, asleep ? tr("Wake up") : tr("Sleep"), asleep ? u"wake"_s : u"sleep"_s, [this, window, asleep] {
        if (asleep) window->companion().wakeUp();
        else window->companion().sleep();
        m_controller.requestFrame();
    });
    add(*menu, paused ? tr("Resume") : tr("Pause"), paused ? u"resume"_s : u"pause"_s, [this, window, paused] {
        window->setPaused(!paused);
        m_controller.requestFrame();
    });

    QMenu* sizes = style.addSubmenu(*menu, tr("Size"), u"resize"_s);
    auto* group = new QActionGroup(sizes);
    for (const int percent : {50, 75, 100, 125, 150, 200, 300}) {
        const float scale = static_cast<float>(percent) / 100.0f;
        QAction* action = add(*sizes, u"%1%"_s.arg(percent), {}, [this, window, scale] {
            m_controller.resize(*window, scale);
        });
        action->setCheckable(true);
        action->setChecked(std::abs(companion.state().scale - scale) < 0.01f);
        group->addAction(action);
    }
    add(*menu, tr("Duplicate"), u"duplicate"_s, [this, window] { m_controller.duplicate(*window); });
    if (StudioService::isStudioInstalled())
        add(*menu, tr("Edit character"), u"edit"_s, [this, window] { m_studio.openStudio(u"edit:"_s + window->companion().character().id); });
    menu->addSeparator();
    menu->addAction(style.icon(u"clickthrough"_s), tr("Enable click-through"), this, [this] { setClickThrough(true); });
    fillSettingsMenu(*style.addSubmenu(*menu, tr("Settings"), u"settings"_s), style);
    menu->addSeparator();
    add(*menu, tr("Despawn"), u"despawn"_s, [this, window] { m_controller.despawn(*window); });

    menu->popup(position);
    if (QWindow* handle = menu->windowHandle()) m_controller.platform().activatePopup(*handle);
}

void RuntimeMenus::fillTrayMenu()
{
    const std::vector<Monitor> monitors = m_controller.platform().monitors();
    const MenuStyle style(monitors.empty() ? 1.0 : DesktopSpace(monitors).primary().scale);
    m_trayMenu.clear();
    qDeleteAll(m_trayMenu.findChildren<QMenu*>(Qt::FindDirectChildrenOnly));
    style.apply(m_trayMenu);
    const auto add = [this, &style](QMenu& menu, const QString& title, const QString& icon, auto action) {
        menu.addAction(style.icon(icon), title, this, action);
    };

    if (StudioService::isStudioInstalled()) {
        add(m_trayMenu, tr("Open DeskBud"), u"studio"_s, [this] { m_studio.openStudio(); });
        m_trayMenu.addSeparator();
    }
    const auto& characters = m_controller.library().entries();
    if (characters.size() == 1) {
        add(m_trayMenu, tr("Spawn %1").arg(characters.front().name), u"spawn"_s, [this, id = characters.front().id] { m_controller.spawn(id); });
    } else if (!characters.empty()) {
        QMenu* spawn = style.addSubmenu(m_trayMenu, tr("Spawn Bud"), u"spawn"_s);
        for (const auto& entry : characters) spawn->addAction(entry.name, this, [this, id = entry.id] { m_controller.spawn(id); });
    }
    if (!m_controller.windows().empty()) {
        QMenu* active = style.addSubmenu(m_trayMenu, tr("Active Buds"), u"buds"_s);
        int number = 0;
        for (const auto& owned : m_controller.windows()) {
            CompanionWindow* window = owned.get();
            QMenu* entry = style.addSubmenu(*active, u"%1. %2"_s.arg(++number).arg(window->companion().character().name));
            add(*entry, tr("Bring here"), u"rescue"_s, [this, window] { if (isActive(window)) m_controller.bringBack(*window); });
            add(*entry, tr("Despawn"), u"despawn"_s, [this, window] { if (isActive(window)) m_controller.despawn(*window); });
        }
        active->addSeparator();
        active->addAction(tr("Despawn all"), this, [this] { m_controller.despawnAll(); });
    }
    m_trayMenu.addSeparator();
    const bool hidden = m_controller.isHidden();
    const bool paused = m_controller.isPaused();
    const bool focus = m_controller.isFocusMode();
    const bool through = m_controller.settings().clickThrough;
    add(m_trayMenu, hidden ? tr("Show all") : tr("Hide all"), hidden ? u"show"_s : u"hide"_s, [this, hidden] { m_controller.setHidden(!hidden); });
    add(m_trayMenu, paused ? tr("Resume simulation") : tr("Pause simulation"), paused ? u"resume"_s : u"pause"_s, [this, paused] { m_controller.setPaused(!paused); });
    add(m_trayMenu, focus ? tr("End focus mode") : tr("Focus mode"), u"focus"_s, [this, focus] { m_controller.setFocusMode(!focus); });
    add(m_trayMenu, through ? tr("Disable click-through") : tr("Enable click-through"), u"clickthrough"_s, [this, through] { setClickThrough(!through); });
    add(m_trayMenu, tr("Find my Buds"), u"rescue"_s, [this] { m_controller.recover(); });
    m_trayMenu.addSeparator();
    fillSettingsMenu(*style.addSubmenu(m_trayMenu, tr("Settings"), u"settings"_s), style);
    m_trayMenu.addSeparator();
    add(m_trayMenu, tr("Exit DeskBud"), u"exit"_s, [this] { Q_EMIT quitRequested(); });
}

void RuntimeMenus::addToggle(QMenu& menu, const QString& title, bool Settings::*field)
{
    QAction* action = menu.addAction(title);
    action->setCheckable(true);
    action->setChecked(m_controller.settings().*field);
    connect(action, &QAction::toggled, this, [this, field](bool on) { m_controller.changeSettings([=](Settings& s) { s.*field = on; }); });
}

template <typename T>
void RuntimeMenus::addChoices(QMenu& menu, const QString& title, const MenuStyle& style, T Settings::*field,
                              std::initializer_list<std::pair<QString, T>> choices)
{
    QMenu* submenu = style.addSubmenu(menu, title);
    auto* group = new QActionGroup(submenu);
    for (const auto& [label, value] : choices) {
        QAction* action = submenu->addAction(label, this, [this, field, value] { m_controller.changeSettings([=](Settings& s) { s.*field = value; }); });
        action->setCheckable(true);
        action->setChecked(std::abs(static_cast<double>(m_controller.settings().*field) - static_cast<double>(value)) < 0.001);
        group->addAction(action);
    }
}

void RuntimeMenus::fillSettingsMenu(QMenu& menu, const MenuStyle& style)
{
    const PlatformCapabilities can = m_controller.platform().capabilities();
    addToggle(menu, tr("Always on top"), &Settings::alwaysOnTop);
    if (can.fullscreenDetection) addToggle(menu, tr("Hide during fullscreen apps"), &Settings::hideInFullscreen);
    addToggle(menu, tr("Wander and act on their own"), &Settings::autonomousMovement);
    addToggle(menu, tr("Watch the cursor"), &Settings::cursorAwareness);
    addChoices<double>(menu, tr("Size of new Buds"), style, &Settings::defaultScale, {{u"75%"_s, 0.75}, {u"100%"_s, 1.0}, {u"150%"_s, 1.5}, {u"200%"_s, 2.0}});
    menu.addSeparator();
    addChoices<double>(menu, tr("Gravity"), style, &Settings::gravity, {{tr("Moon"), 0.3}, {tr("Light"), 0.65}, {tr("Normal"), 1.0}, {tr("Heavy"), 1.6}});
    addChoices<double>(menu, tr("Throw strength"), style, &Settings::throwStrength, {{tr("Gentle"), 0.5}, {tr("Normal"), 1.0}, {tr("Strong"), 1.5}});
    addChoices<double>(menu, tr("Bounciness"), style, &Settings::bounce, {{tr("None"), 0.0}, {tr("Normal"), 1.0}, {tr("Extra"), 1.8}});
    menu.addSeparator();
    addToggle(menu, tr("Particle effects"), &Settings::particles);
    addToggle(menu, tr("Reduced motion"), &Settings::reducedMotion);
    addToggle(menu, tr("Save power on battery"), &Settings::batterySaver);
    addChoices<int>(menu, tr("Frame rate limit"), style, &Settings::frameLimit, {{tr("Match display"), 0}, {u"30 FPS"_s, 30}, {u"60 FPS"_s, 60}, {u"120 FPS"_s, 120}});
    addToggle(menu, tr("Hardware acceleration (after restart)"), &Settings::hardwareAcceleration);
    if (can.launchAtStartup) {
        menu.addSeparator();
        QAction* startup = menu.addAction(tr("Start with the computer"));
        startup->setCheckable(true);
        startup->setChecked(m_controller.platform().launchesAtStartup());
        connect(startup, &QAction::toggled, this, [this](bool on) {
            if (!m_controller.platform().setLaunchAtStartup(on))
                showMessage(tr("Startup setting not changed"), tr("DeskBud could not update your startup applications."));
        });
    }
    for (const QString& limitation : can.limitations) {
        menu.addSeparator();
        menu.addAction(limitation)->setEnabled(false);
    }
}

} // namespace deskbud
