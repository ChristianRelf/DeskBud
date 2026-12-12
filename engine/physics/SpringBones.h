#pragma once

#include "entities/Rig.h"

#include <span>
#include <vector>

namespace deskbud {

// Secondary motion for limbs, ears, tails and accessories. Each sprung node is a damped angular
// spring pushed by the acceleration its owner experiences.
class SpringBones {
public:
    explicit SpringBones(const Rig& rig);

    // `drive` is the change in apparent gravity in body space, in multiples of gravity.
    void advance(float dt, Vec2 drive);
    void reset();

    [[nodiscard]] std::span<const float> angles() const { return m_angles; } // Radians, one per node.
    [[nodiscard]] bool settled() const { return m_settled; }

private:
    struct Bone {
        int node = 0;
        SpringBoneSettings settings;
        float speed = 0.0f;
    };
    std::vector<Bone> m_bones;
    std::vector<float> m_angles;
    bool m_settled = true;
};

} // namespace deskbud
