#include "animation/AnimationMixer.h"

#include "core/Math.h"

namespace deskbud {

AnimationMixer::AnimationMixer(const ChannelLayout& layout, int layerCount)
    : m_layout(&layout), m_layers(static_cast<std::size_t>(layerCount))
{
    const std::size_t channels = layout.neutral.size();
    for (Layer& layer : m_layers) {
        for (Sample* sample : {&layer.previous, &layer.output}) {
            sample->values = layout.neutral;
            sample->coverage.assign(channels, 0.0f);
        }
    }
}

bool AnimationMixer::play(int index, const AnimationClip* clip, PlayOptions options)
{
    Layer& layer = m_layers[static_cast<std::size_t>(index)];
    if (!clip) {
        stop(index, options.fade);
        return true;
    }
    if (layer.clip == clip && !options.restart) {
        layer.speed = options.speed;
        return true;
    }
    if (layer.clip && !layer.clip->loop && !options.force) {
        const bool outranked = clip->priority > layer.clip->priority;
        if (!outranked && (!layer.clip->interruptible || clip->priority < layer.clip->priority)) return false;
    }
    transition(layer, clip, options.fade >= 0.0f ? options.fade : clip->fadeIn);
    layer.speed = options.speed;
    return true;
}

void AnimationMixer::stop(int index, float fade)
{
    Layer& layer = m_layers[static_cast<std::size_t>(index)];
    if (layer.clip) transition(layer, nullptr, fade >= 0.0f ? fade : layer.clip->fadeOut);
}

void AnimationMixer::setSpeed(int index, float speed) { m_layers[static_cast<std::size_t>(index)].speed = speed; }

void AnimationMixer::transition(Layer& layer, const AnimationClip* clip, float fade)
{
    std::swap(layer.previous, layer.output);
    layer.clip = clip;
    layer.time = 0.0f;
    layer.fadeDuration = fade;
    layer.fade = fade > 0.0f ? 0.0f : 1.0f;
    updateOutput(layer);
}

void AnimationMixer::collectEvents(const AnimationClip& clip, float from, float to)
{
    for (const AnimationEvent& event : clip.events)
        if (event.time >= from && event.time < to) m_events.push_back(event.name);
}

void AnimationMixer::advance(float dt)
{
    m_events.clear();
    m_finished.clear();
    for (Layer& layer : m_layers) {
        if (layer.fade < 1.0f) layer.fade = std::min(1.0f, layer.fade + dt / layer.fadeDuration);
        if (const AnimationClip* clip = layer.clip) {
            const float from = layer.time;
            layer.time += dt * layer.speed;
            if (clip->loop) {
                if (layer.time >= clip->duration) {
                    collectEvents(*clip, from, clip->duration);
                    layer.time = std::fmod(layer.time, clip->duration);
                    collectEvents(*clip, 0.0f, layer.time);
                } else {
                    collectEvents(*clip, from, layer.time);
                }
            } else {
                collectEvents(*clip, from, layer.time);
                if (layer.time >= clip->duration) {
                    layer.time = clip->duration;
                    updateOutput(layer);
                    m_finished.push_back(clip);
                    transition(layer, nullptr, clip->fadeOut);
                    continue;
                }
            }
        }
        updateOutput(layer);
    }
}

void AnimationMixer::updateOutput(Layer& layer)
{
    const float fade = layer.fade * layer.fade * (3.0f - 2.0f * layer.fade);
    Sample& out = layer.output;
    if (fade < 1.0f) {
        out.values = layer.previous.values;
        for (std::size_t i = 0; i < out.coverage.size(); ++i) out.coverage[i] = layer.previous.coverage[i] * (1.0f - fade);
    } else {
        std::ranges::fill(out.coverage, 0.0f);
    }
    if (!layer.clip) return;
    for (const AnimationTrack& track : layer.clip->tracks) {
        const auto c = static_cast<std::size_t>(track.channel);
        const float before = out.coverage[c];
        const float total = before + fade;
        if (total <= 0.0f) continue;
        out.values[c] = lerp(out.values[c], track.sample(layer.time), fade / total);
        out.coverage[c] = total;
    }
}

void AnimationMixer::evaluate(Pose& out) const
{
    out.reset(*m_layout);
    for (const Layer& layer : m_layers)
        for (std::size_t i = 0; i < out.values.size(); ++i)
            if (const float w = layer.output.coverage[i]; w > 0.0f)
                out.values[i] = lerp(out.values[i], layer.output.values[i], std::min(w, 1.0f));
}

int AnimationMixer::playingCount() const
{
    return static_cast<int>(std::ranges::count_if(m_layers, [](const Layer& l) { return l.clip != nullptr; }));
}

} // namespace deskbud
