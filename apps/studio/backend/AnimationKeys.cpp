#include "AnimationEditor.h"

#include "RigEdits.h"

#include <QJsonArray>

#include <algorithm>
#include <cmath>

// The part of AnimationEditor that deals with time, poses and keys.
namespace deskbud {

using namespace Qt::StringLiterals;
using namespace clip_edits;

namespace {

constexpr int kCurvePoints = 40;

std::size_t keyAt(const Keys& keys, double time, double tolerance)
{
    for (std::size_t i = 0; i < keys.size(); ++i)
        if (std::abs(keys[i].time - time) < tolerance) return i;
    return keys.size();
}

} // namespace

// --- Playback -------------------------------------------------------------------------------------------

void AnimationEditor::setTime(double time)
{
    const double next = std::clamp(time, 0.0, duration());
    if (next == m_time) return;
    m_time = next;
    Q_EMIT timeChanged();
}

void AnimationEditor::setPlaying(bool playing)
{
    if (playing == m_playing || (playing && m_clip.isEmpty())) return;
    if (playing && m_time >= duration() - kSameTime) setTime(0.0);
    m_playing = playing;
    if (!playing) setTime(snapped(m_time));
    Q_EMIT playingChanged();
}

void AnimationEditor::advance(qreal seconds)
{
    if (!m_playing) return;
    const double next = m_time + seconds * m_speed;
    if (next < duration()) setTime(next);
    else if (m_repeat) setTime(std::fmod(next, duration()));
    else {
        setTime(duration());
        setPlaying(false);
    }
}

void AnimationEditor::step(int frames)
{
    setPlaying(false);
    setTime(snapped(m_time + frames * frameLength()));
}

void AnimationEditor::jumpToKey(int direction)
{
    setPlaying(false);
    double best = direction > 0 ? duration() : 0.0;
    for (const Track& track : m_tracks)
        for (const Key& key : track.keys) {
            if (direction > 0 && key.time > m_time + kSameTime) best = std::min(best, key.time);
            if (direction < 0 && key.time < m_time - kSameTime) best = std::max(best, key.time);
        }
    setTime(best);
}

// --- Posing ---------------------------------------------------------------------------------------------

double AnimationEditor::valueOf(const QString& track) const
{
    const CharacterHandle handle = m_editor.character();
    const AnimationClip* clip = loadedClip();
    if (!clip) return neutralOf(track);
    const int channel = handle.character->rig.channelIndex(track);
    const auto it = std::ranges::find(clip->tracks, channel, &AnimationTrack::channel);
    return it == clip->tracks.end() ? neutralOf(track) : static_cast<double>(it->sample(static_cast<float>(m_time)));
}

QVariantMap AnimationEditor::values() const
{
    QVariantMap result;
    for (const QVariant& control : m_controls) {
        const QString track = control.toMap().value(u"track"_s).toString();
        result.insert(track, valueOf(track));
    }
    return result;
}

QVariantMap AnimationEditor::keyed() const
{
    QVariantMap result;
    for (const QVariant& control : m_controls) {
        const QString name = control.toMap().value(u"track"_s).toString();
        const Track* track = findTrack(name);
        result.insert(name, !track ? 0 : keyAt(track->keys, m_time, frameLength() * 0.5) < track->keys.size() ? 2 : 1);
    }
    return result;
}

void AnimationEditor::applyValue(QJsonObject& tracks, const QString& name, double value) const
{
    Keys keys = tracks.contains(name) ? keysOf(tracks.value(name)) : Keys();
    const std::size_t here = keyAt(keys, m_time, frameLength() * 0.5);
    if (here < keys.size()) {
        keys[here].value = value;
    } else if (!m_autoKey) {
        if (keys.empty()) keys.push_back({0.0, value, QJsonValue::Undefined});
        else {
            const double delta = value - valueOf(name);
            for (Key& key : keys) key.value += delta;
        }
    } else {
        // A part that was still until now starts moving from its resting place.
        if (keys.empty() && m_time > kSameTime) keys.push_back({0.0, neutralOf(name), QJsonValue::Undefined});
        insertKey(keys, {m_time, value, QJsonValue::Undefined});
    }
    tracks[name] = toJson(keys);
}

void AnimationEditor::pose(const QString& label, const QString& gesture, const std::vector<std::pair<QString, double>>& values)
{
    if (m_clip.isEmpty() || values.empty()) return;
    const Rig& rig = m_editor.character().character->rig;
    editTracks(label, gesture, [&](QJsonObject& tracks) {
        for (const auto& [track, value] : values) {
            applyValue(tracks, track, value);
            const QString other = mirrorOfTrack(track);
            if (m_mirrored && other != track && rig.channelIndex(other) >= 0) applyValue(tracks, other, flipsWhenMirrored(track) ? -value : value);
        }
    });
}

void AnimationEditor::setValue(const QString& track, qreal value)
{
    pose(tr("Change %1").arg(readableProperty(track).toLower()), track, {{track, value}});
}

void AnimationEditor::movePart(qreal dx, qreal dy)
{
    const QString part = m_editor.selected();
    if (part.isEmpty()) return;
    pose(tr("Move %1").arg(rig_edits::readable(part).toLower()), part + u".move"_s,
         {{part + u".x"_s, valueOf(part + u".x"_s) + dx}, {part + u".y"_s, valueOf(part + u".y"_s) + dy}});
}

void AnimationEditor::turnPart(qreal degrees)
{
    const QString part = m_editor.selected();
    if (!part.isEmpty())
        pose(tr("Turn %1").arg(rig_edits::readable(part).toLower()), part + u".turn"_s, {{part + u".rotation"_s, valueOf(part + u".rotation"_s) + degrees}});
}

void AnimationEditor::sizePart(qreal factor)
{
    const QString part = m_editor.selected();
    if (part.isEmpty()) return;
    const auto resized = [&](const QString& track) { return std::clamp(valueOf(track) * factor, 0.02, 10.0); };
    pose(tr("Resize %1").arg(rig_edits::readable(part).toLower()), part + u".size"_s,
         {{part + u".scaleX"_s, resized(part + u".scaleX"_s)}, {part + u".scaleY"_s, resized(part + u".scaleY"_s)}});
}

void AnimationEditor::toggleKey(const QString& name)
{
    const Track* track = findTrack(name);
    const std::size_t here = track ? keyAt(track->keys, m_time, frameLength() * 0.5) : 0;
    if (track && here < track->keys.size()) {
        editTracks(tr("Remove key"), {}, [&](QJsonObject& tracks) {
            Keys keys = keysOf(tracks.value(name));
            keys.erase(keys.begin() + static_cast<std::ptrdiff_t>(here));
            if (keys.empty()) tracks.remove(name);
            else tracks[name] = toJson(keys);
        });
        return;
    }
    addKeyAt(name, m_time);
}

void AnimationEditor::addKeyAt(const QString& name, double time)
{
    setPlaying(false);
    setTime(time);
    const double value = valueOf(name);
    if (editTracks(tr("Add key"), {}, [&](QJsonObject& tracks) {
            Keys keys = tracks.contains(name) ? keysOf(tracks.value(name)) : Keys();
            insertKey(keys, {m_time, value, QJsonValue::Undefined});
            tracks[name] = toJson(keys);
        }))
        selectKeys({{name, m_time}}, false);
}

void AnimationEditor::keyPart()
{
    const QString part = m_editor.selected();
    std::vector<std::pair<QString, double>> values;
    for (const Track& track : m_tracks)
        if (track.name.section(u'.', 0, 0) == part) values.emplace_back(track.name, valueOf(track.name));
    if (values.empty() && !part.isEmpty()) values = {{part + u".x"_s, 0.0}, {part + u".y"_s, 0.0}, {part + u".rotation"_s, 0.0}};
    if (values.empty()) return;
    editTracks(tr("Add keys"), {}, [&](QJsonObject& tracks) {
        for (const auto& [name, value] : values) {
            Keys keys = tracks.contains(name) ? keysOf(tracks.value(name)) : Keys();
            if (keyAt(keys, m_time, frameLength() * 0.5) < keys.size()) continue;
            insertKey(keys, {m_time, value, QJsonValue::Undefined});
            tracks[name] = toJson(keys);
        }
    });
}

void AnimationEditor::endGesture()
{
    m_moving.clear();
    m_editor.endGesture();
}

// --- Selecting and changing keys ------------------------------------------------------------------------

bool AnimationEditor::isSelected(const QString& track, double time) const
{
    return std::ranges::any_of(m_selection, [&](const KeyRef& key) { return key.track == track && std::abs(key.time - time) < kSameTime; });
}

void AnimationEditor::selectKeys(const std::vector<KeyRef>& keys, bool add)
{
    if (!add) m_selection.clear();
    for (const KeyRef& key : keys)
        if (!isSelected(key.track, key.time)) m_selection.push_back(key);
    m_selectedEvent = -1;
    endGesture();
    // Keys of one part bring up its controls.
    if (!m_selection.empty()) {
        const QString part = m_selection.front().track.section(u'.', 0, 0);
        if (std::ranges::all_of(m_selection, [&](const KeyRef& key) { return key.track.section(u'.', 0, 0) == part; })) m_editor.select(part);
    }
    Q_EMIT selectionChanged();
}

void AnimationEditor::deselectKey(const KeyRef& key)
{
    std::erase_if(m_selection, [&](const KeyRef& k) { return k.track == key.track && std::abs(k.time - key.time) < kSameTime; });
    Q_EMIT selectionChanged();
}

void AnimationEditor::selectAll()
{
    std::vector<KeyRef> keys;
    for (const Track& track : m_tracks)
        for (const Key& key : track.keys) keys.push_back({track.name, key.time});
    selectKeys(keys, false);
}

void AnimationEditor::clearSelection()
{
    if (m_selection.empty() && m_selectedEvent < 0) return;
    selectKeys({}, false);
}

QVariantMap AnimationEditor::selection() const
{
    QVariantMap result{{u"count"_s, static_cast<int>(m_selection.size())}};
    const AnimationClip* clip = loadedClip();
    if (m_selection.empty() || !clip) return result;

    const auto find = [&](const KeyRef& ref) -> const Key* {
        const Track* track = findTrack(ref.track);
        const std::size_t i = track ? keyAt(track->keys, ref.time, kSameTime) : 0;
        return track && i < track->keys.size() ? &track->keys[i] : nullptr;
    };
    const Key* first = find(m_selection.front());
    if (!first) return result;
    const QString& track = m_selection.front().track;
    result[u"time"_s] = first->time;
    result[u"value"_s] = first->value;
    result[u"track"_s] = track;
    result[u"label"_s] = rig_edits::readable(track.section(u'.', 0, 0)) + u" · "_s + readableProperty(track);

    const bool same = std::ranges::all_of(m_selection, [&](const KeyRef& ref) { const Key* key = find(ref); return key && key->easing == first->easing; });
    result[u"easing"_s] = !same ? u"mixed"_s : first->easing.isUndefined() ? u"inOut"_s : first->easing.isString() ? first->easing.toString() : first->easing.isArray() ? u"custom"_s : u"spring"_s;
    if (first->easing.isArray()) result[u"bezier"_s] = first->easing.toArray().toVariantList();

    // How the movement towards the next key looks.
    const int channel = m_editor.character().character->rig.channelIndex(track);
    const auto loaded = std::ranges::find(clip->tracks, channel, &AnimationTrack::channel);
    if (loaded != clip->tracks.end()) {
        const auto key = std::ranges::find_if(loaded->keys, [&](const Keyframe& k) { return std::abs(k.time - first->time) < kSameTime; });
        if (key != loaded->keys.end()) {
            QVariantList curve;
            for (int i = 0; i <= kCurvePoints; ++i) curve.append(key->easing.evaluate(static_cast<float>(i) / kCurvePoints));
            result[u"curve"_s] = curve;
        }
    }
    return result;
}

void AnimationEditor::beginMove()
{
    endGesture();
    m_moving = m_selection;
    m_beforeMove = clipJson();
}

void AnimationEditor::moveKeys(double delta)
{
    if (m_moving.empty()) return;
    // The group stays together at either end.
    const auto [first, last] = std::ranges::minmax(m_moving, {}, &KeyRef::time);
    const double shift = std::clamp(delta, -first.time, std::max(-first.time, duration() - last.time));

    std::vector<KeyRef> moved = m_moving;
    for (KeyRef& key : moved) key.time = std::round((key.time + shift) * 1e4) / 1e4;
    const std::vector<KeyRef> previous = std::exchange(m_selection, moved);
    const QJsonObject before = m_beforeMove.value("tracks"_L1).toObject();
    const bool done = editTracks(tr("Move keys"), u"move"_s, [&](QJsonObject& tracks) {
        tracks = before;
        for (const QString& name : before.keys()) {
            Keys resting = keysOf(before.value(name)), travelling;
            std::erase_if(resting, [&](const Key& key) {
                const bool moves = std::ranges::any_of(m_moving, [&](const KeyRef& ref) { return ref.track == name && std::abs(ref.time - key.time) < kSameTime; });
                if (moves) travelling.push_back(key);
                return moves;
            });
            for (Key key : travelling) {
                key.time = std::round((key.time + shift) * 1e4) / 1e4;
                insertKey(resting, key);
            }
            tracks[name] = toJson(resting);
        }
    });
    if (!done && before != clipJson().value("tracks"_L1).toObject()) m_selection = previous;
}

void AnimationEditor::editSelected(const QString& label, const QString& gesture, const std::function<void(Keys&, std::size_t)>& change)
{
    if (m_selection.empty()) return;
    editTracks(label, gesture, [&](QJsonObject& tracks) {
        for (const KeyRef& ref : m_selection) {
            Keys keys = keysOf(tracks.value(ref.track));
            const std::size_t i = keyAt(keys, ref.time, kSameTime);
            if (i == keys.size()) continue;
            change(keys, i);
            if (keys.empty()) tracks.remove(ref.track);
            else tracks[ref.track] = toJson(keys);
        }
    });
}

void AnimationEditor::setSelectedValue(qreal value)
{
    editSelected(tr("Change key"), u"value"_s, [&](Keys& keys, std::size_t i) { keys[i].value = value; });
}

void AnimationEditor::setSelectedEasing(const QString& name)
{
    editSelected(tr("Change easing"), u"easing"_s, [&](Keys& keys, std::size_t i) {
        keys[i].easing = name == u"inOut" ? QJsonValue(QJsonValue::Undefined) : QJsonValue(name);
    });
}

void AnimationEditor::setSelectedBezier(const QVariantList& points)
{
    editSelected(tr("Change easing"), u"easing"_s, [&](Keys& keys, std::size_t i) { keys[i].easing = QJsonArray::fromVariantList(points); });
}

void AnimationEditor::removeSelected()
{
    if (m_selectedEvent >= 0) {
        const int index = m_selectedEvent;
        editClip(tr("Remove event"), {}, [&](QJsonObject& clip) {
            QJsonArray events = clip.value("events"_L1).toArray();
            events.removeAt(index);
            clip["events"_L1] = events;
        });
        selectEvent(-1);
        return;
    }
    editSelected(tr("Remove keys"), {}, [](Keys& keys, std::size_t i) { keys.erase(keys.begin() + static_cast<std::ptrdiff_t>(i)); });
}

void AnimationEditor::removeTrack(const QString& track)
{
    editTracks(tr("Remove movement"), {}, [&](QJsonObject& tracks) { tracks.remove(track); });
}

void AnimationEditor::copy()
{
    if (m_selection.empty()) return;
    m_clipboard.clear();
    const double start = std::ranges::min(m_selection, {}, &KeyRef::time).time;
    for (const KeyRef& ref : m_selection) {
        const Track* track = findTrack(ref.track);
        Key key = track->keys[keyAt(track->keys, ref.time, kSameTime)];
        key.time -= start;
        m_clipboard.push_back({ref.track, key});
    }
    Q_EMIT clipboardChanged();
}

void AnimationEditor::paste()
{
    if (m_clipboard.empty() || m_clip.isEmpty()) return;
    const Rig& rig = m_editor.character().character->rig;
    // Keys of one part can be given to another that is selected now.
    const QString source = m_clipboard.front().track.section(u'.', 0, 0), target = m_editor.selected();
    const bool onePart = std::ranges::all_of(m_clipboard, [&](const CopiedKey& k) { return k.track.section(u'.', 0, 0) == source; });
    const auto trackFor = [&](const QString& track) {
        const QString other = target + u'.' + track.section(u'.', 1);
        return onePart && !target.isEmpty() && rig.channelIndex(other) >= 0 ? other : track;
    };

    const double limit = duration() + kSameTime;
    std::vector<KeyRef> pasted;
    const bool done = editTracks(tr("Paste keys"), {}, [&](QJsonObject& tracks) {
        for (const CopiedKey& copied : m_clipboard) {
            const QString name = trackFor(copied.track);
            Key key = copied.key;
            key.time = std::round((key.time + m_time) * 1e4) / 1e4;
            if (rig.channelIndex(name) < 0 || key.time > limit) continue;
            Keys keys = tracks.contains(name) ? keysOf(tracks.value(name)) : Keys();
            insertKey(keys, key);
            tracks[name] = toJson(keys);
            pasted.push_back({name, key.time});
        }
    });
    if (done) selectKeys(pasted, false);
}

// --- Events -----------------------------------------------------------------------------------------------

QVariantList AnimationEditor::events() const
{
    QVariantList result;
    for (const QJsonValue& v : clipJson().value("events"_L1).toArray()) {
        const QString text = v.toArray().at(1).toString();
        result.append(QVariantMap{{u"time"_s, v.toArray().at(0).toDouble()}, {u"kind"_s, text.section(u':', 0, 0)}, {u"amount"_s, text.section(u':', 1).toDouble()}});
    }
    return result;
}

void AnimationEditor::selectEvent(int index)
{
    if (index == m_selectedEvent) return;
    m_selectedEvent = index;
    if (index >= 0) m_selection.clear();
    endGesture();
    Q_EMIT selectionChanged();
}

namespace {

QString eventText(const QString& kind, double amount) { return u"%1:%2"_s.arg(kind).arg(std::round(amount * 100.0) / 100.0); }

double usualAmount(const QString& kind) { return kind == u"jump" ? 600.0 : kind == u"squash" ? -2.0 : 3.0; }

} // namespace

void AnimationEditor::addEvent(const QString& kind)
{
    int index = 0;
    const bool done = editClip(tr("Add event"), {}, [&](QJsonObject& clip) {
        QJsonArray events = clip.value("events"_L1).toArray();
        while (index < events.size() && events.at(index).toArray().at(0).toDouble() <= m_time) ++index;
        events.insert(index, QJsonArray{std::round(m_time * 1e4) / 1e4, eventText(kind, usualAmount(kind))});
        clip["events"_L1] = events;
    });
    if (done) selectEvent(index);
}

void AnimationEditor::setEvent(const QString& kind, qreal amount)
{
    if (m_selectedEvent < 0) return;
    const bool other = events().at(m_selectedEvent).toMap().value(u"kind"_s).toString() != kind;
    editClip(tr("Change event"), other ? QString() : u"event"_s, [&](QJsonObject& clip) {
        QJsonArray events = clip.value("events"_L1).toArray();
        events[m_selectedEvent] = QJsonArray{events.at(m_selectedEvent).toArray().at(0), eventText(kind, other ? usualAmount(kind) : amount)};
        clip["events"_L1] = events;
    });
}

void AnimationEditor::moveEvent(double time)
{
    if (m_selectedEvent < 0) return;
    int index = m_selectedEvent;
    editClip(tr("Move event"), u"moveEvent"_s, [&](QJsonObject& clip) {
        QJsonArray events = clip.value("events"_L1).toArray();
        const QJsonArray event{std::round(snapped(time) * 1e4) / 1e4, events.takeAt(index).toArray().at(1)};
        index = 0;
        while (index < events.size() && events.at(index).toArray().at(0).toDouble() <= event.at(0).toDouble()) ++index;
        events.insert(index, event);
        clip["events"_L1] = events;
    });
    if (index == m_selectedEvent) return;
    m_selectedEvent = index;
    Q_EMIT selectionChanged();
}

} // namespace deskbud
