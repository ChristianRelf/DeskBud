#pragma once

#include "animation/AnimationClip.h"
#include "animation/Pose.h"

#include <span>
#include <vector>

namespace deskbud {

// Plays one clip per layer and composites the layers in order. A layer only affects the channels
// its clip animates, so walking, blinking and waving can run at the same time.
class AnimationMixer {
public:
    AnimationMixer(const ChannelLayout& layout, int layerCount);

    struct PlayOptions {
        float speed = 1.0f;
        float fade = -1.0f;      // Negative uses the clip's own fade-in.
        bool restart = false;    // Restart even when the same clip is already playing.
        bool force = false;      // Ignore priority and interruptibility.
    };

    // Returns false when a higher priority or uninterruptible clip keeps the layer.
    bool play(int layer, const AnimationClip* clip, PlayOptions options);
    bool play(int layer, const AnimationClip* clip) { return play(layer, clip, PlayOptions{}); }
    void stop(int layer, float fade = -1.0f);
    void setSpeed(int layer, float speed);

    void advance(float dt);
    void evaluate(Pose& out) const;

    [[nodiscard]] const AnimationClip* current(int layer) const { return m_layers[static_cast<std::size_t>(layer)].clip; }
    [[nodiscard]] float time(int layer) const { return m_layers[static_cast<std::size_t>(layer)].time; }
    [[nodiscard]] bool isPlaying(int layer) const { return current(layer) != nullptr; }
    [[nodiscard]] int playingCount() const;

    // Events and finished one-shots since the last advance().
    [[nodiscard]] std::span<const QString> events() const { return m_events; }
    [[nodiscard]] std::span<const AnimationClip* const> finished() const { return m_finished; }

private:
    struct Sample {
        std::vector<float> values;
        std::vector<float> coverage; // How strongly the layer overrides each channel.
    };
    struct Layer {
        const AnimationClip* clip = nullptr;
        float time = 0.0f;
        float speed = 1.0f;
        float fade = 1.0f;         // Progress from `previous` to the current clip.
        float fadeDuration = 0.0f;
        Sample previous;           // Snapshot taken when the clip changed, so interruptions never pop.
        Sample output;
    };

    void transition(Layer& layer, const AnimationClip* clip, float fade);
    void updateOutput(Layer& layer);
    void collectEvents(const AnimationClip& clip, float from, float to);

    const ChannelLayout& m_layout;
    std::vector<Layer> m_layers;
    std::vector<QString> m_events;
    std::vector<const AnimationClip*> m_finished;
};

} // namespace deskbud
