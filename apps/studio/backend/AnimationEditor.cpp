#include "AnimationEditor.h"

#include "ClipUses.h"
#include "RigEdits.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace deskbud {

using namespace Qt::StringLiterals;
using namespace clip_edits;

namespace {

constexpr int kDefaultFps = 30;
const QString kOwnAnimations = u"animations/studio.json"_s; // Where new animations are stored.

} // namespace

AnimationEditor::AnimationEditor(CharacterEditor& editor, QObject* parent) : QObject(parent), m_editor(editor)
{
    connect(&m_editor, &CharacterEditor::changed, this, &AnimationEditor::refresh);
    connect(&m_editor, &CharacterEditor::documentChanged, this, &AnimationEditor::refresh);
    connect(&m_editor, &CharacterEditor::selectionChanged, this, &AnimationEditor::refreshControls);
    connect(this, &AnimationEditor::timeChanged, this, &AnimationEditor::poseChanged);
    connect(this, &AnimationEditor::contentChanged, this, &AnimationEditor::poseChanged);
    connect(this, &AnimationEditor::controlsChanged, this, &AnimationEditor::poseChanged);
}

// --- Following the character --------------------------------------------------------------------------

QString AnimationEditor::documentOf(const CharacterFiles& files, const QString& clip)
{
    for (const auto& [path, document] : files.documents)
        if (path.startsWith(u"animations/") && document.contains(clip)) return path;
    return {};
}

QJsonObject AnimationEditor::clipJson() const { return m_seen.document(documentOf(m_seen, m_clip)).value(m_clip).toObject(); }

const AnimationClip* AnimationEditor::loadedClip() const
{
    const CharacterHandle handle = m_editor.character();
    if (!handle.isValid()) return nullptr;
    const auto it = handle.character->clips.find(m_clip);
    return it == handle.character->clips.end() ? nullptr : &it->second;
}

const AnimationEditor::Track* AnimationEditor::findTrack(const QString& name) const
{
    const auto it = std::ranges::find(m_tracks, name, &Track::name);
    return it == m_tracks.end() ? nullptr : &*it;
}

void AnimationEditor::refresh()
{
    const CharacterFiles before = std::exchange(m_seen, m_editor.isOpen() ? m_editor.files() : CharacterFiles());
    refreshClips();

    const QString shown = m_clip;
    const bool gone = documentOf(m_seen, m_clip).isEmpty();
    if (gone) {
        m_clip.clear();
        for (const QVariant& entry : m_clips)
            if (const QString clip = entry.toMap().value(u"clip"_s).toString(); !clip.isEmpty() && m_clip.isEmpty()) m_clip = clip;
    } else if (before.document(documentOf(before, m_clip)).value(m_clip) == m_seen.document(documentOf(m_seen, m_clip)).value(m_clip)) {
        // Undo may reach into another animation; go there, so that its effect is visible.
        QStringList changed;
        for (const auto& [path, document] : m_seen.documents) {
            if (!path.startsWith(u"animations/")) continue;
            const QJsonObject old = before.document(path);
            for (auto it = document.begin(); it != document.end(); ++it)
                if (old.contains(it.key()) && old.value(it.key()) != it.value()) changed << it.key();
        }
        if (changed.size() == 1) m_clip = changed.front();
    }

    const QJsonObject tracks = clipJson().value("tracks"_L1).toObject();
    m_tracks.clear();
    // In the order of the parts list, so that related rows sit together.
    QVariantList rows;
    const auto append = [&](const QString& track, const QString& part, const QString& label) {
        m_tracks.push_back({track, keysOf(tracks.value(track))});
        rows.append(QVariantMap{{u"track"_s, track}, {u"part"_s, part}, {u"label"_s, label}, {u"property"_s, readableProperty(track)}});
    };
    for (const QVariant& entry : m_editor.parts()) {
        const QString part = entry.toMap().value(u"part"_s).toString();
        for (const QString& track : tracks.keys())
            if (track.section(u'.', 0, 0) == part) append(track, part, entry.toMap().value(u"label"_s).toString());
    }

    if (m_clip != shown) {
        m_selection.clear();
        m_selectedEvent = -1;
        m_time = 0.0;
        setPlaying(false);
        Q_EMIT clipChanged();
        Q_EMIT timeChanged();
    }
    std::erase_if(m_selection, [&](const KeyRef& key) {
        const Track* track = findTrack(key.track);
        return !track || std::ranges::none_of(track->keys, [&](const Key& k) { return std::abs(k.time - key.time) < kSameTime; });
    });
    m_selectedEvent = std::min(m_selectedEvent, static_cast<int>(clipJson().value("events"_L1).toArray().size()) - 1);
    if (m_time > duration()) setTime(duration());
    if (rows != m_rows) {
        m_rows = rows;
        Q_EMIT rowsChanged();
    }
    refreshControls();
    Q_EMIT contentChanged();
    Q_EMIT selectionChanged();
}

