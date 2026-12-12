#include "KeyframeSheet.h"

#include <QCursor>
#include <QHoverEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>
#include <map>

namespace deskbud {

namespace {

constexpr qreal kReach = 8.0;       // How near to a key a press still counts.
constexpr qreal kDragStart = 3.0;
constexpr qreal kMinimumScale = 20.0;
constexpr qreal kMaximumScale = 2000.0;

} // namespace

KeyframeSheet::KeyframeSheet(QQuickItem* parent) : QQuickPaintedItem(parent)
{
    setAcceptedMouseButtons(Qt::LeftButton);
    setAcceptHoverEvents(true);
    setAntialiasing(true);
    setClip(true);
    connect(this, &KeyframeSheet::viewChanged, this, [this] { update(); });
}

void KeyframeSheet::setEditor(AnimationEditor* editor)
{
    if (editor == m_editor) return;
    if (m_editor) m_editor->disconnect(this);
    m_editor = editor;
    if (editor) {
        connect(editor, &AnimationEditor::contentChanged, this, &KeyframeSheet::viewChanged);
        connect(editor, &AnimationEditor::selectionChanged, this, [this] { update(); });
        connect(editor, &AnimationEditor::clipChanged, this, [this] {
            m_pixelsPerSecond = 0.0;
            setContentX(0.0);
            Q_EMIT viewChanged();
        });
    }
    Q_EMIT editorChanged();
    Q_EMIT viewChanged();
}

// --- What is in view --------------------------------------------------------------------------------------

qreal KeyframeSheet::actualScale() const
{
    if (m_pixelsPerSecond > 0.0) return m_pixelsPerSecond;
    const qreal duration = m_editor ? m_editor->duration() : 1.0;
    return std::max(kMinimumScale, (width() - 2 * kMargin) / std::max(0.1, duration));
}

qreal KeyframeSheet::contentWidth() const { return 2 * kMargin + (m_editor ? m_editor->duration() : 1.0) * actualScale(); }

void KeyframeSheet::setPixelsPerSecond(qreal value)
{
    m_pixelsPerSecond = value <= 0.0 ? 0.0 : std::clamp(value, kMinimumScale, kMaximumScale);
    setContentX(m_contentX);
    Q_EMIT viewChanged();
}

void KeyframeSheet::setContentX(qreal x)
{
    const qreal next = std::clamp(x, 0.0, std::max(0.0, contentWidth() - width()));
    if (next == m_contentX) return;
    m_contentX = next;
    Q_EMIT viewChanged();
}

void KeyframeSheet::zoom(qreal factor, qreal around)
{
    const qreal time = timeAt(around);
    m_pixelsPerSecond = std::clamp(actualScale() * factor, kMinimumScale, kMaximumScale);
    m_contentX = std::clamp(kMargin + time * m_pixelsPerSecond - around, 0.0, std::max(0.0, contentWidth() - width()));
    Q_EMIT viewChanged();
}

int KeyframeSheet::rowAt(qreal y) const
{
    if (y < m_rulerHeight) return -1;
    const int row = static_cast<int>((y - m_rulerHeight) / m_rowHeight);
    if (row < FirstTrackRow) return row; // These two stay in place while the tracks scroll.
    return static_cast<int>((y - m_rulerHeight + m_contentY) / m_rowHeight);
}

qreal KeyframeSheet::middleOf(int row) const { return m_rulerHeight + (row + 0.5) * m_rowHeight - (row < FirstTrackRow ? 0.0 : m_contentY); }

std::vector<AnimationEditor::KeyRef> KeyframeSheet::keysAt(QPointF point) const
{
    const int row = rowAt(point.y());
    if (!m_editor || row < 0 || row == EventRow) return {};
    const auto& tracks = m_editor->tracks();
    const std::size_t first = row == SummaryRow ? 0 : static_cast<std::size_t>(row - FirstTrackRow);
    const std::size_t last = row == SummaryRow ? tracks.size() : std::min(tracks.size(), first + 1);

    qreal nearest = kReach, time = -1.0;
    for (std::size_t t = first; t < last; ++t)
        for (const clip_edits::Key& key : tracks[t].keys)
            if (const qreal distance = std::abs(xOf(key.time) - point.x()); distance < nearest) {
                nearest = distance;
                time = key.time;
            }
    std::vector<AnimationEditor::KeyRef> found;
    if (time < 0.0) return found;
    for (std::size_t t = first; t < last; ++t)
        for (const clip_edits::Key& key : tracks[t].keys)
            if (std::abs(key.time - time) < clip_edits::kSameTime) found.push_back({tracks[t].name, key.time});
    return found;
}

int KeyframeSheet::eventAt(QPointF point) const
{
    if (!m_editor || rowAt(point.y()) != EventRow) return -1;
    const QVariantList events = m_editor->events();
    int found = -1;
    qreal nearest = kReach;
    for (int i = 0; i < events.size(); ++i)
        if (const qreal distance = std::abs(xOf(events.at(i).toMap().value(QStringLiteral("time")).toReal()) - point.x()); distance < nearest) {
            nearest = distance;
            found = i;
        }
    return found;
}

// --- Drawing ----------------------------------------------------------------------------------------------

void KeyframeSheet::paint(QPainter* painter)
{
    if (!m_editor) return;
    painter->setRenderHint(QPainter::Antialiasing);
    paintGrid(*painter);
    paintTracks(*painter);
    paintRuler(*painter);
    if (m_drag == Drag::Box && m_moved) {
        QColor fill = m_accent;
        fill.setAlphaF(0.14f);
        painter->setPen(QPen(m_accent, 1));
        painter->setBrush(fill);
        painter->drawRect(QRectF(m_pressed, m_pointer).normalized());
    }
}

void KeyframeSheet::paintGrid(QPainter& painter) const
{
    const qreal top = m_rulerHeight;
    // Alternate rows, then the moments after the end.
    QColor band = m_text;
    band.setAlphaF(0.035f);
    const int rows = FirstTrackRow + static_cast<int>(m_editor->tracks().size());
    for (int row = 0; row < rows; row += 2) painter.fillRect(QRectF(0, middleOf(row) - m_rowHeight * 0.5, width(), m_rowHeight), band);
    const qreal end = xOf(m_editor->duration());
    QColor beyond = m_line;
    beyond.setAlphaF(0.35f);
    if (end < width()) painter.fillRect(QRectF(end, top, width() - end, height() - top), beyond);

    const qreal frame = m_editor->frameLength() * actualScale();
    if (frame < 5.0) return;
    QColor fine = m_line;
    fine.setAlphaF(0.5f);
    painter.setPen(QPen(fine, 1));
    for (int i = std::max(0, static_cast<int>(timeAt(0) / m_editor->frameLength())); xOf(i * m_editor->frameLength()) < std::min(width(), end); ++i) {
        const qreal x = std::round(xOf(i * m_editor->frameLength())) + 0.5;
        painter.drawLine(QPointF(x, top), QPointF(x, height()));
    }
}

void KeyframeSheet::paintKey(QPainter& painter, qreal x, qreal y, bool selected, qreal size) const
{
    painter.setPen(selected ? QPen(Qt::white, 1.4) : QPen(Qt::NoPen));
    painter.setBrush(selected ? m_accent : m_key);
    const qreal s = selected ? size + 1.0 : size;
    painter.drawPolygon(QPolygonF({{x, y - s}, {x + s, y}, {x, y + s}, {x - s, y}}));
}

void KeyframeSheet::paintTracks(QPainter& painter) const
{
    const auto& tracks = m_editor->tracks();
    const auto visible = [&](qreal x) { return x > -10 && x < width() + 10; };
    painter.save();
    painter.setClipRect(QRectF(0, m_rulerHeight + FirstTrackRow * m_rowHeight, width(), height()));
    QColor bar = m_key;
    bar.setAlphaF(0.3f);
    for (std::size_t t = 0; t < tracks.size(); ++t) {
        const qreal y = middleOf(FirstTrackRow + static_cast<int>(t));
        if (y < m_rulerHeight || y > height() + m_rowHeight) continue;
        const clip_edits::Keys& keys = tracks[t].keys;
        // A bar wherever something moves.
        for (std::size_t i = 1; i < keys.size(); ++i)
            if (keys[i].value != keys[i - 1].value) painter.fillRect(QRectF(QPointF(xOf(keys[i - 1].time), y - 2), QPointF(xOf(keys[i].time), y + 2)), bar);
        for (const clip_edits::Key& key : keys)
            if (const qreal x = xOf(key.time); visible(x)) paintKey(painter, x, y, m_editor->isSelected(tracks[t].name, key.time), 5.0);
    }
    painter.restore();

    std::map<int, std::pair<double, bool>> moments; // By tenth of a millisecond: the time, and whether all its keys are selected.
    for (const AnimationEditor::Track& track : tracks)
        for (const clip_edits::Key& key : track.keys) {
            const auto [it, added] = moments.try_emplace(static_cast<int>(std::lround(key.time * 1e4)), key.time, true);
            it->second.second = it->second.second && m_editor->isSelected(track.name, key.time);
        }
    for (const auto& [id, moment] : moments)
        if (const qreal x = xOf(moment.first); visible(x)) paintKey(painter, x, middleOf(SummaryRow), moment.second, 6.0);

    const QVariantList events = m_editor->events();
    for (int i = 0; i < events.size(); ++i) {
        const qreal x = xOf(events.at(i).toMap().value(QStringLiteral("time")).toReal()), y = middleOf(EventRow);
        const bool selected = i == m_editor->selectedEvent();
        painter.setPen(selected ? QPen(Qt::white, 1.4) : QPen(Qt::NoPen));
        painter.setBrush(m_event);
        painter.drawEllipse(QPointF(x, y), selected ? 6.5 : 5.5, selected ? 6.5 : 5.5);
    }
    painter.setPen(QPen(m_line, 1));
    const qreal edge = m_rulerHeight + FirstTrackRow * m_rowHeight - 0.5;
    painter.drawLine(QPointF(0, edge), QPointF(width(), edge));
}

void KeyframeSheet::paintRuler(QPainter& painter) const
{
    // The smallest step whose labels have room.
    const qreal frame = m_editor->frameLength(), scale = actualScale();
    const int fps = std::max(1, static_cast<int>(std::lround(1.0 / frame)));
    int step = 1;
    for (const int candidate : {1, 2, 5, 10, fps / 2, fps, fps * 2, fps * 5, fps * 10, fps * 30}) {
        step = std::max(step, candidate);
        if (step * frame * scale >= 44.0) break;
    }
    QFont font = painter.font();
    font.setPixelSize(10);
    painter.setFont(font);
    const qreal bottom = m_rulerHeight - 0.5;
    painter.setPen(QPen(m_line, 1));
    painter.drawLine(QPointF(0, bottom), QPointF(width(), bottom));
    const int frames = static_cast<int>(std::floor(m_editor->duration() / frame + 0.01));
    for (int i = static_cast<int>(std::max(0.0, timeAt(0)) / frame) / step * step; i <= frames; i += step) {
        const qreal x = xOf(i * frame);
        if (x > width()) break;
        painter.setPen(QPen(m_line, 1));
        painter.drawLine(QPointF(x, bottom - 6), QPointF(x, bottom));
        painter.setPen(m_text);
        painter.drawText(QRectF(x - 30, 0, 60, bottom - 6), Qt::AlignCenter, QString::number(i));
    }
}

// --- Pointer ----------------------------------------------------------------------------------------------

void KeyframeSheet::scrub(qreal x)
{
    m_editor->setPlaying(false);
    m_editor->setTime(m_editor->snapped(timeAt(x)));
}

void KeyframeSheet::mousePressEvent(QMouseEvent* event)
{
    if (!m_editor) return;
    forceActiveFocus(Qt::MouseFocusReason);
    setKeepMouseGrab(true);
    m_pressed = m_pointer = event->position();
    m_moved = false;
    m_clicked.clear();
    const bool add = event->modifiers() & (Qt::ControlModifier | Qt::ShiftModifier);

    if (rowAt(m_pressed.y()) < 0) {
        m_drag = Drag::Playhead;
        scrub(m_pressed.x());
        return;
    }
    if (const int index = eventAt(m_pressed); index >= 0) {
        m_drag = Drag::Event;
        m_editor->selectEvent(index);
        return;
    }
    const auto keys = keysAt(m_pressed);
    if (keys.empty()) {
        m_drag = Drag::Box;
        if (!add) m_editor->clearSelection();
        return;
    }
    const bool selected = std::ranges::all_of(keys, [&](const auto& key) { return m_editor->isSelected(key.track, key.time); });
    if (selected && add) {
        for (const auto& key : keys) m_editor->deselectKey(key);
        m_drag = Drag::None;
        return;
    }
    if (!selected) m_editor->selectKeys(keys, add);
    else m_clicked = keys;
    m_drag = Drag::Keys;
    m_grabbedTime = keys.front().time;
    m_editor->beginMove();
}

void KeyframeSheet::mouseMoveEvent(QMouseEvent* event)
{
    if (!m_editor || m_drag == Drag::None) return;
    m_pointer = event->position();
    if (!m_moved && m_drag != Drag::Playhead && (m_pointer - m_pressed).manhattanLength() < kDragStart) return;
    m_moved = true;
    switch (m_drag) {
    case Drag::Playhead: scrub(m_pointer.x()); break;
    case Drag::Keys: m_editor->moveKeys(m_editor->snapped(m_grabbedTime + (m_pointer.x() - m_pressed.x()) / actualScale()) - m_grabbedTime); break;
    case Drag::Event: m_editor->moveEvent(timeAt(m_pointer.x())); break;
    case Drag::Box: update(); break;
    case Drag::None: break;
    }
}

void KeyframeSheet::mouseReleaseEvent(QMouseEvent* event)
{
    setKeepMouseGrab(false);
    const Drag drag = std::exchange(m_drag, Drag::None);
    if (!m_editor) return;
    if (drag == Drag::Box) {
        if (!m_moved) {
            scrub(m_pressed.x());
        } else {
            const QRectF box = QRectF(m_pressed, m_pointer).normalized();
            std::vector<AnimationEditor::KeyRef> inside;
            const auto& tracks = m_editor->tracks();
            // Dragging across the summary row takes everything at those times.
            const bool all = box.top() < m_rulerHeight + m_rowHeight;
            for (std::size_t t = 0; t < tracks.size(); ++t) {
                const qreal y = middleOf(FirstTrackRow + static_cast<int>(t));
                if (!all && (y < box.top() || y > box.bottom())) continue;
                for (const clip_edits::Key& key : tracks[t].keys)
                    if (const qreal x = xOf(key.time); x >= box.left() && x <= box.right()) inside.push_back({tracks[t].name, key.time});
            }
            m_editor->selectKeys(inside, event->modifiers() & (Qt::ControlModifier | Qt::ShiftModifier));
        }
        update();
        return;
    }
    if (drag == Drag::Keys && !m_moved) {
        if (!m_clicked.empty()) m_editor->selectKeys(m_clicked, false);
        m_editor->setPlaying(false);
        m_editor->setTime(m_grabbedTime); // Shows the pose the key belongs to.
    }
    m_editor->endGesture();
}

void KeyframeSheet::mouseDoubleClickEvent(QMouseEvent* event)
{
    if (!m_editor) return;
    const int row = rowAt(event->position().y());
    const auto& tracks = m_editor->tracks();
    if (row < FirstTrackRow || row - FirstTrackRow >= static_cast<int>(tracks.size()) || !keysAt(event->position()).empty()) return;
    const QString track = tracks[static_cast<std::size_t>(row - FirstTrackRow)].name;
    m_editor->addKeyAt(track, m_editor->snapped(timeAt(event->position().x())));
}

void KeyframeSheet::mouseUngrabEvent()
{
    if (std::exchange(m_drag, Drag::None) != Drag::None && m_editor) m_editor->endGesture();
    update();
}

void KeyframeSheet::hoverMoveEvent(QHoverEvent* event)
{
    const bool grabs = eventAt(event->position()) >= 0 || !keysAt(event->position()).empty();
    setCursor(grabs ? Qt::PointingHandCursor : rowAt(event->position().y()) < 0 ? Qt::SizeHorCursor : Qt::ArrowCursor);
}

void KeyframeSheet::wheelEvent(QWheelEvent* event)
{
    const QPointF turn = event->pixelDelta().isNull() ? QPointF(event->angleDelta()) * 0.5 : QPointF(event->pixelDelta());
    if (event->modifiers() & Qt::ControlModifier) zoom(std::pow(1.004, turn.y()), event->position().x());
    else if (event->modifiers() & Qt::ShiftModifier || std::abs(turn.x()) > std::abs(turn.y())) setContentX(m_contentX - (turn.x() != 0.0 ? turn.x() : turn.y()));
    else Q_EMIT rowsScrolled(-turn.y());
    event->accept();
}

void KeyframeSheet::geometryChange(const QRectF& now, const QRectF& before)
{
    QQuickPaintedItem::geometryChange(now, before);
    setContentX(m_contentX);
    Q_EMIT viewChanged();
}

} // namespace deskbud
