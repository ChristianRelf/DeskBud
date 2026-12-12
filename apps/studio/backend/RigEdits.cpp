#include "RigEdits.h"

#include "assets/CharacterLoader.h"
#include "core/Log.h"

#include <cmath>

namespace deskbud::rig_edits {

using namespace Qt::StringLiterals;

QString mirrorOf(const QString& id)
{
    if (id.endsWith(u"_left")) return id.chopped(5) + u"_right"_s;
    if (id.endsWith(u"_right")) return id.chopped(6) + u"_left"_s;
    return {};
}

QString numbered(const QString& id, int number)
{
    if (number < 2) return id;
    for (const QString& side : {u"_left"_s, u"_right"_s})
        if (id.endsWith(side)) return id.chopped(side.size()) + QString::number(number) + side;
    return id + QString::number(number);
}

QString readable(const QString& id)
{
    QString text = id;
    text.replace(u'_', u' ');
    return text.left(1).toUpper() + text.mid(1);
}

qsizetype indexOf(const QJsonArray& components, const QString& id)
{
    for (qsizetype i = 0; i < components.size(); ++i)
        if (components.at(i).toObject().value("id"_L1).toString() == id) return i;
    return -1;
}

double entry(const QJsonObject& component, const QString& key, int index, double fallback)
{
    const QJsonValue value = component.value(key);
    // Scales may be written as one number for both directions.
    return value.isDouble() ? value.toDouble() : value.toArray().at(index).toDouble(fallback);
}

QJsonArray rounded(double x, double y) { return {std::round(x * 100.0) / 100.0, std::round(y * 100.0) / 100.0}; }

QString rebased(const QString& expression, const QString& base)
{
    if (const qsizetype star = expression.indexOf(u'*'); star >= 0) return base + expression.mid(star);
    // A plain colour keeps only its transparency.
    return expression.startsWith(u'#') && expression.size() == 9 ? base + u"*#ffffff"_s + expression.right(2) : base;
}

QJsonValue rebasedFill(const QJsonValue& fill, const QString& base)
{
    if (fill.isString()) return rebased(fill.toString(), base);
    if (fill.isArray()) {
        QJsonArray list;
        for (const QJsonValue& v : fill.toArray()) list.append(rebasedFill(v, base));
        return list;
    }
    QJsonObject result = fill.toObject();
    if (result.contains("colour"_L1)) result["colour"_L1] = rebased(result.value("colour"_L1).toString(), base);
    QJsonArray stops;
    for (const QJsonValue& stop : result.value("stops"_L1).toArray())
        stops.append(QJsonArray{stop.toArray().at(0), rebased(stop.toArray().at(1).toString(), base)});
    if (!stops.isEmpty()) result["stops"_L1] = stops;
    return result;
}

QString baseColour(const QJsonValue& fill)
{
    if (fill.isArray()) return baseColour(fill.toArray().at(0));
    if (fill.isObject()) {
        const QJsonObject o = fill.toObject();
        return baseColour(o.contains("colour"_L1) ? o.value("colour"_L1) : o.value("stops"_L1).toArray().at(0).toArray().at(1));
    }
    const QString base = fill.toString().section(u'*', 0, 0);
    return base.startsWith(u'#') ? base.left(7) : base;
}

QSet<QString> referencedParts(const CharacterFiles& files)
{
    QSet<QString> used;
    const auto use = [&used](const QString& channel) { used.insert(channel.section(u'.', 0, 0)); };
    for (const auto& [path, document] : files.documents) {
        if (!path.startsWith(u"animations/")) continue;
        for (const QJsonValue& clip : document)
            for (const QString& track : clip.toObject().value("tracks"_L1).toObject().keys()) use(track);
    }
    for (const QJsonValue& driver : files.document(u"rig.json"_s).value("drivers"_L1).toArray()) {
        use(driver.toObject().value("source"_L1).toString());
        use(driver.toObject().value("target"_L1).toString());
    }
    return used;
}

CharacterHandle pictureOf(const QJsonArray& components)
{
    QJsonArray all{QJsonObject{{"id"_L1, "body"_L1}}, QJsonObject{{"id"_L1, "face"_L1}}};
    for (const QJsonValue& v : components) all.append(v);
    const QJsonObject palette{{"body"_L1, "#ffffff"_L1}, {"cheeks"_L1, "#ff9db4"_L1}, {"eyes"_L1, "#8b8f9c"_L1}, {"mouth"_L1, "#6e3547"_L1}};

    CharacterFiles files{u"picture"_s, {}};
    files.documents[u"manifest.json"_s] = {{"formatVersion"_L1, 1}, {"id"_L1, "deskbud.picture"_L1}, {"name"_L1, "Picture"_L1}};
    files.documents[u"rig.json"_s] = {{"size"_L1, QJsonArray{100, 100}}, {"palette"_L1, palette}, {"components"_L1, all}};
    files.documents[u"character.json"_s] = {{"actions"_L1, QJsonObject{{"idle"_L1, "idle"_L1}}}};
    files.documents[u"animations/idle.json"_s] = {{"idle"_L1, QJsonObject{{"duration"_L1, 1}, {"tracks"_L1, QJsonObject()}}}};
    auto loaded = loadCharacter(files);
    if (!loaded) {
        qCWarning(lcAssets).noquote() << loaded.error().message;
        return {};
    }
    return {*loaded};
}

} // namespace deskbud::rig_edits