void AnimationEditor::refreshClips()
{
    struct Group {
        QString heading;
        QVariantList clips;
    };
    std::array<Group, 4> groups{{{tr("Added"), {}}, {tr("Actions"), {}}, {tr("Feelings"), {}}, {tr("Everyday movement"), {}}}};
    for (const auto& [path, document] : m_seen.documents) {
        if (!path.startsWith(u"animations/")) continue;
        for (auto it = document.begin(); it != document.end(); ++it) {
            const QStringList slots_ = clip_uses::slotsOf(m_seen, it.key());
            QStringList labels;
            for (const QString& slot : slots_)
                if (clip_uses::standardSlots().contains(slot)) labels << clip_uses::slotLabel(slot);
            const std::size_t group = path == kOwnAnimations ? 0 : labels.isEmpty() ? 1 : slots_.front().startsWith(u"emotion.") ? 2 : 3;
            const QJsonObject clip = it.value().toObject();
            groups[group].clips.append(QVariantMap{{u"clip"_s, it.key()},
                                                   {u"label"_s, readableClip(it.key())},
                                                   {u"note"_s, labels.join(u", "_s)},
                                                   {u"duration"_s, clip.value("duration"_L1).toDouble(1.0)},
                                                   {u"loop"_s, clip.value("loop"_L1).toBool()}});
        }
    }
    QVariantList clips;
    for (const Group& group : groups) {
        if (group.clips.isEmpty()) continue;
        clips.append(QVariantMap{{u"heading"_s, group.heading}});
        clips += group.clips;
    }
    if (clips == m_clips) return;
    m_clips = clips;
    Q_EMIT clipsChanged();
}

void AnimationEditor::refreshControls()
{
    QVariantList controls;
    const CharacterHandle handle = m_editor.character();
    const int index = handle.isValid() ? handle.character->rig.nodeIndex(m_editor.selected()) : -1;
    if (index >= 0) {
        struct Range { const char16_t* property; double from, to, step, factor; int decimals; const char16_t* suffix; };
        static constexpr Range ranges[] = {{u"x", -60, 60, 0.5, 1, 1, u""},        {u"y", -60, 60, 0.5, 1, 1, u""},
                                           {u"rotation", -180, 180, 1, 1, 0, u"°"}, {u"scaleX", 0, 2, 0.01, 100, 0, u"%"},
                                           {u"scaleY", 0, 2, 0.01, 100, 0, u"%"},   {u"skewX", -0.6, 0.6, 0.01, 100, 0, u"%"},
                                           {u"opacity", 0, 1, 0.01, 100, 0, u"%"}};
        const auto add = [&](const QString& property, const Range& range) {
            const QString track = m_editor.selected() + u'.' + property;
            controls.append(QVariantMap{{u"track"_s, track},       {u"label"_s, readableProperty(track)},
                                        {u"from"_s, range.from},   {u"to"_s, range.to},
                                        {u"step"_s, range.step},   {u"factor"_s, range.factor},
                                        {u"decimals"_s, range.decimals}, {u"suffix"_s, QString::fromUtf16(range.suffix)}});
        };
        for (const MorphTarget& morph : handle.character->rig.nodes[static_cast<std::size_t>(index)].shape.morphs)
            add(u"morph."_s + morph.name, {u"", 0, 1, 0.01, 100, 0, u"%"});
        for (const Range& range : ranges) add(QString::fromUtf16(range.property), range);
    }
    if (controls == m_controls) return;
    m_controls = controls;
    Q_EMIT controlsChanged();
}

void AnimationEditor::openClip(const QString& clip)
{
    if (clip == m_clip || documentOf(m_seen, clip).isEmpty()) return;
    endGesture();
    m_clip = clip;
    m_selection.clear();
    m_selectedEvent = -1;
    m_time = 0.0;
    refresh();
    Q_EMIT clipChanged();
    Q_EMIT timeChanged();
}

// --- Whole animations -----------------------------------------------------------------------------------

QVariantMap AnimationEditor::settings() const
{
    const QJsonObject o = clipJson();
    return {{u"label"_s, readableClip(m_clip)},
            {u"loop"_s, o.value("loop"_L1).toBool()},
            {u"fps"_s, o.value("fps"_L1).toInt(kDefaultFps)},
            {u"fadeIn"_s, o.value("fadeIn"_L1).toDouble(0.15)},
            {u"fadeOut"_s, o.value("fadeOut"_L1).toDouble(0.2)},
            {u"blinks"_s, !o.value("suppressBlink"_L1).toBool()},
            {u"interruptible"_s, o.value("interruptible"_L1).toBool(true)}};
}

