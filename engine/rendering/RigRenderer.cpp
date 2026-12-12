#include "rendering/RigRenderer.h"

namespace deskbud {

namespace {
constexpr std::size_t kSilhouettePoints = 28;
}

void RigRenderer::build(const Rig& rig, Pose& pose, const RigFrame& frame, Mesh& mesh)
{
    for (const Driver& driver : rig.drivers)
        pose.values[static_cast<std::size_t>(driver.target)] += pose.values[static_cast<std::size_t>(driver.source)] * driver.factor;

    m_transforms.resize(rig.nodes.size());
    m_tints.resize(rig.nodes.size());
    m_silhouette.clear();
    m_polygons.clear();

    for (std::size_t i = 0; i < rig.nodes.size(); ++i) {
        const RigNode& node = rig.nodes[i];
        const auto value = [&](Property p) { return pose.values[static_cast<std::size_t>(node.channel(p))]; };
        const bool grounded = node.groundFade > 0.0f;
        const Affine parent = grounded ? Affine::translation(frame.ground) * Affine::scaling(frame.groundScale, frame.groundScale)
                              : node.parent >= 0 ? m_transforms[static_cast<std::size_t>(node.parent)]
                                                 : frame.root;
        const Vec2 offset{node.position.x + value(Property::X) + frame.look.x * node.look.x,
                          node.position.y + value(Property::Y) + frame.look.y * node.look.y};
        const float swing = i < frame.swing.size() ? frame.swing[i] : 0.0f;
        const float lift = grounded ? clamp01(frame.groundHeight / node.groundFade) : 0.0f;
        const float shrink = 1.0f - 0.35f * lift;
        m_transforms[i] = parent * Affine::translation(offset)
                          * Affine::rotation(radians(node.rotation + value(Property::Rotation)) + swing)
                          * Affine::skewX(value(Property::SkewX))
                          * Affine::scaling(node.scale.x * value(Property::ScaleX) * shrink, node.scale.y * value(Property::ScaleY) * shrink);

        const Colour inherited = node.parent >= 0 ? m_tints[static_cast<std::size_t>(node.parent)] : Colour{1, 1, 1, 1};
        m_tints[i] = {inherited.r * value(Property::Red), inherited.g * value(Property::Green), inherited.b * value(Property::Blue),
                      inherited.a * node.opacity * clamp01(value(Property::Opacity)) * (grounded && !frame.shadows ? 0.0f : 1.0f - lift)};
    }

    for (const int index : rig.drawOrder) {
        const auto i = static_cast<std::size_t>(index);
        const RigNode& node = rig.nodes[i];
        const std::span<const float> weights(pose.values.data() + node.morphChannel(0), node.shape.morphs.size());
        m_tessellator.draw(node.shape, weights, m_transforms[i], {m_tints[i]}, mesh);
        const auto outline = m_tessellator.outline();
        if (!node.interactive || outline.size() < 3) continue;
        const int first = static_cast<int>(m_silhouette.size());
        const std::size_t count = std::min(kSilhouettePoints, outline.size());
        for (std::size_t k = 0; k < count; ++k) m_silhouette.push_back(outline[k * outline.size() / count]);
        m_polygons.push_back({first, static_cast<int>(count)});
    }
}

} // namespace deskbud
