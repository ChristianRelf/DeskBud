#include "ClipEdits.h"

#include "RigEdits.h"

#include <QCoreApplication>
#include <QJsonArray>

#include <algorithm>
#include <cmath>
#include <functional>

namespace deskbud::clip_edits {

using namespace Qt::StringLiterals;

namespace {

double tidy(double v, double steps) { return std::round(v * steps) / steps; }

// The same movement seen backwards.
QJsonValue reversedEasing(const QJsonValue& easing)
{
    static const QHash<QString, QString> opposites{{u"in"_s, u"out"_s}, {u"out"_s, u"in"_s}, {u"back"_s, u"anticipate"_s}, {u"anticipate"_s, u"back"_s}};
    if (easing.isString()) return opposites.value(easing.toString(), easing.toString());
    const QJsonArray a = easing.toArray();
    if (a.size() != 4) return easing;
    return QJsonArray{tidy(1.0 - a.at(2).toDouble(), 1e4), tidy(1.0 - a.at(3).toDouble(), 1e4), tidy(1.0 - a.at(0).toDouble(), 1e4), tidy(1.0 - a.at(1).toDouble(), 1e4)};
}

double durationOf(const QJsonObject& clip) { return clip.value("duration"_L1).toDouble(1.0); }

QJsonObject withEachTrack(QJsonObject clip, const std::function<void(Keys&)>& change)
{
    QJsonObject tracks = clip.value("tracks"_L1).toObject();
    for (const QString& name : tracks.keys()) {
        Keys keys = keysOf(tracks.value(name));
        change(keys);
        tracks[name] = toJson(keys);
    }
    clip["tracks"_L1] = tracks;
    return clip;
}

QJsonObject withEventTimes(QJsonObject clip, const std::function<double(double)>& change)
{
    if (!clip.contains("events"_L1)) return clip;
    std::vector<QJsonArray> events;
    for (const QJsonValue& v : clip.value("events"_L1).toArray()) events.push_back({tidy(change(v.toArray().at(0).toDouble()), 1e4), v.toArray().at(1)});
    std::ranges::stable_sort(events, {}, [](const QJsonArray& e) { return e.at(0).toDouble(); });
    QJsonArray list;
    for (const QJsonArray& event : events) list.append(event);
    clip["events"_L1] = list;
    return clip;
}

} // namespace

Keys keysOf(const QJsonValue& track)
{
    if (track.isDouble()) return {{0.0, track.toDouble(), QJsonValue::Undefined}};
    Keys keys;
    for (const QJsonValue& v : track.toArray()) {
        const QJsonArray a = v.toArray();
        keys.push_back({a.at(0).toDouble(), a.at(1).toDouble(), a.size() > 2 ? a.at(2) : QJsonValue(QJsonValue::Undefined)});
    }
    return keys;
}

QJsonValue toJson(const Keys& keys)
{
    if (keys.size() == 1 && keys.front().time <= kSameTime) return tidy(keys.front().value, 1e4);
    QJsonArray list;
    for (const Key& key : keys) {
        QJsonArray entry{tidy(key.time, 1e4), tidy(key.value, 1e4)};
        if (!key.easing.isUndefined()) entry.append(key.easing);
        list.append(entry);
    }
    return list;
}

void insertKey(Keys& keys, const Key& key)
{
    std::erase_if(keys, [&](const Key& k) { return std::abs(k.time - key.time) < kSameTime; });
    keys.insert(std::ranges::upper_bound(keys, key.time, {}, &Key::time), key);
}

double neutralOf(const QString& track)
{
    static const QSet<QString> factors{u"scaleX"_s, u"scaleY"_s, u"opacity"_s, u"red"_s, u"green"_s, u"blue"_s};
    return factors.contains(track.section(u'.', 1)) ? 1.0 : 0.0;
}

bool flipsWhenMirrored(const QString& track)
{
    const QString property = track.section(u'.', 1);
    return property == u"x" || property == u"rotation" || property == u"skewX";
}

QString mirrorOfTrack(const QString& track)
{
    const QString part = rig_edits::mirrorOf(track.section(u'.', 0, 0));
    return part.isEmpty() ? track : part + u'.' + track.section(u'.', 1);
}

QJsonObject reversed(QJsonObject clip)
{
    const double duration = durationOf(clip);
    clip = withEachTrack(std::move(clip), [&](Keys& keys) {
        if (keys.size() == 1) return;
        // An easing belongs to the key a segment starts from, which is now the one at its other end.
        Keys result;
        for (std::size_t i = keys.size(); i-- > 0;)
            result.push_back({duration - keys[i].time, keys[i].value, i > 0 ? reversedEasing(keys[i - 1].easing) : QJsonValue(QJsonValue::Undefined)});
        keys = std::move(result);
    });
    return withEventTimes(std::move(clip), [&](double time) { return duration - time; });
}

QJsonObject mirrored(QJsonObject clip)
{
    const QJsonObject tracks = clip.value("tracks"_L1).toObject();
    QJsonObject result;
    for (auto it = tracks.begin(); it != tracks.end(); ++it) {
        Keys keys = keysOf(it.value());
        if (flipsWhenMirrored(it.key()))
            for (Key& key : keys) key.value = -key.value;
        result[mirrorOfTrack(it.key())] = toJson(keys);
    }
    clip["tracks"_L1] = result;
    return clip;
}

QJsonObject retimed(QJsonObject clip, double factor)
{
    clip["duration"_L1] = tidy(durationOf(clip) * factor, 1e4);
    clip = withEachTrack(std::move(clip), [&](Keys& keys) {
        for (Key& key : keys) key.time *= factor;
    });
    return withEventTimes(std::move(clip), [&](double time) { return time * factor; });
}

QJsonObject seamless(QJsonObject clip)
{
    const double duration = durationOf(clip);
    return withEachTrack(std::move(clip), [&](Keys& keys) {
        if (keys.size() > 1) insertKey(keys, {duration, keys.front().value, QJsonValue::Undefined});
    });
}

QString readableClip(const QString& id)
{
    if (id.contains(u' ')) return id; // Named by a person.
    QString text;
    for (const QChar c : id) {
        if (c.isUpper() && !text.isEmpty()) text += u' ';
        text += c == u'_' ? QChar(u' ') : c.toLower();
    }
    return text.left(1).toUpper() + text.mid(1);
}

QString readableProperty(const QString& track)
{
    const QString property = track.section(u'.', 1);
    if (property.startsWith(u"morph.")) return readableClip(property.mid(6));
    const auto tr = [](const char* text) { return QCoreApplication::translate("AnimationEditor", text); };
    static const QHash<QString, QString> names{
        {u"x"_s, tr("Across")},      {u"y"_s, tr("Down")},        {u"rotation"_s, tr("Turn")},   {u"scaleX"_s, tr("Width")}, {u"scaleY"_s, tr("Height")},
        {u"skewX"_s, tr("Slant")},   {u"opacity"_s, tr("Opacity")}, {u"red"_s, tr("Red")},       {u"green"_s, tr("Green")},  {u"blue"_s, tr("Blue")}};
    return names.value(property, property);
}

QString uniqueName(const QString& wanted, const QSet<QString>& taken)
{
    const QString base = wanted.trimmed().left(70);
    if (!taken.contains(base)) return base;
    for (int number = 2;; ++number)
        if (const QString name = u"%1 %2"_s.arg(base).arg(number); !taken.contains(name)) return name;
}

} // namespace deskbud::clip_edits
