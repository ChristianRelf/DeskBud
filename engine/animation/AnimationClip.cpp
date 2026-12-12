#include "animation/AnimationClip.h"

#include "core/Math.h"

namespace deskbud {

float AnimationTrack::sample(float time) const
{
    if (time <= keys.front().time) return keys.front().value;
    if (time >= keys.back().time) return keys.back().value;
    const auto next = std::ranges::upper_bound(keys, time, {}, &Keyframe::time);
    const Keyframe& to = *next;
    const Keyframe& from = *(next - 1);
    const float span = to.time - from.time;
    if (span <= 0.0f) return to.value;
    return lerp(from.value, to.value, from.easing.evaluate((time - from.time) / span));
}

void AnimationClip::applyTo(Pose& pose, float time) const
{
    for (const AnimationTrack& track : tracks) pose.values[static_cast<std::size_t>(track.channel)] = track.sample(time);
}

} // namespace deskbud
