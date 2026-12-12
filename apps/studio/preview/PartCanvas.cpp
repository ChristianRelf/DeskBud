#include "PartCanvas.h"

#include <QHoverEvent>
#include <QMouseEvent>
#include <QQuickWindow>

#include <array>

namespace deskbud {

namespace {

constexpr float kGrabMargin = 5.0f; // Device pixels around thin parts that still count as a hit.

float distanceToSegment(Vec2 p, Vec2 a, Vec2 b)
{
    const Vec2 ab = b - a;
    const float t = clamp01(dot(p - a, ab) / std::max(dot(ab, ab), 1e-6f));
    return length(p - (a + ab * t));
}

bool hits(const std::vector<Vec2>& outline, bool closed, bool filled, Vec2 p)
{
    bool inside = false;
    const std::size_t n = outline.size();
    for (std::size_t i = 0; i < n; ++i) {
        if (!closed && i + 1 == n) break;
        const Vec2 a = outline[i], b = outline[(i + 1) % n];
        if (distanceToSegment(p, a, b) <= kGrabMargin) return true;
        if ((a.y > p.y) != (b.y > p.y) && p.x < a.x + (b.x - a.x) * (p.y - a.y) / (b.y - a.y)) inside = !inside;
    }
    return closed && filled && inside;
}

} // namespace

PartCanvas::PartCanvas(QQuickItem* parent) : CompanionItem(parent) { connect(this, &PartCanvas::changed, this, &PartCanvas::rebuild); }

void PartCanvas::setCharacter(const CharacterHandle& character)
{
    if (character == m_character) return;
    m_character = character;
    Q_EMIT changed();
}

void PartCanvas::setEditable(bool editable)
{
    if (editable == m_editable) return;
    m_editable = editable;
    setAcceptedMouseButtons(editable ? Qt::LeftButton : Qt::NoButton);
    setAcceptHoverEvents(editable);
    Q_EMIT changed();
}

void PartCanvas::build(const Affine& root, Vec2 ground, qreal time)
{
    const Rig& rig = m_character.character->rig;
    m_pose.reset(rig.channels);
    const auto& clips = m_character.character->clips;
    if (const auto clip = clips.find(m_clip); clip != clips.end()) clip->second.applyTo(m_pose, static_cast<float>(time));
    RigFrame frame;
    frame.root = root;
    frame.ground = ground;
    frame.shadows = m_fitArtwork ? 0.0f : 1.0f; // A small picture shows the Bud alone.
    frame.groundScale = root.meanScale();
    m_renderer.build(rig, m_pose, frame, mesh());
}

void PartCanvas::buildGhosts(const Affine& root, Vec2 ground)
{
    const auto clip = m_character.character->clips.find(m_clip);
    if (clip == m_character.character->clips.end()) return;
    // The furthest first, so that the nearest lie on top. Earlier ones are tinted warm, later ones cool.
    for (int i = m_ghosts; i > 0; --i) {
        for (const int side : {-1, 1}) {
            const qreal time = m_time + side * i * m_ghostStep;
            if (time < 0.0 || time > static_cast<qreal>(clip->second.duration)) continue;
            const std::size_t first = mesh().vertices.size();
            build(root, ground, time);
            const float strength = 0.34f / static_cast<float>(i);
            const std::array<float, 3> tint = side < 0 ? std::array{1.0f, 0.55f, 0.45f} : std::array{0.45f, 0.75f, 1.0f};
            for (std::size_t v = first; v < mesh().vertices.size(); ++v) {
                Vertex& vertex = mesh().vertices[v];
                const float alpha = static_cast<float>(vertex.a) * strength;
                const auto mixed = [&](std::uint8_t c, float t) { return static_cast<std::uint8_t>((static_cast<float>(c) * strength + alpha * t) * 0.5f); };
                vertex = {vertex.x, vertex.y, mixed(vertex.r, tint[0]), mixed(vertex.g, tint[1]), mixed(vertex.b, tint[2]), static_cast<std::uint8_t>(alpha)};
            }
        }
    }
}

void PartCanvas::rebuild()
{
    mesh().clear();
    if (m_character.isValid() && window() && width() > 4 && height() > 4) {
        const auto ratio = static_cast<float>(window()->effectiveDevicePixelRatio());
        setPixelRatio(ratio);
        const float w = static_cast<float>(width()) * ratio, h = static_cast<float>(height()) * ratio;
        const Rig& rig = m_character.character->rig;
        if (m_fitArtwork) {
            build({}, {}, 0.0); // Always framed alike, so that playing does not make it jump about.
            Rect box{1e9f, 1e9f, -1e9f, -1e9f};
            for (const Vertex& v : mesh().vertices) box = {std::min(box.left, v.x), std::min(box.top, v.y), std::max(box.right, v.x), std::max(box.bottom, v.y)};
            if (box.width() > 0.0f && box.height() > 0.0f) {
                const float scale = std::min({w / box.width(), h / box.height(), static_cast<float>(m_maximumScale) * ratio}) * 0.86f;
                const Vec2 offset = Vec2{w, h} * 0.5f - box.centre() * scale;
                mesh().clear();
                build(Affine::translation(offset) * Affine::scaling(scale, scale), {}, m_time);
            }
        } else {
            const float span = std::max(rig.height, rig.reach * 2.0f) * 1.3f;
            const float scale = std::min(w, h) / span;
            const Vec2 feet{w * 0.5f, h * 0.5f + rig.height * 0.5f * scale};
            m_scale = scale;
            const Affine root = Affine::translation(feet) * Affine::scaling(scale, scale);
            if (m_ghosts > 0) buildGhosts(root, feet);
            build(root, feet, m_time);
            if (m_hovered != m_selected) markPart(m_hovered, 0.45f);
            markPart(m_partner, 0.6f);
            markPart(m_selected, 1.0f);
        }
    }
    update();
}

std::vector<Vec2> PartCanvas::outlineOf(int index) const
{
    const RigNode& node = m_character.character->rig.nodes[static_cast<std::size_t>(index)];
    std::vector<Vec2> points;
    if (node.shape.isEmpty()) return points;
    const Affine& transform = m_renderer.nodeTransform(index);
    const std::span<const float> weights(m_pose.values.data() + node.morphChannel(0), node.shape.morphs.size());
    Tessellator::flatten(node.shape, weights, transform.meanScale(), points);
    for (Vec2& p : points) p = transform.map(p);
    return points;
}

void PartCanvas::markPart(const QString& part, float strength)
{
    const Rig& rig = m_character.character->rig;
    const int index = rig.nodeIndex(part);
    if (index < 0) return;
    const Colour colour{m_selectionColour.redF(), m_selectionColour.greenF(), m_selectionColour.blueF(), strength};
    if (const std::vector<Vec2> outline = outlineOf(index); !outline.empty()) {
        m_tessellator.drawLine(outline, rig.nodes[static_cast<std::size_t>(index)].shape.closed, 2.0f * pixelRatio(), colour, mesh());
        return;
    }
    // Parts without artwork, such as the pivot that moves the whole face, get a cross.
    const Vec2 origin = m_renderer.nodeTransform(index).map({});
    const float arm = 7.0f * pixelRatio();
    for (const Vec2 reach : {Vec2{arm, 0}, Vec2{0, arm}}) {
        const std::array<Vec2, 2> line{origin - reach, origin + reach};
        m_tessellator.drawLine(line, false, 2.0f * pixelRatio(), colour, mesh());
    }
}

QString PartCanvas::partAt(Vec2 point) const
{
    if (!m_character.isValid() || mesh().vertices.empty()) return {};
    const Rig& rig = m_character.character->rig;
    for (auto it = rig.drawOrder.rbegin(); it != rig.drawOrder.rend(); ++it) {
        const RigNode& node = rig.nodes[static_cast<std::size_t>(*it)];
        if (node.shape.isEmpty() || node.groundFade > 0.0f) continue;
        bool hidden = false;
        for (const RigNode* n = &node;; n = &rig.nodes[static_cast<std::size_t>(n->parent)]) {
            hidden = hidden || n->opacity <= 0.0f;
            if (n->parent < 0) break;
        }
        // Parts that only appear through animation, like a closed eyelid, have no area at rest.
        if (!hidden && m_renderer.nodeTransform(*it).meanScale() > 0.0f && hits(outlineOf(*it), node.shape.closed, !node.shape.fills.empty(), point)) return node.id;
    }
    return {};
}

Vec2 PartCanvas::toDevice(QPointF point) const { return Vec2{static_cast<float>(point.x()), static_cast<float>(point.y())} * pixelRatio(); }

void PartCanvas::geometryChange(const QRectF& now, const QRectF& before)
{
    CompanionItem::geometryChange(now, before);
    if (now.size() != before.size()) rebuild();
}

void PartCanvas::itemChange(ItemChange change, const ItemChangeData& data)
{
    CompanionItem::itemChange(change, data);
    if (change == ItemSceneChange || change == ItemDevicePixelRatioHasChanged) rebuild();
}

void PartCanvas::mousePressEvent(QMouseEvent* event)
{
    forceActiveFocus(Qt::MouseFocusReason);
    m_lastPoint = toDevice(event->position());
    const QString part = partAt(m_lastPoint);
    m_dragging = !part.isEmpty();
    Q_EMIT picked(part);
}

void PartCanvas::mouseMoveEvent(QMouseEvent* event)
{
    const int index = m_dragging && m_character.isValid() ? m_character.character->rig.nodeIndex(m_selected) : -1;
    if (index < 0) return;
    const Vec2 point = toDevice(event->position());
    if (m_tool != Move) {
        const Vec2 origin = m_renderer.nodeTransform(index).map({});
        const Vec2 before = m_lastPoint - origin, now = point - origin;
        if (length(before) < 2.0f || length(now) < 2.0f) return; // Too close to the pivot to tell.
        m_lastPoint = point;
        if (m_tool == Resize) {
            Q_EMIT resized(m_selected, length(now) / length(before));
            return;
        }
        const int holder = m_character.character->rig.nodes[static_cast<std::size_t>(index)].parent;
        const float side = holder >= 0 && m_renderer.nodeTransform(holder).determinant() < 0.0f ? -1.0f : 1.0f;
        Q_EMIT turned(m_selected, side * degrees(std::atan2(cross(before, now), dot(before, now))));
        return;
    }
    const int parent = m_character.character->rig.nodes[static_cast<std::size_t>(index)].parent;
    const Affine space = parent >= 0 ? m_renderer.nodeTransform(parent) : Affine::scaling(m_scale, m_scale);
    const Vec2 delta = space.inverted().mapVector(point - m_lastPoint);
    m_lastPoint = point;
    Q_EMIT dragged(m_selected, delta.x, delta.y);
}

void PartCanvas::mouseReleaseEvent(QMouseEvent*)
{
    m_dragging = false;
    Q_EMIT dragFinished();
}

void PartCanvas::hoverMoveEvent(QHoverEvent* event)
{
    const QString part = partAt(toDevice(event->position()));
    setCursor(part.isEmpty() ? Qt::ArrowCursor : m_tool == Move ? Qt::SizeAllCursor : Qt::PointingHandCursor);
    if (part == m_hovered) return;
    m_hovered = part;
    rebuild();
}

void PartCanvas::hoverLeaveEvent(QHoverEvent*)
{
    if (m_hovered.isEmpty()) return;
    m_hovered.clear();
    rebuild();
}

} // namespace deskbud