double AnimationEditor::duration() const { return clipJson().value("duration"_L1).toDouble(1.0); }
double AnimationEditor::frameLength() const { return 1.0 / std::clamp(clipJson().value("fps"_L1).toInt(kDefaultFps), 1, 120); }

double AnimationEditor::snapped(double time) const
{
    const double frame = frameLength();
    // The end counts as a frame even when the length is not a whole number of them.
    const double nearest = std::round(time / frame) * frame;
    return std::clamp(nearest > duration() - frame * 0.5 ? duration() : nearest, 0.0, duration());
}

bool AnimationEditor::editClip(const QString& label, const QString& gesture, const std::function<void(QJsonObject&)>& change)
{
    const QString path = documentOf(m_seen, m_clip);
    if (path.isEmpty()) return false;
    setPlaying(false);
    return m_editor.edit(label, gesture.isEmpty() ? gesture : u"clip."_s + m_clip + u'.' + gesture, [&](CharacterFiles& files) {
        QJsonObject document = files.document(path);
        QJsonObject clip = document.value(m_clip).toObject();
        change(clip);
        document[m_clip] = clip;
        files.documents[path] = document;
    });
}

bool AnimationEditor::editTracks(const QString& label, const QString& gesture, const std::function<void(QJsonObject&)>& change)
{
    return editClip(label, gesture, [&](QJsonObject& clip) {
        QJsonObject tracks = clip.value("tracks"_L1).toObject();
        change(tracks);
        clip["tracks"_L1] = tracks;
    });
}

void AnimationEditor::addClip(const QString& label, const QString& name, const QJsonObject& clip)
{
    const bool done = m_editor.edit(label, {}, [&](CharacterFiles& files) {
        QJsonObject document = files.document(kOwnAnimations);
        document[name] = clip;
        files.documents[kOwnAnimations] = document;
    });
    if (done) openClip(name);
}

namespace {

QSet<QString> namesIn(const CharacterFiles& files)
{
    QSet<QString> names;
    for (const auto& [path, document] : files.documents)
        if (path.startsWith(u"animations/"))
            for (const QString& name : document.keys()) names.insert(name);
    return names;
}

} // namespace

void AnimationEditor::create(const QString& name)
{
    if (!m_editor.isOpen() || name.trimmed().isEmpty()) return;
    addClip(tr("New animation"), uniqueName(name, namesIn(m_seen)), {{"duration"_L1, 1.5}, {"fps"_L1, kDefaultFps}, {"tracks"_L1, QJsonObject()}});
}

void AnimationEditor::duplicate()
{
    if (!m_clip.isEmpty()) addClip(tr("Duplicate animation"), uniqueName(tr("%1 copy").arg(readableClip(m_clip)), namesIn(m_seen)), clipJson());
}

void AnimationEditor::rename(const QString& name)
{
    const QString wanted = name.trimmed();
    if (m_clip.isEmpty() || wanted.isEmpty() || wanted == m_clip || wanted == readableClip(m_clip)) return;
    const QString from = m_clip, to = uniqueName(wanted, namesIn(m_seen)), path = documentOf(m_seen, from);
    const QString before = std::exchange(m_clip, to); // So that refresh() follows it.
    const bool done = m_editor.edit(tr("Rename animation"), {}, [&](CharacterFiles& files) {
        QJsonObject document = files.document(path);
        document[to] = document.value(from);
        document.remove(from);
        files.documents[path] = document;
        clip_uses::rename(files, from, to);
    });
    if (!done) m_clip = before;
    Q_EMIT clipChanged();
}

void AnimationEditor::remove()
{
    if (m_clip.isEmpty()) return;
    if (clip_uses::clipsOf(m_seen, u"idle"_s) == QStringList{m_clip}) {
        Q_EMIT m_editor.problem(tr("This animation is needed"), tr("Every Bud needs an animation for standing still. Choose another one for that first."));
        return;
    }
    const QString path = documentOf(m_seen, m_clip), clip = m_clip;
    m_editor.edit(tr("Delete animation"), {}, [&](CharacterFiles& files) {
        QJsonObject document = files.document(path);
        document.remove(clip);
        if (document.isEmpty()) files.documents.erase(path);
        else files.documents[path] = document;
        clip_uses::forget(files, clip);
    });
}

void AnimationEditor::set(const QString& key, const QVariant& value)
{
    editClip(tr("Change animation settings"), key, [&](QJsonObject& clip) {
        if (key == u"duration") clip["duration"_L1] = std::clamp(std::round(value.toDouble() * 100.0) / 100.0, 0.1, 60.0);
        else if (key == u"blinks") clip["suppressBlink"_L1] = !value.toBool();
        else clip[key] = QJsonValue::fromVariant(value);
    });
}

