#include "animation/Pose.h"

#include "core/Math.h"

namespace deskbud {

void applyFacing(const ChannelLayout& layout, float facing, Pose& pose, std::vector<float>& scratch)
{
    const float mirrored = clamp01((1.0f - facing) * 0.5f);
    if (mirrored <= 0.0f) return;
    scratch.assign(pose.values.begin(), pose.values.end());
    for (std::size_t i = 0; i < scratch.size(); ++i) {
        const float flipped = scratch[static_cast<std::size_t>(layout.mirrorSource[i])] * layout.mirrorSign[i];
        pose.values[i] = lerp(scratch[i], flipped, mirrored);
    }
}

} // namespace deskbud
