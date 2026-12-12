#include "entities/Rig.h"

#include <numeric>

namespace deskbud {

namespace {

std::optional<Property> propertyFromName(QStringView name)
{
    static constexpr std::pair<const char16_t*, Property> table[] = {
        {u"x", Property::X},           {u"y", Property::Y},           {u"rotation", Property::Rotation},
        {u"scaleX", Property::ScaleX}, {u"scaleY", Property::ScaleY}, {u"skewX", Property::SkewX},
        {u"opacity", Property::Opacity}, {u"red", Property::Red},     {u"green", Property::Green},
        {u"blue", Property::Blue}};
    for (const auto& [text, property] : table)
        if (name == text) return property;
    return std::nullopt;
}

QString mirrorName(const QString& id)
{
    if (id.endsWith(QLatin1String("_left"))) return id.chopped(5) + QStringLiteral("_right");
    if (id.endsWith(QLatin1String("_right"))) return id.chopped(6) + QStringLiteral("_left");
    return id;
}

} // namespace

Colour Fill::at(float t) const
{
    if (t <= stops.front().offset) return stops.front().colour;
    for (std::size_t i = 1; i < stops.size(); ++i) {
        if (t <= stops[i].offset) {
            const float span = stops[i].offset - stops[i - 1].offset;
            return span > 0.0f ? lerp(stops[i - 1].colour, stops[i].colour, (t - stops[i - 1].offset) / span) : stops[i].colour;
        }
    }
    return stops.back().colour;
}

int Rig::channelIndex(const QString& path) const
{
    const auto dotPosition = path.indexOf(u'.');
    const int index = nodeIndex(path.left(dotPosition));
    if (dotPosition < 0 || index < 0) return -1;
    const RigNode& node = nodes[static_cast<std::size_t>(index)];
    const QStringView property = QStringView(path).mid(dotPosition + 1);
    if (property.startsWith(u"morph.")) {
        const QStringView name = property.mid(6);
        for (std::size_t i = 0; i < node.shape.morphs.size(); ++i)
            if (node.shape.morphs[i].name == name) return node.morphChannel(static_cast<int>(i));
        return -1;
    }
    const auto known = propertyFromName(property);
    return known ? node.channel(*known) : -1;
}

QString Rig::finalise(const std::vector<QString>& parentIds)
{
    const std::size_t count = nodes.size();
    QHash<QString, int> source;
    for (std::size_t i = 0; i < count; ++i) {
        if (source.contains(nodes[i].id)) return QStringLiteral("duplicate component id '%1'").arg(nodes[i].id);
        source.insert(nodes[i].id, static_cast<int>(i));
    }

    // Emit nodes whose parent is already placed until nothing is left; a stall means a cycle.
    std::vector<RigNode> ordered;
    std::vector<bool> placed(count, false);
    ordered.reserve(count);
    m_index.clear();
    while (ordered.size() < count) {
        const std::size_t before = ordered.size();
        for (std::size_t i = 0; i < count; ++i) {
            if (placed[i]) continue;
            const QString& parent = parentIds[i];
            if (!parent.isEmpty() && !source.contains(parent))
                return QStringLiteral("component '%1' has unknown parent '%2'").arg(nodes[i].id, parent);
            if (!parent.isEmpty() && !m_index.contains(parent)) continue;
            RigNode node = nodes[i];
            node.parent = parent.isEmpty() ? -1 : m_index.value(parent);
            m_index.insert(node.id, static_cast<int>(ordered.size()));
            ordered.push_back(std::move(node));
            placed[i] = true;
        }
        if (ordered.size() == before) return QStringLiteral("component parents form a cycle");
    }
    nodes = std::move(ordered);

    drawOrder.resize(count);
    std::iota(drawOrder.begin(), drawOrder.end(), 0);
    std::ranges::stable_sort(drawOrder, {}, [this](int i) { return nodes[static_cast<std::size_t>(i)].order; });

    reach = 0.0f;
    std::vector<Affine> rest(count);
    for (std::size_t i = 0; i < count; ++i) {
        const RigNode& node = nodes[i];
        rest[i] = (node.parent >= 0 ? rest[static_cast<std::size_t>(node.parent)] : Affine{}) * Affine::translation(node.position)
                  * Affine::rotation(radians(node.rotation)) * Affine::scaling(node.scale.x, node.scale.y);
        for (const PathPoint& p : node.shape.points) reach = std::max(reach, length(rest[i].map(p.position) + Vec2{0.0f, height * 0.5f}));
    }

    channels = {};
    for (RigNode& node : nodes) {
        node.firstChannel = channels.size();
        for (int p = 0; p < kPropertyCount; ++p) channels.neutral.push_back(neutralValue(static_cast<Property>(p)));
        channels.neutral.insert(channels.neutral.end(), node.shape.morphs.size(), 0.0f);
    }
    channels.mirrorSource.resize(channels.neutral.size());
    channels.mirrorSign.assign(channels.neutral.size(), 1.0f);
    for (const RigNode& node : nodes) {
        const int partnerIndex = nodeIndex(mirrorName(node.id));
        const RigNode* partner = partnerIndex >= 0 ? &nodes[static_cast<std::size_t>(partnerIndex)] : &node;
        if (partner->shape.morphs.size() != node.shape.morphs.size()) partner = &node;
        const int total = kPropertyCount + static_cast<int>(node.shape.morphs.size());
        for (int c = 0; c < total; ++c)
            channels.mirrorSource[static_cast<std::size_t>(node.firstChannel + c)] = partner->firstChannel + c;
        for (const Property p : {Property::X, Property::Rotation, Property::SkewX})
            channels.mirrorSign[static_cast<std::size_t>(node.channel(p))] = -1.0f;
    }
    return {};
}

} // namespace deskbud
