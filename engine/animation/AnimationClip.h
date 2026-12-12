#pragma once

#include "animation/Easing.h"
#include "animation/Pose.h"

#include <QString>

#include <vector>

namespace deskbud {

struct Keyframe {
    float time = 0.0f;
    float value = 0.0f;
    Easing easing; // Shapes the segment that starts at this key.
};

struct AnimationTrack {
    int channel = 0;
    std::vector<Keyframe> keys; // Sorted by time, never empty.

    [[nodiscard]] float sample(float time) const;
};

struct AnimationEvent {
    float time = 0.0f;
    QString name;
};

// Immutable once loaded, and shared by every companion that uses the character.
struct AnimationClip {
    QString id;
    float duration = 1.0f;
    bool loop = false;
    float fadeIn = 0.15f;
    float fadeOut = 0.2f;
    int priority = 0;             // A playing one-shot only yields to equal or higher priority.
    bool interruptible = true;
    bool suppressBlink = false;
    float strideLength = 0.0f;    // Units travelled per cycle; 0 means speed does not affect playback.
    std::vector<AnimationTrack> tracks;
    std::vector<AnimationEvent> events;

    void applyTo(Pose& pose, float time) const; // Leaves channels without a track alone.
};

} // namespace deskbud
