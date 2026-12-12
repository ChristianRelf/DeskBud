#include "CompanionWindow.h"

#include "core/Clock.h"

#include <QQmlProperty>

namespace deskbud {

namespace {
constexpr float kLivelyRate = 60.0f;
constexpr double kFadePerSecond = 1.2; // Between awake and asleep.
}

CompanionWindow::CompanionWindow(std::unique_ptr<Companion> companion, DesktopPlatform& platform, WorldSource world, bool alwaysOnTop)
    : m_companion(std::move(companion)), m_platform(platform), m_world(std::move(world)), m_item(new CompanionItem(contentItem()))
{
    setColor(Qt::transparent);
    setTitle(m_companion->character().name);
    m_platform.prepareOverlay(*this, alwaysOnTop);
    m_input = m_platform.createInputRegion(*this, *this);
}

CompanionWindow::~CompanionWindow() = default;

float CompanionWindow::advance(float dt, float activeRate, float idleRate, float restingRate)
{
    if (!m_shown || m_paused) return 0.0f;
    const auto rateFor = [&](Companion::Activity activity) {
        switch (activity) {
        case Companion::Activity::Moving: return activeRate;
        case Companion::Activity::Lively: return std::min(activeRate, kLivelyRate);
        case Companion::Activity::Idle: return idleRate;
        case Companion::Activity::Resting: return std::min(idleRate, restingRate);
        }
        return activeRate;
    };
    m_waiting += dt;
    // Another companion may be setting a faster pace; only redraw when this one is due.
    if (const float rate = rateFor(m_companion->activity()); m_waiting * rate < 0.8f) return rate;
    m_companion->update(std::min(m_waiting, 0.25f), m_world());
    if (const double wanted = wantedOpacity(); m_opacity != wanted) {
        const double step = kFadePerSecond * static_cast<double>(m_waiting);
        applyOpacity(m_opacity + std::clamp(wanted - m_opacity, -step, step));
    }
    m_waiting = 0.0f;
    present();
    return rateFor(m_companion->activity());
}

void CompanionWindow::present()
{
    const int side = static_cast<int>(m_companion->extent());
    const Vec2 centre = m_companion->centre();
    const QRect geometry(static_cast<int>(std::floor(centre.x)) - side / 2, static_cast<int>(std::floor(centre.y)) - side / 2, side, side);
    const Vec2 origin{static_cast<float>(geometry.x()), static_cast<float>(geometry.y())};

    Mesh& mesh = m_item->mesh();
    mesh.clear();
    m_companion->render(origin, mesh);
    if (geometry != m_geometry) {
        m_platform.moveOverlay(*this, geometry);
        m_item->setSize(geometry.size());
        m_geometry = geometry;
    }
    m_item->update();

    const RigRenderer& renderer = m_companion->renderer();
    m_polygons.clear();
    for (const RigRenderer::OutlineRange& range : renderer.silhouettePolygons())
        m_polygons.push_back({renderer.silhouettePoints().subspan(static_cast<std::size_t>(range.first), static_cast<std::size_t>(range.count))});
    m_input->update(geometry, m_polygons);
}

void CompanionWindow::setShown(bool shown)
{
    if (shown == m_shown) return;
    m_shown = shown;
    m_waiting = 0.0f;
    if (shown) {
        present();
        show();
        // Showing can reset the geometry the window was created with.
        m_platform.moveOverlay(*this, m_geometry);
    } else {
        hide();
    }
    m_input->setEnabled(m_shown && m_inputEnabled);
}

void CompanionWindow::setPaused(bool paused)
{
    m_paused = paused;
    m_waiting = 0.0f;
}

void CompanionWindow::setAlwaysOnTop(bool alwaysOnTop) { m_platform.setAlwaysOnTop(*this, alwaysOnTop); }

void CompanionWindow::setBudOpacity(double awake, double asleep)
{
    m_awakeOpacity = awake;
    m_asleepOpacity = asleep;
    applyOpacity(wantedOpacity());
}

double CompanionWindow::wantedOpacity() const { return m_companion->posture() == Companion::Posture::Sleeping ? m_asleepOpacity : m_awakeOpacity; }

void CompanionWindow::applyOpacity(double opacity)
{
    m_opacity = opacity;
    // Flattened first, or overlapping parts would show through one another.
    QQmlProperty::write(m_item, QStringLiteral("layer.enabled"), opacity < 1.0);
    m_item->setOpacity(opacity);
}

void CompanionWindow::setInputEnabled(bool enabled)
{
    m_inputEnabled = enabled;
    m_input->setEnabled(m_shown && m_inputEnabled);
}

void CompanionWindow::pointerPressed(Vec2 position, double time)
{
    if (m_paused) return;
    World world = m_world();
    world.time = time;
    m_companion->pointerPressed(position, world);
    Q_EMIT attentionNeeded();
}

void CompanionWindow::pointerMoved(Vec2 position, double time)
{
    if (m_paused) return;
    World world = m_world();
    world.time = time;
    m_companion->pointerMoved(position, world);
    Q_EMIT attentionNeeded();
}

void CompanionWindow::pointerReleased(Vec2 position, double time)
{
    if (m_paused) return;
    World world = m_world();
    world.time = time;
    m_companion->pointerReleased(position, world);
    Q_EMIT attentionNeeded();
}

void CompanionWindow::pointerCancelled()
{
    m_companion->pointerCancelled(m_world());
    Q_EMIT attentionNeeded();
}

void CompanionWindow::doubleClicked(Vec2)
{
    if (m_paused) return;
    m_companion->doubleClicked(m_world());
    Q_EMIT attentionNeeded();
}

void CompanionWindow::contextMenuRequested(Vec2 position)
{
    Q_EMIT menuRequested(QPoint(static_cast<int>(position.x), static_cast<int>(position.y)));
}

} // namespace deskbud
