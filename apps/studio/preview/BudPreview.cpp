#include "BudPreview.h"

#include "core/Clock.h"

#include <QCursor>
#include <QHoverEvent>
#include <QMouseEvent>
#include <QQuickWindow>
#include <QRandomGenerator>

namespace deskbud {

namespace {

constexpr int kFrameMs = 16;
constexpr int kIdleFrameMs = 33;
constexpr int kHiddenMs = 300; // How soon a preview notices that it can be seen again.

} // namespace

BudPreview::BudPreview(QQuickItem* parent) : CompanionItem(parent)
{
    setClip(true); // Ears and particles stay on the stage.
    m_timer.setSingleShot(true);
    m_timer.setTimerType(Qt::PreciseTimer);
    connect(&m_timer, &QTimer::timeout, this, &BudPreview::tick);
    connect(this, &BudPreview::stageChanged, this, &BudPreview::layoutStage);
}

BudPreview::~BudPreview() = default;

void BudPreview::setCharacter(const CharacterHandle& character)
{
    if (character == m_character) return;
    const bool sameBud = m_companion && character.isValid() && character.id() == m_character.id();
    m_character = character;
    if (!character.isValid()) m_companion.reset();
    else if (sameBud) m_companion->adopt(character.character);
    else {
        m_companion = std::make_unique<Companion>(character.character, CompanionState{}, QRandomGenerator::global()->generate());
        m_placed = false;
    }
    if (m_companion && m_asleep && !sameBud) m_companion->sleep();
    layoutStage();
    Q_EMIT characterChanged();
}

void BudPreview::setAsleep(bool asleep)
{
    if (asleep == m_asleep) return;
    m_asleep = asleep;
    if (m_companion) asleep ? m_companion->sleep() : m_companion->wakeUp();
    Q_EMIT stageChanged();
}

void BudPreview::setInteractive(bool interactive)
{
    if (interactive == m_interactive) return;
    m_interactive = interactive;
    setAcceptedMouseButtons(interactive ? Qt::LeftButton : Qt::NoButton);
    setAcceptHoverEvents(interactive);
    Q_EMIT stageChanged();
}

void BudPreview::layoutStage()
{
    if (!m_companion || width() < 8 || height() < 8 || !window()) return;
    const auto ratio = static_cast<float>(window()->effectiveDevicePixelRatio());
    setPixelRatio(ratio);
    const float w = static_cast<float>(width()) * ratio;
    const float h = static_cast<float>(height()) * ratio;
    const float floor = h - static_cast<float>(m_floorMargin) * ratio;

    const Rig& rig = m_character.character->rig;
    // The tallest artwork plus a little headroom must fit above the floor.
    const float tall = std::max(rig.height, rig.reach + rig.height * 0.5f) * 1.18f;
    const float fitted = std::min(floor / tall, w / std::max(rig.width, rig.reach * 1.6f) / 1.25f);
    const float scale = std::max(0.05f, m_zoom > 0.0 ? static_cast<float>(m_zoom) * ratio : fitted);

    const float widthBefore = std::exchange(m_stageWidth, w);
    // The body stops a little before the edges, so that arms and ears are not cut off.
    const float side = std::min(rig.width * scale * 0.22f, w * 0.2f);
    m_stage = DesktopSpace({{.id = QStringLiteral("stage"), .bounds = {side, 0, w - side, h}, .workArea = {side, 0, w - side, floor}, .scale = 1.0f, .refreshRate = 60.0f, .primary = true}});
    // A standing Bud keeps its place along the floor as the stage changes size.
    const float x = m_placed ? m_companion->centre().x * w / widthBefore : w * 0.5f;
    m_companion->setScale(scale);
    const bool moved = m_companion->body().mode() == BodyMode::Grounded || widthBefore != w;
    if (!m_placed || moved) m_companion->dropFrom({std::clamp(x, w * 0.1f, w * 0.9f), floor - 1.0f}, m_stage);
    m_placed = true;
    m_last = monotonicSeconds();
    m_timer.start(0);
}

World BudPreview::world() const
{
    std::optional<Vec2> cursor;
    if (window() && window()->isActive()) cursor = toStage(mapFromGlobal(QPointF(QCursor::pos())));
    return {.desktop = m_stage, .cursor = cursor, .physics = {}, .autonomy = m_autonomy, .time = monotonicSeconds()};
}

Vec2 BudPreview::toStage(QPointF point) const
{
    return Vec2{static_cast<float>(point.x()), static_cast<float>(point.y())} * pixelRatio();
}

void BudPreview::tick()
{
    if (!m_companion || m_stage.isEmpty()) return;
    const double now = monotonicSeconds();
    const float dt = static_cast<float>(std::min(now - m_last, 0.1));
    m_last = now;
    if (!isVisible() || !window() || !window()->isExposed()) {
        m_timer.start(kHiddenMs);
        return;
    }
    m_companion->update(dt, world());
    mesh().clear();
    m_companion->render({}, mesh());
    update();
    const auto activity = m_companion->activity();
    m_timer.start(activity == Companion::Activity::Idle || activity == Companion::Activity::Resting ? kIdleFrameMs : kFrameMs);
}

void BudPreview::perform(const QString& action)
{
    if (!m_companion) return;
    m_companion->wakeUp();
    m_companion->perform(action);
    m_timer.start(0);
}

void BudPreview::performClip(const QString& clip)
{
    if (!m_companion) return;
    m_companion->wakeUp();
    m_companion->performClip(clip);
    m_timer.start(0);
}

void BudPreview::drop()
{
    if (!m_companion || m_stage.isEmpty()) return;
    const Rect& area = m_stage.primary().workArea;
    m_companion->dropFrom({m_companion->centre().x, area.bottom * 0.45f}, m_stage);
    m_timer.start(0);
}

void BudPreview::geometryChange(const QRectF& now, const QRectF& before)
{
    CompanionItem::geometryChange(now, before);
    if (now.size() != before.size()) layoutStage();
}

void BudPreview::itemChange(ItemChange change, const ItemChangeData& data)
{
    CompanionItem::itemChange(change, data);
    if (change == ItemSceneChange || change == ItemDevicePixelRatioHasChanged) layoutStage();
    if (change == ItemVisibleHasChanged && data.boolValue && m_companion) m_timer.start(0);
}

void BudPreview::mousePressEvent(QMouseEvent* event)
{
    const Vec2 point = toStage(event->position());
    if (!m_companion || length(point - m_companion->centre()) > m_companion->extent() * 0.36f) {
        event->ignore();
        return;
    }
    setKeepMouseGrab(true); // A drag belongs to the Bud, not to a list it happens to be in.
    m_companion->pointerPressed(point, world());
    m_timer.start(0);
}

void BudPreview::mouseMoveEvent(QMouseEvent* event)
{
    if (m_companion) m_companion->pointerMoved(toStage(event->position()), world());
}

void BudPreview::mouseReleaseEvent(QMouseEvent* event)
{
    setKeepMouseGrab(false);
    if (m_companion) m_companion->pointerReleased(toStage(event->position()), world());
}

void BudPreview::mouseDoubleClickEvent(QMouseEvent*)
{
    if (m_companion) m_companion->doubleClicked(world());
}

void BudPreview::mouseUngrabEvent()
{
    if (m_companion) m_companion->pointerCancelled(world());
}

void BudPreview::hoverMoveEvent(QHoverEvent* event)
{
    if (m_companion) m_companion->pointerMoved(toStage(event->position()), world());
}

} // namespace deskbud
