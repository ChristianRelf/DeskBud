#pragma once

#include <cstdint>
#include <span>
#include <vector>

namespace deskbud {

// Animatable properties every rig node has. Morph target weights follow these in the channel layout.
enum class Property : std::uint8_t { X, Y, Rotation, ScaleX, ScaleY, SkewX, Opacity, Red, Green, Blue, Count };

inline constexpr int kPropertyCount = static_cast<int>(Property::Count);

// Offsets and weights are neutral at 0; scale, opacity and tint multiply, so they are neutral at 1.
[[nodiscard]] constexpr float neutralValue(Property p)
{
    switch (p) {
    case Property::ScaleX:
    case Property::ScaleY:
    case Property::Opacity:
    case Property::Red:
    case Property::Green:
    case Property::Blue: return 1.0f;
    default: return 0.0f;
    }
}

// Describes the flat channel array used by poses, including how channels swap when a pose is mirrored.
struct ChannelLayout {
    std::vector<float> neutral;
    std::vector<int> mirrorSource;
    std::vector<float> mirrorSign;

    [[nodiscard]] int size() const { return static_cast<int>(neutral.size()); }
};

// Values relative to the rig's rest pose, one per channel. Allocated once and reused every frame.
struct Pose {
    std::vector<float> values;

    void reset(const ChannelLayout& layout) { values.assign(layout.neutral.begin(), layout.neutral.end()); }
};

// Blends between a pose (facing = 1) and its mirror image (facing = -1).
void applyFacing(const ChannelLayout& layout, float facing, Pose& pose, std::vector<float>& scratch);

} // namespace deskbud
