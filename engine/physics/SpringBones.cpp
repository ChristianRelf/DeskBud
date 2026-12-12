#include "physics/SpringBones.h"

namespace deskbud {

SpringBones::SpringBones(const Rig& rig) : m_angles(rig.nodes.size(), 0.0f)
{
    for (std::size_t i = 0; i < rig.nodes.size(); ++i)
        if (rig.nodes[i].spring) m_bones.push_back({static_cast<int>(i), *rig.nodes[i].spring, 0.0f});
}

void SpringBones::reset()
{
    std::ranges::fill(m_angles, 0.0f);
    for (Bone& bone : m_bones) bone.speed = 0.0f;
    m_settled = true;
}

void SpringBones::advance(float dt, Vec2 drive)
{
    // Substeps keep stiff springs stable when the frame rate drops.
    const int steps = std::clamp(static_cast<int>(std::ceil(dt * 120.0f)), 1, 12);
    const float h = std::min(dt, 0.1f) / static_cast<float>(steps);
    const Vec2 pushed{std::clamp(drive.x, -3.0f, 3.0f), std::clamp(drive.y, -3.0f, 3.0f)};
    m_settled = true;
    for (Bone& bone : m_bones) {
        float& angle = m_angles[static_cast<std::size_t>(bone.node)];
        const float omega = kTau * bone.settings.frequency;
        const float limit = radians(bone.settings.limit);
        const float target = std::clamp(cross(bone.settings.direction, pushed) * bone.settings.response, -limit, limit);
        for (int i = 0; i < steps; ++i) {
            bone.speed += (omega * omega * (target - angle) - 2.0f * bone.settings.damping * omega * bone.speed) * h;
            angle += bone.speed * h;
        }
        if (std::abs(angle) > limit * 1.15f) {
            angle = std::clamp(angle, -limit * 1.15f, limit * 1.15f);
            bone.speed = 0.0f;
        }
        if (std::abs(angle - target) > 0.004f || std::abs(bone.speed) > 0.03f) m_settled = false;
    }
}

} // namespace deskbud
