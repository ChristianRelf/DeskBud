#include "assets/CharacterLoader.h"

#include "assets/JsonReader.h"

namespace deskbud {

using namespace Qt::StringLiterals;

namespace {

constexpr qsizetype kMaxNodes = 256;
constexpr qsizetype kMaxPathPoints = 256;
constexpr qsizetype kMaxMorphs = 32;
constexpr qsizetype kMaxClips = 512;
constexpr qsizetype kMaxKeysPerTrack = 4096;
constexpr qsizetype kMaxClipName = 80;
constexpr float kEllipseHandle = 0.5522847f;

std::vector<PathPoint> ellipsePath(Vec2 c, Vec2 radius)
{
    const float kx = radius.x * kEllipseHandle;
    const float ky = radius.y * kEllipseHandle;
    return {{c + Vec2{0, -radius.y}, {-kx, 0}, {kx, 0}},
            {c + Vec2{radius.x, 0}, {0, -ky}, {0, ky}},
            {c + Vec2{0, radius.y}, {kx, 0}, {-kx, 0}},
            {c + Vec2{-radius.x, 0}, {0, ky}, {0, -ky}}};
}

// Catmull-Rom tangents turn plain points into a flowing outline.
void smoothPath(std::vector<PathPoint>& points, const std::vector<bool>& automatic, bool closed)
{
    const std::size_t n = points.size();
    for (std::size_t i = 0; i < n; ++i) {
        if (!automatic[i]) continue;
        const bool first = !closed && i == 0;
        const bool last = !closed && i + 1 == n;
        const Vec2 before = first ? points[i].position : points[(i + n - 1) % n].position;
        const Vec2 after = last ? points[i].position : points[(i + 1) % n].position;
        const Vec2 tangent = (after - before) / 6.0f;
        points[i].handleIn = first ? Vec2{} : -tangent;
        points[i].handleOut = last ? Vec2{} : tangent;
    }
}

std::vector<PathPoint> readPath(JsonReader& r, const QJsonObject& o, bool closed)
{
    if (o.contains("ellipse"_L1)) return ellipsePath(r.point(o, u"centre", {}), r.point(o, u"ellipse", {}));

    std::vector<PathPoint> points;
    const QJsonArray path = r.array(o, u"path");
    if (path.size() < 2 || path.size() > kMaxPathPoints) {
        r.report(u"a path needs between 2 and %1 points"_s.arg(kMaxPathPoints));
        return points;
    }
    std::vector<bool> automatic;
    for (const QJsonValue& v : path) {
        const QJsonArray a = v.toArray();
        if (a.size() != 2 && a.size() != 6) {
            r.report(u"path points are [x, y] or [x, y, inX, inY, outX, outY]"_s);
            return {};
        }
        PathPoint p;
        p.position = {r.element(a, 0), r.element(a, 1)};
        if (a.size() == 6) {
            p.handleIn = {r.element(a, 2), r.element(a, 3)};
            p.handleOut = {r.element(a, 4), r.element(a, 5)};
        }
        automatic.push_back(a.size() == 2);
        points.push_back(p);
    }
    if (r.boolean(o, u"smooth", true)) smoothPath(points, automatic, closed);
    return points;
}

Fill readFill(JsonReader& r, const QJsonValue& v)
{
    Fill fill;
    if (v.isString()) {
        fill.stops = {{0.0f, r.colour(v)}};
        return fill;
    }
    const QJsonObject o = v.toObject();
    const QString type = r.text(o, u"type", u"solid"_s);
    if (type == "linear"_L1) fill.type = Fill::Type::Linear;
    else if (type == "radial"_L1) fill.type = Fill::Type::Radial;
    else if (type != "solid"_L1) r.report(u"unknown fill type '%1'"_s.arg(type));
    fill.from = r.point(o, fill.type == Fill::Type::Radial ? u"focus" : u"from", {});
    fill.to = r.point(o, u"to", {});
    for (const QJsonValue& stop : r.array(o, u"stops")) {
        const QJsonArray a = stop.toArray();
        if (a.size() != 2) {
            r.report(u"gradient stops are [offset, colour]"_s);
            continue;
        }
        fill.stops.push_back({r.element(a, 0), r.colour(a.at(1))});
    }
    if (fill.stops.empty() && o.contains("colour"_L1)) fill.stops = {{0.0f, r.colour(o.value("colour"_L1))}};
    if (fill.stops.empty()) {
        r.report(u"a fill needs a colour or gradient stops"_s);
        fill.stops = {{0.0f, {}}};
    }
    std::ranges::stable_sort(fill.stops, {}, &GradientStop::offset);
    return fill;
}

Shape readShape(JsonReader& r, const QJsonObject& o)
{
    Shape shape;
    if (o.isEmpty()) return shape;
    shape.closed = r.boolean(o, u"closed", true);
    shape.points = readPath(r, o, shape.closed);

    const QJsonValue fill = o.value("fill"_L1);
    if (fill.isArray()) {
        for (const QJsonValue& v : fill.toArray()) shape.fills.push_back(readFill(r, v));
    } else if (!fill.isUndefined()) {
        shape.fills.push_back(readFill(r, fill));
    }
    if (const QJsonObject stroke = r.object(o, u"stroke"); !stroke.isEmpty())
        shape.stroke = {r.number(stroke, u"width", 1.0f, 0.0f, 500.0f), r.colour(stroke.value("colour"_L1))};

    const QJsonObject morphs = r.object(o, u"morphs");
    if (morphs.size() > kMaxMorphs) {
        r.report(u"too many morph targets"_s);
        return shape;
    }
    for (auto it = morphs.begin(); it != morphs.end(); ++it) {
        r.within(u"morph "_s + it.key(), [&] {
            MorphTarget target{it.key(), readPath(r, it.value().toObject(), shape.closed)};
            if (target.deltas.size() != shape.points.size()) {
                r.report(u"needs the same number of points as the base shape (%1)"_s.arg(shape.points.size()));
                return;
            }
            for (std::size_t i = 0; i < shape.points.size(); ++i) {
                target.deltas[i].position -= shape.points[i].position;
                target.deltas[i].handleIn -= shape.points[i].handleIn;
                target.deltas[i].handleOut -= shape.points[i].handleOut;
            }
            shape.morphs.push_back(std::move(target));
        });
    }
    return shape;
}

RigNode readNode(JsonReader& r, const QJsonObject& c)
{
    RigNode node;
    node.id = r.text(c, u"id");
    if (node.id.isEmpty() || node.id.contains(u'.')) r.report(u"'id' is required and cannot contain a dot"_s);
    node.position = r.point(c, u"position", {});
    node.rotation = r.number(c, u"rotation", 0, -3600, 3600);
    node.scale = r.point(c, u"scale", {1, 1});
    node.opacity = r.boolean(c, u"hidden", false) ? 0.0f : r.number(c, u"opacity", 1, 0, 1);
    node.order = static_cast<int>(r.number(c, u"order", 0, -10000, 10000));
    node.look = r.point(c, u"look", {});
    node.interactive = r.boolean(c, u"interactive", false);
    node.groundFade = r.number(c, u"groundFade", 0, 0, 2000);
    node.shape = readShape(r, r.object(c, u"shape"));
    if (const QJsonObject s = r.object(c, u"spring"); !s.isEmpty()) {
        SpringBoneSettings spring;
        spring.direction = normalised(r.point(s, u"direction", {0, 1}));
        spring.frequency = r.number(s, u"frequency", spring.frequency, 0.1f, 20);
        spring.damping = r.number(s, u"damping", spring.damping, 0.02f, 4);
        spring.response = r.number(s, u"response", spring.response, -20, 20);
        spring.limit = r.number(s, u"limit", spring.limit, 0, 180);
        node.spring = spring;
    }
    return node;
}

void readRig(JsonReader& r, const QJsonObject& o, Rig& rig)
{
    const Vec2 size = r.point(o, u"size", {100, 100});
    if (size.x < 4 || size.y < 4 || size.x > 2000 || size.y > 2000) r.report(u"'size' must be between 4 and 2000 units"_s);
    rig.width = size.x;
    rig.height = size.y;

    r.definePalette(r.object(o, u"palette"));

    const QJsonArray components = r.array(o, u"components");
    if (components.isEmpty() || components.size() > kMaxNodes) {
        r.report(u"a rig needs between 1 and %1 components"_s.arg(kMaxNodes));
        return;
    }
    std::vector<QString> parents;
    for (const QJsonValue& v : components) {
        const QJsonObject c = v.toObject();
        r.within(c.value("id"_L1).toString(u"component"_s), [&] {
            rig.nodes.push_back(readNode(r, c));
            parents.push_back(r.text(c, u"parent"));
        });
    }
    if (!r.ok()) return;
    if (const QString problem = rig.finalise(parents); !problem.isEmpty()) {
        r.report(problem);
        return;
    }

    for (const QJsonValue& v : r.array(o, u"drivers")) {
        const QJsonObject d = v.toObject();
        const QString source = r.text(d, u"source");
        const QString target = r.text(d, u"target");
        const Driver driver{rig.channelIndex(source), rig.channelIndex(target), r.number(d, u"factor", 1, -1000, 1000)};
        if (driver.source < 0 || driver.target < 0)
            r.report(u"driver '%1' to '%2' refers to an unknown property"_s.arg(source, target));
        else
            rig.drivers.push_back(driver);
    }
}

Easing readEasing(JsonReader& r, const QJsonValue& v)
{
    if (v.isString()) {
        if (const auto easing = Easing::fromName(v.toString())) return *easing;
        r.report(u"unknown easing '%1'"_s.arg(v.toString()));
    } else if (v.isArray() && v.toArray().size() == 4) {
        const QJsonArray a = v.toArray();
        return Easing::bezier(r.element(a, 0), r.element(a, 1), r.element(a, 2), r.element(a, 3));
    } else if (v.isObject()) {
        const QJsonObject o = v.toObject();
        return Easing::spring(r.number(o, u"damping", 0.45f, 0.01f, 5), r.number(o, u"oscillations", 2, 0, 20));
    } else {
        r.report(u"easing must be a name, four Bezier numbers or a spring object"_s);
    }
    return {};
}

std::vector<Keyframe> readKeys(JsonReader& r, const QJsonValue& v)
{
    // A bare number holds one value for the whole clip.
    if (v.isDouble()) return {{0.0f, static_cast<float>(v.toDouble()), {}}};
    const QJsonArray list = v.toArray();
    if (list.isEmpty() || list.size() > kMaxKeysPerTrack) {
        r.report(u"needs between 1 and %1 keyframes"_s.arg(kMaxKeysPerTrack));
        return {};
    }
    std::vector<Keyframe> keys;
    for (const QJsonValue& k : list) {
        const QJsonArray a = k.toArray();
        if (a.size() != 2 && a.size() != 3) {
            r.report(u"keyframes are [time, value] or [time, value, easing]"_s);
            return {};
        }
        Keyframe key{r.element(a, 0), r.element(a, 1), {}};
        if (a.size() == 3) key.easing = readEasing(r, a.at(2));
        if (!keys.empty() && key.time < keys.back().time) {
            r.report(u"keyframes must be in time order"_s);
            return {};
        }
        keys.push_back(key);
    }
    return keys;
}

// Without a rig, as in a pack for any character, only the form of the track names is checked.
AnimationClip readClip(JsonReader& r, const QString& id, const QJsonObject& o, const Rig* rig)
{
    AnimationClip clip;
    clip.id = id;
    clip.duration = r.number(o, u"duration", 1, 0.01f, 600);
    clip.loop = r.boolean(o, u"loop", false);
    clip.fadeIn = r.number(o, u"fadeIn", clip.fadeIn, 0, 10);
    clip.fadeOut = r.number(o, u"fadeOut", clip.fadeOut, 0, 10);
    clip.priority = static_cast<int>(r.number(o, u"priority", 0, -100, 100));
    clip.interruptible = r.boolean(o, u"interruptible", true);
    clip.suppressBlink = r.boolean(o, u"suppressBlink", false);
    clip.strideLength = r.number(o, u"strideLength", 0, 0, 10000);

    const QJsonObject tracks = r.object(o, u"tracks");
    for (auto it = tracks.begin(); it != tracks.end(); ++it) {
        r.within(it.key(), [&] {
            AnimationTrack track;
            track.channel = rig ? rig->channelIndex(it.key()) : it.key().indexOf(u'.') > 0 ? 0 : -1;
            if (track.channel < 0) {
                r.report(u"unknown component or property"_s);
                return;
            }
            track.keys = readKeys(r, it.value());
            if (!track.keys.empty()) clip.tracks.push_back(std::move(track));
        });
    }
    for (const QJsonValue& v : r.array(o, u"events")) {
        const QJsonArray a = v.toArray();
        if (a.size() != 2) {
            r.report(u"events are [time, name]"_s);
            continue;
        }
        clip.events.push_back({r.element(a, 0), a.at(1).toString()});
    }
    return clip;
}

void readAnimations(JsonReader& r, const CharacterFiles& files, const Rig* rig, std::map<QString, AnimationClip>& clips)
{
    for (const auto& [path, document] : files.documents) {
        if (!path.startsWith(u"animations/")) continue;
        // A file holds one or more clips keyed by name, so related clips can live together.
        r.within(path.section(u'/', 1), [&] {
            for (auto it = document.begin(); it != document.end(); ++it) {
                r.within(it.key(), [&] {
                    if (static_cast<qsizetype>(clips.size()) >= kMaxClips) r.report(u"too many animations"_s);
                    else if (it.key().trimmed().isEmpty() || it.key().size() > kMaxClipName) r.report(u"names need 1 to %1 characters"_s.arg(kMaxClipName));
                    else if (clips.contains(it.key())) r.report(u"defined more than once"_s);
                    else clips.emplace(it.key(), readClip(r, it.key(), it.value().toObject(), rig));
                });
            }
        });
    }
}

void readCharacter(JsonReader& r, const QJsonObject& o, CharacterDefinition& out)
{
    const QJsonObject actions = r.object(o, u"actions");
    for (auto it = actions.begin(); it != actions.end(); ++it) {
        const QJsonArray names = it.value().isString() ? QJsonArray{it.value()} : it.value().toArray();
        std::vector<const AnimationClip*> clips;
        for (const QJsonValue& name : names) {
            const auto clip = out.clips.find(name.toString());
            if (clip == out.clips.end()) r.report(u"action '%1' uses unknown animation '%2'"_s.arg(it.key(), name.toString()));
            else clips.push_back(&clip->second);
        }
        out.actionSlots.insert(it.key(), std::move(clips));
    }
    const QJsonObject fallbacks = r.object(o, u"fallbacks");
    for (auto it = fallbacks.begin(); it != fallbacks.end(); ++it) out.fallbacks.insert(it.key(), it.value().toString());
    if (!out.clipsFor(u"idle"_s)) r.report(u"an 'idle' action is required"_s);

    const QJsonObject blink = r.object(o, u"blink");
    out.blink.minInterval = r.number(blink, u"minInterval", out.blink.minInterval, 0.2f, 600);
    out.blink.maxInterval = std::max(out.blink.minInterval, r.number(blink, u"maxInterval", out.blink.maxInterval, 0.2f, 600));
    out.blink.doubleChance = r.number(blink, u"doubleChance", out.blink.doubleChance, 0, 1);

    const QJsonObject interaction = r.object(o, u"interaction");
    InteractionSettings& i = out.interaction;
    i.draggable = r.boolean(interaction, u"draggable", i.draggable);
    i.pettable = r.boolean(interaction, u"pettable", i.pettable);
    i.pokeable = r.boolean(interaction, u"pokeable", i.pokeable);
    i.petRegion = r.number(interaction, u"petRegion", i.petRegion, 0, 1);
    i.gazeRange = r.number(interaction, u"gazeRange", i.gazeRange, 1, 10000);
    i.doubleClickAction = r.text(interaction, u"doubleClick");

    for (const QJsonValue& v : r.array(o, u"menu")) {
        const MenuAction action{r.text(v.toObject(), u"action"), r.text(v.toObject(), u"label")};
        if (!out.clipsFor(action.slot)) r.report(u"menu entry '%1' has no animation"_s.arg(action.slot));
        else out.menuActions.push_back(action);
    }
}

void readPhysics(JsonReader& r, const QJsonObject& o, PhysicsSettings& p)
{
    struct Field { const char16_t* name; float PhysicsSettings::*value; float min; float max; };
    static constexpr Field fields[] = {
        {u"halfWidth", &PhysicsSettings::halfWidth, 1, 2000},
        {u"halfHeight", &PhysicsSettings::halfHeight, 1, 2000},
        {u"gravity", &PhysicsSettings::gravity, 0, 20000},
        {u"airResistance", &PhysicsSettings::airResistance, 0, 50},
        {u"friction", &PhysicsSettings::friction, 0, 200},
        {u"bounciness", &PhysicsSettings::bounciness, 0, 0.95f},
        {u"maxSpeed", &PhysicsSettings::maxSpeed, 100, 20000},
        {u"minBounceSpeed", &PhysicsSettings::minBounceSpeed, 10, 20000},
        {u"acceleration", &PhysicsSettings::acceleration, 10, 20000},
        {u"uprightFrequency", &PhysicsSettings::uprightFrequency, 0.1f, 12},
        {u"uprightDamping", &PhysicsSettings::uprightDamping, 0.02f, 4},
        {u"swingDamping", &PhysicsSettings::swingDamping, 0, 50},
        {u"jellyFrequency", &PhysicsSettings::jellyFrequency, 0.1f, 12},
        {u"jellyDamping", &PhysicsSettings::jellyDamping, 0.02f, 4},
        {u"impactSquash", &PhysicsSettings::impactSquash, 0, 1},
        {u"fallStretch", &PhysicsSettings::fallStretch, 0, 1},
        {u"lean", &PhysicsSettings::lean, -0.01f, 0.01f},
        {u"maxSquash", &PhysicsSettings::maxSquash, 0, 0.8f},
    };
    for (const Field& f : fields) p.*f.value = r.number(o, f.name, p.*f.value, f.min, f.max);
}

void readPersonality(JsonReader& r, const QJsonObject& o, Personality& personality)
{
    const QJsonObject traits = r.object(o, u"traits");
    for (auto it = traits.begin(); it != traits.end(); ++it) {
        if (const auto trait = traitFromName(it.key())) personality[*trait] = r.number(traits, it.key(), 50, 0, 100);
        else r.report(u"unknown trait '%1'"_s.arg(it.key()));
    }
}

void readBehaviours(JsonReader& r, const QJsonObject& o, CharacterDefinition& out)
{
    using Kind = BehaviourRule::Kind;
    static const QHash<QString, Kind> kinds{{u"idle"_s, Kind::Idle}, {u"wander"_s, Kind::Wander}, {u"action"_s, Kind::Action},
                                            {u"sit"_s, Kind::Sit},   {u"sleep"_s, Kind::Sleep},   {u"followCursor"_s, Kind::FollowCursor}};
    for (const QJsonValue& v : r.array(o, u"behaviours")) {
        const QJsonObject b = v.toObject();
        BehaviourRule rule;
        rule.id = r.text(b, u"id");
        r.within(rule.id, [&] {
            const QString kind = r.text(b, u"kind");
            if (!kinds.contains(kind)) r.report(u"unknown behaviour kind '%1'"_s.arg(kind));
            rule.kind = kinds.value(kind, Kind::Idle);
            rule.weight = r.number(b, u"weight", 1, 0, 1000);
            rule.tiredness = r.number(b, u"tiredness", 0, -1, 1);
            rule.speed = r.number(b, u"speed", rule.speed, 1, 5000);
            const Vec2 cooldown = r.point(b, u"cooldown", {0, 0});
            rule.cooldownMin = std::max(0.0f, cooldown.x);
            rule.cooldownMax = std::max(rule.cooldownMin, cooldown.y);
            const Vec2 duration = r.point(b, u"duration", {rule.durationMin, rule.durationMax});
            rule.durationMin = std::max(0.1f, duration.x);
            rule.durationMax = std::max(rule.durationMin, duration.y);
            const QJsonObject traits = r.object(b, u"traits");
            for (auto it = traits.begin(); it != traits.end(); ++it) {
                if (const auto trait = traitFromName(it.key())) rule.traits.emplace_back(*trait, r.number(traits, it.key(), 0, -5, 5));
                else r.report(u"unknown trait '%1'"_s.arg(it.key()));
            }
            for (const QJsonValue& a : r.array(b, u"actions")) {
                if (!out.clipsFor(a.toString())) r.report(u"unknown action '%1'"_s.arg(a.toString()));
                rule.actions.push_back(a.toString());
            }
            if (rule.kind == Kind::Action && rule.actions.empty()) r.report(u"needs at least one action"_s);
        });
        out.behaviours.push_back(std::move(rule));
    }
}

// Reads one document of the character and returns every problem found in it as a single error.
template <typename F>
Result<void> readPart(const CharacterFiles& files, const QString& path, bool required, F&& read)
{
    const auto document = files.documents.find(path);
    if (document == files.documents.end()) return required ? Result<void>(fail(u"%1 is missing"_s.arg(path))) : Result<void>();
    JsonReader reader(path);
    read(reader, document->second);
    if (!reader.ok()) return fail(reader.problems().join(u'\n'));
    return {};
}

void readManifest(JsonReader& r, const QJsonObject& o, CharacterDefinition& c)
{
    const int version = o.value("formatVersion"_L1).toInt();
    if (version < 1 || version > kCharacterFormatVersion) {
        r.report(u"uses character format %1, but this version of DeskBud supports up to %2"_s.arg(version).arg(kCharacterFormatVersion));
        return;
    }
    c.id = r.text(o, u"id");
    c.name = r.text(o, u"name");
    c.creator = r.text(o, u"creator");
    c.description = r.text(o, u"description");
    c.version = r.text(o, u"version", u"1.0.0"_s);
    if (c.id.isEmpty() || c.name.isEmpty()) r.report(u"'id' and 'name' are required"_s);
}

} // namespace

Result<void> checkAnimationPack(const CharacterFiles& files)
{
    CharacterDefinition identity;
    std::map<QString, AnimationClip> clips;
    const Result<void> result =
        readPart(files, u"manifest.json"_s, true, [&](JsonReader& r, const QJsonObject& o) { readManifest(r, o, identity); }).and_then([&]() -> Result<void> {
            JsonReader r(u"animations"_s);
            readAnimations(r, files, nullptr, clips);
            if (r.ok() && clips.empty()) r.report(u"there are none in this package"_s);
            return r.ok() ? Result<void>() : fail(r.problems().join(u'\n'));
        });
    return result ? result : std::unexpected(result.error().within(files.label));
}

Result<CharacterPtr> loadCharacter(const QString& directory)
{
    return readCharacterFiles(directory).and_then([](const CharacterFiles& files) { return loadCharacter(files); });
}

Result<CharacterPtr> loadCharacter(const CharacterFiles& files)
{
    auto character = std::make_shared<CharacterDefinition>();
    CharacterDefinition& c = *character;

    // Each part depends on the ones before it, so the chain stops at the first file with problems.
    const Result<void> result =
        readPart(files, u"manifest.json"_s, true, [&](JsonReader& r, const QJsonObject& o) { readManifest(r, o, c); })
            .and_then([&] {
                return readPart(files, u"rig.json"_s, true, [&](JsonReader& r, const QJsonObject& o) {
                    readRig(r, o, c.rig);
                    c.physics.halfWidth = c.rig.width * 0.5f;
                    c.physics.halfHeight = c.rig.height * 0.5f;
                });
            })
            .and_then([&]() -> Result<void> {
                JsonReader r(u"animations"_s);
                readAnimations(r, files, &c.rig, c.clips);
                if (!r.ok()) return fail(r.problems().join(u'\n'));
                return {};
            })
            .and_then([&] { return readPart(files, u"character.json"_s, true, [&](JsonReader& r, const QJsonObject& o) { readCharacter(r, o, c); }); })
            .and_then([&] { return readPart(files, u"physics.json"_s, false, [&](JsonReader& r, const QJsonObject& o) { readPhysics(r, o, c.physics); }); })
            .and_then([&] { return readPart(files, u"personality.json"_s, false, [&](JsonReader& r, const QJsonObject& o) { readPersonality(r, o, c.personality); }); })
            .and_then([&] { return readPart(files, u"behaviours/default.json"_s, false, [&](JsonReader& r, const QJsonObject& o) { readBehaviours(r, o, c); }); });

    if (!result) return std::unexpected(result.error().within(files.label));
    return character;
}

} // namespace deskbud
