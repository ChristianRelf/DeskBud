#include "CharacterEditor.h"

#include "RigEdits.h"
#include "assets/CharacterLoader.h"

#include <QFile>
#include <QJsonDocument>

#include <algorithm>
#include <cmath>

namespace deskbud {

using namespace Qt::StringLiterals;
using namespace rig_edits;

namespace {

const QString kManifest = u"manifest.json"_s;
const QString kRig = u"rig.json"_s;
const QString kStartingPoint = u"deskbud.bub"_s;

QJsonArray componentsOf(const CharacterFiles& files) { return files.document(kRig).value("components"_L1).toArray(); }

} // namespace

CharacterEditor::CharacterEditor(CharacterCatalog& catalog, QObject* parent) : QObject(parent), m_catalog(catalog)
{
    loadTemplates();
    connect(this, &CharacterEditor::changed, this, &CharacterEditor::selectedPartChanged);
    connect(this, &CharacterEditor::selectionChanged, this, &CharacterEditor::selectedPartChanged);
}

void CharacterEditor::loadTemplates()
{
    QFile file(u":/studio/parts.json"_s);
    if (!file.open(QIODevice::ReadOnly)) return;
    m_templates = QJsonDocument::fromJson(file.readAll()).array();
    for (const QJsonValue& v : m_templates) {
        const QJsonObject t = v.toObject();
        m_templateList.append(QVariantMap{{u"id"_s, t.value("id"_L1).toString()},
                                          {u"label"_s, t.value("label"_L1).toString()},
                                          {u"character"_s, QVariant::fromValue(pictureOf(t.value("components"_L1).toArray()))}});
    }
}

// --- Opening and saving -----------------------------------------------------------------------------

bool CharacterEditor::openCharacter(const QString& id)
{
    auto files = readCharacterFiles(m_catalog.directoryOf(id));
    if (!files) {
        Q_EMIT problem(tr("This Bud could not be opened"), files.error().message);
        return false;
    }
    // Characters shipped with DeskBud are never overwritten; saving makes a copy.
    start(std::move(*files), id, m_catalog.isBuiltIn(id) ? QString() : m_catalog.directoryOf(id), false);
    return m_id == id;
}

void CharacterEditor::createNew()
{
    auto files = readCharacterFiles(m_catalog.directoryOf(kStartingPoint));
    if (!files) {
        Q_EMIT problem(tr("A new Bud could not be started"), files.error().message);
        return;
    }
    QJsonObject manifest = files->document(kManifest);
    manifest["name"_L1] = tr("New Bud");
    manifest["creator"_L1] = QString();
    manifest["description"_L1] = QString();
    files->documents[kManifest] = manifest;
    start(std::move(*files), {}, {}, true);
}

void CharacterEditor::start(CharacterFiles files, const QString& id, const QString& directory, bool unsaved)
{
    auto loaded = loadCharacter(files);
    if (!loaded) {
        Q_EMIT problem(tr("This Bud could not be opened"), loaded.error().message);
        return;
    }
    m_saved = unsaved ? CharacterFiles() : files;
    m_history.clear();
    m_history.push_back({std::move(files), {}, {}});
    m_position = 0;
    m_id = id;
    m_directory = directory;
    m_selected.clear();
    m_gesture.clear();
    show(*loaded);
    Q_EMIT documentChanged();
    Q_EMIT selectionChanged();
}

void CharacterEditor::closeCharacter()
{
    m_history.clear();
    m_position = -1;
    m_id.clear();
    m_directory.clear();
    m_selected.clear();
    m_character = {};
    m_parts.clear();
    m_palette.clear();
    Q_EMIT documentChanged();
    Q_EMIT partsChanged();
    Q_EMIT paletteChanged();
    Q_EMIT changed();
    Q_EMIT selectionChanged();
}

bool CharacterEditor::save(const QString& name)
{
    if (!isOpen()) return false;
    const bool isNew = needsName();
    CharacterFiles next = files();
    QString directory = m_directory;
    if (isNew) {
        if (name.trimmed().isEmpty()) return false;
        directory = claimIdentity(next, name.trimmed(), m_catalog.data().characters(), false);
    }
    if (const auto written = writeCharacterFiles(next, directory, m_catalog.data().staging()); !written) {
        Q_EMIT problem(tr("Your changes were not saved"), written.error().message);
        return false;
    }

    const QJsonObject manifest = next.document(kManifest);
    if (isNew) {
        m_directory = directory;
        m_id = manifest.value("id"_L1).toString();
        // Undoing past this point must not bring back the identity of the original.
        for (Step& step : m_history) {
            step.files.documents[kManifest]["id"_L1] = manifest.value("id"_L1);
            step.files.documents[kManifest]["name"_L1] = manifest.value("name"_L1);
        }
        if (auto loaded = loadCharacter(files())) show(*loaded);
        Q_EMIT documentChanged();
    }
    m_saved = files();
    endGesture();
    Q_EMIT changed();
    Q_EMIT saved(m_id, manifest.value("name"_L1).toString(), isNew);
    return true;
}

// --- History ------------------------------------------------------------------------------------------

bool CharacterEditor::edit(const QString& label, const QString& gesture, const std::function<void(CharacterFiles&)>& change)
{
    if (!isOpen()) return false;
    CharacterFiles next = files();
    change(next);
    if (next == files()) return false;
    auto loaded = loadCharacter(next);
    if (!loaded) {
        Q_EMIT problem(tr("That change is not possible"), loaded.error().message.section(u'\n', 0, 0));
        return false;
    }

    m_history.resize(static_cast<std::size_t>(m_position) + 1);
    const bool continues = !gesture.isEmpty() && gesture == m_gesture && m_position > 0;
    if (continues) {
        m_history.back().files = std::move(next);
    } else {
        m_history.push_back({std::move(next), label, m_selected});
        if (m_history.size() > kMaxHistory) m_history.erase(m_history.begin());
        m_position = static_cast<int>(m_history.size()) - 1;
    }
    m_gesture = gesture;
    show(*loaded);
    return true;
}

void CharacterEditor::travel(int steps)
{
    const int target = m_position + steps;
    if (!isOpen() || target < 0 || target >= static_cast<int>(m_history.size())) return;
    // Return to the part the change was about, so its effect is visible.
    const QString selection = m_history[static_cast<std::size_t>(std::max(m_position, target))].selection;
    m_position = target;
    endGesture();
    if (auto loaded = loadCharacter(files())) show(*loaded);
    if (!selection.isEmpty() && !component(selection).isEmpty()) select(selection);
}

void CharacterEditor::show(CharacterPtr character)
{
    m_character = {std::move(character)};
    refreshLists();
    if (!m_selected.isEmpty() && component(m_selected).isEmpty()) select({});
    Q_EMIT changed();
}

void CharacterEditor::refreshLists()
{
    QVariantList palette;
    for (const QString& name : files().document(kRig).value("palette"_L1).toObject().keys())
        palette.append(QVariantMap{{u"name"_s, name}, {u"label"_s, readable(name)}});
    if (palette != m_palette) {
        m_palette = palette;
        Q_EMIT paletteChanged();
    }

    // Children follow their parent, indented, in file order.
    const QJsonArray components = componentsOf(files());
    QVariantList parts;
    const auto collect = [&](const auto& self, const QString& parent, int depth) -> void {
        for (const QJsonValue& v : components) {
            const QJsonObject c = v.toObject();
            if (c.value("parent"_L1).toString() != parent) continue;
            const QString id = c.value("id"_L1).toString();
            parts.append(QVariantMap{{u"part"_s, id}, {u"label"_s, readable(id)}, {u"depth"_s, depth}, {u"hidden"_s, c.value("hidden"_L1).toBool()}});
            self(self, id, depth + 1);
        }
    };
    collect(collect, {}, 0);
    if (parts != m_parts) {
        m_parts = parts;
        Q_EMIT partsChanged();
    }
}

bool CharacterEditor::editDocument(const QString& label, const QString& gesture, const QString& path, const std::function<void(QJsonObject&)>& change)
{
    return edit(label, gesture, [&](CharacterFiles& files) {
        QJsonObject document = files.document(path);
        change(document);
        files.documents[path] = document;
    });
}

// --- Whole character -----------------------------------------------------------------------------------

QVariantMap CharacterEditor::details() const { return isOpen() ? files().document(kManifest).toVariantMap() : QVariantMap(); }

void CharacterEditor::setDetail(const QString& key, const QString& text)
{
    if (key == u"name" && text.trimmed().isEmpty()) return;
    editDocument(tr("Edit details"), u"detail."_s + key, kManifest, [&](QJsonObject& o) { o[key] = text; });
}

QVariantMap CharacterEditor::paletteColours() const
{
    return isOpen() ? files().document(kRig).value("palette"_L1).toObject().toVariantMap() : QVariantMap();
}

void CharacterEditor::setPaletteColour(const QString& name, const QColor& colour)
{
    editDocument(tr("Change %1 colour").arg(readable(name).toLower()), u"palette."_s + name, kRig, [&](QJsonObject& rig) {
        QJsonObject palette = rig.value("palette"_L1).toObject();
        palette[name] = colour.name(QColor::HexRgb);
        rig["palette"_L1] = palette;
    });
}

void CharacterEditor::applyPalette(const QVariantMap& colours)
{
    editDocument(tr("Apply colours"), {}, kRig, [&](QJsonObject& rig) {
        QJsonObject palette = rig.value("palette"_L1).toObject();
        for (auto it = colours.begin(); it != colours.end(); ++it)
            if (palette.contains(it.key())) palette[it.key()] = it.value().toString();
        rig["palette"_L1] = palette;
    });
}

QVariantMap CharacterEditor::traits() const
{
    QVariantMap result;
    if (!m_character.isValid()) return result;
    for (int i = 0; i < static_cast<int>(Trait::Count); ++i) {
        const auto trait = static_cast<Trait>(i);
        result.insert(traitName(trait).toString(), m_character.character->personality[trait]);
    }
    return result;
}

void CharacterEditor::setTrait(const QString& trait, qreal value)
{
    editDocument(tr("Change %1").arg(trait), u"trait."_s + trait, u"personality.json"_s, [&](QJsonObject& o) {
        QJsonObject traits = o.value("traits"_L1).toObject();
        traits[trait] = std::round(value);
        o["traits"_L1] = traits;
    });
}

void CharacterEditor::applyTraits(const QVariantMap& traits)
{
    editDocument(tr("Change personality"), {}, u"personality.json"_s, [&](QJsonObject& o) { o["traits"_L1] = QJsonObject::fromVariantMap(traits); });
}

QVariantMap CharacterEditor::physics() const
{
    if (!m_character.isValid()) return {};
    const PhysicsSettings& p = m_character.character->physics;
    return {{u"gravity"_s, p.gravity},           {u"bounciness"_s, p.bounciness},         {u"airResistance"_s, p.airResistance},
            {u"impactSquash"_s, p.impactSquash}, {u"jellyFrequency"_s, p.jellyFrequency}, {u"jellyDamping"_s, p.jellyDamping},
            {u"friction"_s, p.friction}};
}

void CharacterEditor::setPhysics(const QString& key, qreal value)
{
    editDocument(tr("Change movement"), u"physics."_s + key, u"physics.json"_s, [&](QJsonObject& o) { o[key] = value; });
}

QVariantMap CharacterEditor::interaction() const
{
    if (!m_character.isValid()) return {};
    const InteractionSettings& i = m_character.character->interaction;
    return {{u"draggable"_s, i.draggable}, {u"pettable"_s, i.pettable}, {u"pokeable"_s, i.pokeable}, {u"doubleClick"_s, i.doubleClickAction}};
}

void CharacterEditor::setInteraction(const QString& key, const QVariant& value)
{
    editDocument(tr("Change interactions"), {}, u"character.json"_s, [&](QJsonObject& o) {
        QJsonObject interaction = o.value("interaction"_L1).toObject();
        interaction[key] = QJsonValue::fromVariant(value);
        o["interaction"_L1] = interaction;
    });
}

QVariantList CharacterEditor::actions() const
{
    QVariantList result;
    if (m_character.isValid())
        for (const MenuAction& action : m_character.character->menuActions) result.append(QVariantMap{{u"slot"_s, action.slot}, {u"label"_s, action.label}});
    return result;
}

// --- Parts ------------------------------------------------------------------------------------------------

void CharacterEditor::select(const QString& part)
{
    if (part == m_selected) return;
    m_selected = part;
    endGesture();
    Q_EMIT selectionChanged();
}

void CharacterEditor::setSymmetric(bool symmetric)
{
    if (symmetric == m_symmetric) return;
    m_symmetric = symmetric;
    Q_EMIT selectionChanged();
}

QString CharacterEditor::partner() const
{
    const QString mirror = m_symmetric ? mirrorOf(m_selected) : QString();
    return !mirror.isEmpty() && !component(mirror).isEmpty() ? mirror : QString();
}

QJsonObject CharacterEditor::component(const QString& id) const
{
    if (!isOpen()) return {};
    const QJsonArray components = componentsOf(files());
    const qsizetype i = indexOf(components, id);
    return i < 0 ? QJsonObject() : components.at(i).toObject();
}

QVariantMap CharacterEditor::part() const
{
    const QJsonObject c = component(m_selected);
    if (c.isEmpty()) return {};
    const QJsonObject shape = c.value("shape"_L1).toObject();
    const QString fill = baseColour(shape.value("fill"_L1));
    const QString stroke = baseColour(shape.value("stroke"_L1).toObject().value("colour"_L1));
    const QVariantMap palette = paletteColours();
    const auto shown = [&](const QString& base) { return base.startsWith(u'$') ? palette.value(base.mid(1)).toString() : base; };
    const double width = entry(c, u"scale"_s, 0, 1), height = entry(c, u"scale"_s, 1, 1);
    return {{u"label"_s, readable(m_selected)},
            {u"x"_s, entry(c, u"position"_s, 0, 0)},
            {u"y"_s, entry(c, u"position"_s, 1, 0)},
            {u"width"_s, width},
            {u"height"_s, height},
            {u"size"_s, (std::abs(width) + std::abs(height)) * 0.5},
            {u"rotation"_s, c.value("rotation"_L1).toDouble(0)},
            {u"opacity"_s, c.value("opacity"_L1).toDouble(1)},
            {u"hidden"_s, c.value("hidden"_L1).toBool()},
            {u"fill"_s, shown(fill)},
            {u"fillSource"_s, fill}, // "$name" while it follows the palette.
            {u"stroke"_s, shown(stroke)},
            {u"strokeSource"_s, stroke},
            {u"removable"_s, !referencedParts(files()).contains(m_selected)}};
}

void CharacterEditor::editParts(const QString& label, const QString& gesture, const std::function<void(QJsonObject&, bool)>& change)
{
    if (m_selected.isEmpty()) return;
    const QString other = partner();
    editDocument(label, gesture.isEmpty() ? gesture : m_selected + u'.' + gesture, kRig, [&](QJsonObject& rig) {
        QJsonArray components = rig.value("components"_L1).toArray();
        const auto apply = [&](const QString& id, bool mirrored) {
            const qsizetype i = indexOf(components, id);
            if (i < 0) return;
            QJsonObject c = components.at(i).toObject();
            change(c, mirrored);
            components[i] = c;
        };
        apply(m_selected, false);
        if (!other.isEmpty()) apply(other, true);
        rig["components"_L1] = components;
    });
}

void CharacterEditor::setPartValue(const QString& key, qreal value)
{
    const QVariantMap before = part();
    const double delta = value - before.value(key).toDouble();
    editParts(tr("Adjust %1").arg(before.value(u"label"_s).toString().toLower()), key, [&](QJsonObject& c, bool mirrored) {
        const double x = entry(c, u"position"_s, 0, 0), y = entry(c, u"position"_s, 1, 0);
        const double w = entry(c, u"scale"_s, 0, 1), h = entry(c, u"scale"_s, 1, 1);
        if (key == u"x") c["position"_L1] = rounded(x + (mirrored ? -delta : delta), y);
        else if (key == u"y") c["position"_L1] = rounded(x, y + delta);
        else if (key == u"width") c["scale"_L1] = rounded(std::copysign(value, w), h); // A mirrored partner keeps its flip.
        else if (key == u"height") c["scale"_L1] = rounded(w, std::copysign(value, h));
        else if (key == u"size") {
            const double factor = value / std::max(0.01, (std::abs(w) + std::abs(h)) * 0.5);
            c["scale"_L1] = rounded(w * factor, h * factor);
        } else if (key == u"rotation") {
            c["rotation"_L1] = std::round((c.value("rotation"_L1).toDouble() + (mirrored ? -delta : delta)) * 10.0) / 10.0;
        } else if (key == u"opacity") {
            c["opacity"_L1] = std::round(value * 100.0) / 100.0;
        }
    });
}

void CharacterEditor::movePart(qreal dx, qreal dy)
{
    editParts(tr("Move %1").arg(readable(m_selected).toLower()), u"move"_s, [&](QJsonObject& c, bool mirrored) {
        // Unrounded, because a slow drag is made of many tiny steps.
        c["position"_L1] = QJsonArray{entry(c, u"position"_s, 0, 0) + (mirrored ? -dx : dx), entry(c, u"position"_s, 1, 0) + dy};
    });
}

void CharacterEditor::setPartHidden(const QString& part, bool hidden)
{
    select(part);
    const QString name = readable(part).toLower();
    editParts(hidden ? tr("Hide %1").arg(name) : tr("Show %1").arg(name), {}, [&](QJsonObject& c, bool) {
        if (hidden) c["hidden"_L1] = true;
        else c.remove("hidden"_L1);
    });
}

void CharacterEditor::setPartColour(const QString& target, const QString& colour)
{
    editParts(tr("Recolour %1").arg(readable(m_selected).toLower()), u"colour."_s + target, [&](QJsonObject& c, bool) {
        QJsonObject shape = c.value("shape"_L1).toObject();
        if (target == u"fill" && shape.contains("fill"_L1)) {
            shape["fill"_L1] = rebasedFill(shape.value("fill"_L1), colour);
        } else if (target == u"stroke" && shape.contains("stroke"_L1)) {
            QJsonObject stroke = shape.value("stroke"_L1).toObject();
            stroke["colour"_L1] = rebased(stroke.value("colour"_L1).toString(), colour);
            shape["stroke"_L1] = stroke;
        } else {
            return;
        }
        c["shape"_L1] = shape;
    });
}

void CharacterEditor::reorderPart(int steps)
{
    editParts(steps > 0 ? tr("Bring forward") : tr("Send back"), {}, [&](QJsonObject& c, bool) { c["order"_L1] = c.value("order"_L1).toInt() + steps; });
}

void CharacterEditor::addPart(const QString& templateId)
{
    QJsonObject chosen;
    for (const QJsonValue& v : m_templates)
        if (v.toObject().value("id"_L1).toString() == templateId) chosen = v.toObject();
    if (chosen.isEmpty() || !isOpen()) return;

    const QJsonArray existing = componentsOf(files());
    const QJsonArray added = chosen.value("components"_L1).toArray();
    // A second pair of ears becomes ear2_left and ear2_right, so mirroring still recognises it.
    int number = 1;
    while (std::ranges::any_of(added, [&](const QJsonValue& v) { return indexOf(existing, numbered(v.toObject().value("id"_L1).toString(), number)) >= 0; }))
        ++number;

    const bool done = editDocument(tr("Add %1").arg(chosen.value("label"_L1).toString().toLower()), {}, kRig, [&](QJsonObject& rig) {
        QJsonArray components = rig.value("components"_L1).toArray();
        for (const QJsonValue& v : added) {
            QJsonObject c = v.toObject();
            const QString parent = c.value("parent"_L1).toString();
            if (indexOf(added, parent) >= 0) c["parent"_L1] = numbered(parent, number);
            else if (indexOf(existing, parent) < 0) c["parent"_L1] = existing.at(0).toObject().value("id"_L1);
            c["id"_L1] = numbered(c.value("id"_L1).toString(), number);
            components.append(c);
        }
        rig["components"_L1] = components;
    });
    if (!done) return;
    const QString first = numbered(added.at(0).toObject().value("id"_L1).toString(), number);
    m_history.back().selection = first;
    select(first);
}

void CharacterEditor::removePart()
{
    const QSet<QString> used = referencedParts(files());
    if (m_selected.isEmpty() || used.contains(m_selected)) return;
    QSet<QString> doomed{m_selected};
    if (const QString other = partner(); !other.isEmpty() && !used.contains(other)) doomed.insert(other);

    editDocument(tr("Remove %1").arg(readable(m_selected).toLower()), {}, kRig, [&](QJsonObject& rig) {
        QJsonArray kept = rig.value("components"_L1).toArray();
        // Everything attached to a removed part goes with it.
        for (bool found = true; found;) {
            found = false;
            for (qsizetype i = kept.size() - 1; i >= 0; --i) {
                const QJsonObject c = kept.at(i).toObject();
                const QString id = c.value("id"_L1).toString();
                if (!doomed.contains(id) && !doomed.contains(c.value("parent"_L1).toString())) continue;
                doomed.insert(id);
                kept.removeAt(i);
                found = true;
            }
        }
        rig["components"_L1] = kept;
    });
}

} // namespace deskbud