void AnimationEditor::reverse() { editClip(tr("Reverse"), {}, [](QJsonObject& clip) { clip = reversed(clip); }); }
void AnimationEditor::mirror() { editClip(tr("Mirror"), {}, [](QJsonObject& clip) { clip = clip_edits::mirrored(clip); }); }
void AnimationEditor::retime(qreal factor) { editClip(tr("Change speed"), {}, [&](QJsonObject& clip) { clip = retimed(clip, factor); }); }
void AnimationEditor::makeSeamless() { editClip(tr("Make the loop seamless"), {}, [](QJsonObject& clip) { clip = seamless(clip); }); }

int AnimationEditor::add(const CharacterFiles& pack)
{
    const CharacterHandle handle = m_editor.character();
    if (!handle.isValid()) return 0;
    QSet<QString> names = namesIn(m_seen);
    QJsonObject added;
    for (const auto& [path, document] : pack.documents) {
        if (!path.startsWith(u"animations/")) continue;
        for (auto it = document.begin(); it != document.end(); ++it) {
            QJsonObject clip = it.value().toObject();
            QJsonObject tracks = clip.value("tracks"_L1).toObject();
            for (const QString& track : tracks.keys())
                if (handle.character->rig.channelIndex(track) < 0) tracks.remove(track);
            if (tracks.isEmpty()) continue;
            clip["tracks"_L1] = tracks;
            const QString name = uniqueName(it.key(), names);
            names.insert(name);
            added[name] = clip;
        }
    }
    if (added.isEmpty()) return 0;
    const bool done = m_editor.edit(tr("Add animations"), {}, [&](CharacterFiles& files) {
        QJsonObject document = files.document(kOwnAnimations);
        for (auto it = added.begin(); it != added.end(); ++it) document[it.key()] = it.value();
        files.documents[kOwnAnimations] = document;
    });
    if (!done) return 0;
    openClip(added.begin().key());
    return static_cast<int>(added.size());
}

CharacterFiles AnimationEditor::packed() const
{
    CharacterFiles pack{readableClip(m_clip), {}};
    pack.documents[u"manifest.json"_s] = {{"formatVersion"_L1, 1}, {"name"_L1, readableClip(m_clip)}, {"creator"_L1, m_editor.details().value(u"creator"_s).toString()}};
    pack.documents[u"animations/animations.json"_s] = {{readableClip(m_clip), clipJson()}};
    return pack;
}

// --- When it plays ----------------------------------------------------------------------------------------

QVariantList AnimationEditor::uses() const
{
    QVariantList result;
    for (const QString& slot : clip_uses::slotsOf(m_seen, m_clip)) {
        if (!clip_uses::standardSlots().contains(slot)) continue;
        QStringList others;
        for (const QString& clip : clip_uses::clipsOf(m_seen, slot))
            if (clip != m_clip) others << readableClip(clip);
        result.append(QVariantMap{{u"slot"_s, slot}, {u"label"_s, clip_uses::slotLabel(slot)}, {u"others"_s, others.join(u", "_s)}});
    }
    return result;
}

QVariantList AnimationEditor::otherUses() const
{
    const QStringList current = clip_uses::slotsOf(m_seen, m_clip);
    QVariantList result;
    for (const QString& slot : clip_uses::standardSlots())
        if (!current.contains(slot)) result.append(QVariantMap{{u"value"_s, slot}, {u"label"_s, clip_uses::slotLabel(slot)}});
    return result;
}

bool AnimationEditor::isInMenu() const { return clip_uses::isInMenu(m_seen, m_clip); }
bool AnimationEditor::isSpontaneous() const { return clip_uses::isSpontaneous(m_seen, m_clip); }

void AnimationEditor::assign(const QString& slot, bool exclusive)
{
    m_editor.edit(tr("Use for %1").arg(clip_uses::slotLabel(slot).toLower()), {}, [&](CharacterFiles& files) { clip_uses::assign(files, m_clip, slot, exclusive); });
}

void AnimationEditor::unassign(const QString& slot)
{
    if (slot == u"idle" && clip_uses::clipsOf(m_seen, slot).size() < 2) {
        Q_EMIT m_editor.problem(tr("This animation is needed"), tr("Every Bud needs an animation for standing still. Choose another one for that first."));
        return;
    }
    m_editor.edit(tr("Stop using for %1").arg(clip_uses::slotLabel(slot).toLower()), {}, [&](CharacterFiles& files) { clip_uses::unassign(files, m_clip, slot); });
}

void AnimationEditor::setInMenu(bool on)
{
    m_editor.edit(tr("Change the Interact menu"), {}, [&](CharacterFiles& files) { clip_uses::setInMenu(files, m_clip, readableClip(m_clip), on); });
}

void AnimationEditor::setSpontaneous(bool on)
{
    m_editor.edit(tr("Change behaviour"), {}, [&](CharacterFiles& files) { clip_uses::setSpontaneous(files, m_clip, on); });
}

} // namespace deskbud
