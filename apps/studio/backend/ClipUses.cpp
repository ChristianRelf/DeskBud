#include "ClipUses.h"

#include "ClipEdits.h"

#include <QCoreApplication>
#include <QJsonArray>

#include <algorithm>

namespace deskbud::clip_uses {

using namespace Qt::StringLiterals;

namespace {

const QString kCharacter = u"character.json"_s;
const QString kBehaviours = u"behaviours/default.json"_s;
const QString kOwnSlot = u"my."_s; // Slots Studio creates so that one animation can be asked for.

struct SlotName {
    const char16_t* slot;
    const char* label;
};
constexpr SlotName kSlots[] = {
    {u"idle", QT_TRANSLATE_NOOP("ClipUses", "Standing still")},
    {u"walk", QT_TRANSLATE_NOOP("ClipUses", "Walking")},
    {u"run", QT_TRANSLATE_NOOP("ClipUses", "Running")},
    {u"sit", QT_TRANSLATE_NOOP("ClipUses", "Sitting")},
    {u"fallAsleep", QT_TRANSLATE_NOOP("ClipUses", "Falling asleep")},
    {u"sleep", QT_TRANSLATE_NOOP("ClipUses", "Sleeping")},
    {u"wake", QT_TRANSLATE_NOOP("ClipUses", "Waking up")},
    {u"held", QT_TRANSLATE_NOOP("ClipUses", "Being held")},
    {u"rise", QT_TRANSLATE_NOOP("ClipUses", "Flying up")},
    {u"fall", QT_TRANSLATE_NOOP("ClipUses", "Falling")},
    {u"tumble", QT_TRANSLATE_NOOP("ClipUses", "Tumbling")},
    {u"land", QT_TRANSLATE_NOOP("ClipUses", "Landing")},
    {u"poke", QT_TRANSLATE_NOOP("ClipUses", "Being poked")},
    {u"pokeAnnoyed", QT_TRANSLATE_NOOP("ClipUses", "Poked too often")},
    {u"blink", QT_TRANSLATE_NOOP("ClipUses", "Blinking")},
    {u"emotion.happy", QT_TRANSLATE_NOOP("ClipUses", "Feeling happy")},
    {u"emotion.excited", QT_TRANSLATE_NOOP("ClipUses", "Feeling excited")},
    {u"emotion.playful", QT_TRANSLATE_NOOP("ClipUses", "Feeling playful")},
    {u"emotion.curious", QT_TRANSLATE_NOOP("ClipUses", "Feeling curious")},
    {u"emotion.bored", QT_TRANSLATE_NOOP("ClipUses", "Feeling bored")},
    {u"emotion.tired", QT_TRANSLATE_NOOP("ClipUses", "Feeling tired")},
    {u"emotion.annoyed", QT_TRANSLATE_NOOP("ClipUses", "Feeling annoyed")},
    {u"emotion.sad", QT_TRANSLATE_NOOP("ClipUses", "Feeling sad")},
    {u"emotion.surprised", QT_TRANSLATE_NOOP("ClipUses", "Feeling surprised")},
    {u"emotion.sleeping", QT_TRANSLATE_NOOP("ClipUses", "Face while asleep")},
};

QStringList namesIn(const QJsonValue& action)
{
    if (action.isString()) return {action.toString()};
    QStringList names;
    for (const QJsonValue& v : action.toArray()) names << v.toString();
    return names;
}

QJsonObject actionsOf(const CharacterFiles& files) { return files.document(kCharacter).value("actions"_L1).toObject(); }

template <typename F>
void changeDocument(CharacterFiles& files, const QString& path, F&& change)
{
    QJsonObject document = files.document(path);
    change(document);
    if (document != files.document(path)) files.documents[path] = document;
}

void dropFromBehaviours(CharacterFiles& files, const QString& slot)
{
    changeDocument(files, kBehaviours, [&](QJsonObject& o) {
        QJsonArray kept;
        for (const QJsonValue& v : o.value("behaviours"_L1).toArray()) {
            QJsonObject rule = v.toObject();
            QJsonArray actions = rule.value("actions"_L1).toArray();
            const qsizetype before = actions.size();
            for (qsizetype i = actions.size() - 1; i >= 0; --i)
                if (actions.at(i).toString() == slot) actions.removeAt(i);
            if (before > 0 && actions.isEmpty()) continue; // Nothing left for it to do.
            if (before != actions.size()) rule["actions"_L1] = actions;
            kept.append(rule);
        }
        if (o.contains("behaviours"_L1)) o["behaviours"_L1] = kept;
    });
}

void dropFromMenu(CharacterFiles& files, const QString& slot)
{
    changeDocument(files, kCharacter, [&](QJsonObject& o) {
        QJsonArray kept;
        for (const QJsonValue& v : o.value("menu"_L1).toArray())
            if (v.toObject().value("action"_L1).toString() != slot) kept.append(v);
        if (o.contains("menu"_L1)) o["menu"_L1] = kept;
    });
}

// An action without animations disappears, together with everything that asked for it.
void setClips(CharacterFiles& files, const QString& slot, const QStringList& clips)
{
    changeDocument(files, kCharacter, [&](QJsonObject& o) {
        QJsonObject actions = o.value("actions"_L1).toObject();
        if (clips.isEmpty()) actions.remove(slot);
        else actions[slot] = clips.size() == 1 ? QJsonValue(clips.front()) : QJsonValue(QJsonArray::fromStringList(clips));
        o["actions"_L1] = actions;
    });
    if (!clips.isEmpty() || files.document(kCharacter).value("fallbacks"_L1).toObject().contains(slot)) return;
    dropFromMenu(files, slot);
    dropFromBehaviours(files, slot);
}

// Every slot that plays nothing but this animation, so asking for the slot asks for the animation.
QStringList slotsAloneWith(const CharacterFiles& files, const QString& clip)
{
    QStringList result;
    const QJsonObject actions = actionsOf(files);
    for (auto it = actions.begin(); it != actions.end(); ++it)
        if (namesIn(it.value()) == QStringList{clip}) result << it.key();
    return result;
}

bool isInMenuAs(const CharacterFiles& files, const QString& slot)
{
    for (const QJsonValue& v : files.document(kCharacter).value("menu"_L1).toArray())
        if (v.toObject().value("action"_L1).toString() == slot) return true;
    return false;
}

bool isBehaviour(const CharacterFiles& files, const QString& slot)
{
    for (const QJsonValue& v : files.document(kBehaviours).value("behaviours"_L1).toArray())
        if (v.toObject().value("actions"_L1).toArray().contains(slot)) return true;
    return false;
}

QString slotToAskFor(CharacterFiles& files, const QString& clip)
{
    // An action such as "wave" serves; a moment such as "walk" does not.
    for (const QString& slot : slotsAloneWith(files, clip))
        if (!standardSlots().contains(slot)) return slot;
    const QString slot = kOwnSlot + clip;
    setClips(files, slot, {clip});
    return slot;
}

void tidyOwnSlot(CharacterFiles& files, const QString& clip)
{
    const QString slot = kOwnSlot + clip;
    if (actionsOf(files).contains(slot) && !isInMenuAs(files, slot) && !isBehaviour(files, slot)) setClips(files, slot, {});
}

} // namespace

QStringList standardSlots()
{
    static const QStringList slots = [] {
        QStringList list;
        for (const SlotName& name : kSlots) list << QString::fromUtf16(name.slot);
        return list;
    }();
    return slots;
}

QString slotLabel(const QString& slot)
{
    for (const SlotName& name : kSlots)
        if (slot == QStringView(name.slot)) return QCoreApplication::translate("ClipUses", name.label);
    return clip_edits::readableClip(slot);
}

QStringList clipsOf(const CharacterFiles& files, const QString& slot) { return namesIn(actionsOf(files).value(slot)); }

QStringList slotsOf(const CharacterFiles& files, const QString& clip)
{
    QStringList result;
    const QJsonObject actions = actionsOf(files);
    for (auto it = actions.begin(); it != actions.end(); ++it)
        if (!it.key().startsWith(kOwnSlot) && namesIn(it.value()).contains(clip)) result << it.key();
    return result;
}

void assign(CharacterFiles& files, const QString& clip, const QString& slot, bool exclusive)
{
    QStringList clips = exclusive ? QStringList() : clipsOf(files, slot);
    if (!clips.contains(clip)) clips << clip;
    setClips(files, slot, clips);
}

void unassign(CharacterFiles& files, const QString& clip, const QString& slot)
{
    QStringList clips = clipsOf(files, slot);
    clips.removeAll(clip);
    setClips(files, slot, clips);
}

bool isInMenu(const CharacterFiles& files, const QString& clip)
{
    return std::ranges::any_of(slotsAloneWith(files, clip), [&](const QString& slot) { return isInMenuAs(files, slot); });
}

void setInMenu(CharacterFiles& files, const QString& clip, const QString& label, bool on)
{
    if (on) {
        const QString slot = slotToAskFor(files, clip);
        changeDocument(files, kCharacter, [&](QJsonObject& o) {
            QJsonArray menu = o.value("menu"_L1).toArray();
            menu.append(QJsonObject{{"action"_L1, slot}, {"label"_L1, label}});
            o["menu"_L1] = menu;
        });
        return;
    }
    for (const QString& slot : slotsAloneWith(files, clip)) dropFromMenu(files, slot);
    tidyOwnSlot(files, clip);
}

bool isSpontaneous(const CharacterFiles& files, const QString& clip)
{
    return std::ranges::any_of(slotsAloneWith(files, clip), [&](const QString& slot) { return isBehaviour(files, slot); });
}

void setSpontaneous(CharacterFiles& files, const QString& clip, bool on)
{
    if (on) {
        const QString slot = slotToAskFor(files, clip);
        changeDocument(files, kBehaviours, [&](QJsonObject& o) {
            QJsonArray list = o.value("behaviours"_L1).toArray();
            list.append(QJsonObject{{"id"_L1, slot},
                                    {"kind"_L1, "action"_L1},
                                    {"weight"_L1, 0.6},
                                    {"cooldown"_L1, QJsonArray{25, 80}},
                                    {"duration"_L1, QJsonArray{1, 2}},
                                    {"actions"_L1, QJsonArray{slot}}});
            o["behaviours"_L1] = list;
        });
        return;
    }
    for (const QString& slot : slotsAloneWith(files, clip)) dropFromBehaviours(files, slot);
    tidyOwnSlot(files, clip);
}

void rename(CharacterFiles& files, const QString& from, const QString& to)
{
    const bool menu = isInMenu(files, from);
    const bool own = actionsOf(files).contains(kOwnSlot + from);
    const bool behaviour = own && isBehaviour(files, kOwnSlot + from);
    if (own) { // The slot carries the old name, so it is made again.
        if (isInMenuAs(files, kOwnSlot + from)) dropFromMenu(files, kOwnSlot + from);
        dropFromBehaviours(files, kOwnSlot + from);
        setClips(files, kOwnSlot + from, {});
    }
    const QJsonObject actions = actionsOf(files);
    for (auto it = actions.begin(); it != actions.end(); ++it) {
        QStringList clips = namesIn(it.value());
        const qsizetype at = clips.indexOf(from);
        if (at < 0) continue;
        clips[at] = to;
        setClips(files, it.key(), clips);
    }
    if (own && menu) setInMenu(files, to, clip_edits::readableClip(to), true);
    if (behaviour) setSpontaneous(files, to, true);
}

void forget(CharacterFiles& files, const QString& clip)
{
    const QJsonObject actions = actionsOf(files);
    for (auto it = actions.begin(); it != actions.end(); ++it)
        if (namesIn(it.value()).contains(clip)) unassign(files, clip, it.key());
}

} // namespace deskbud::clip_uses
