#include "animation/Easing.h"

#include "core/Math.h"

namespace deskbud {

namespace {

float bezierAxis(float p1, float p2, float t)
{
    const float u = 1.0f - t;
    return 3.0f * u * u * t * p1 + 3.0f * u * t * t * p2 + t * t * t;
}

float bezierSlope(float p1, float p2, float t)
{
    const float u = 1.0f - t;
    return 3.0f * u * u * p1 + 6.0f * u * t * (p2 - p1) + 3.0f * t * t * (1.0f - p2);
}

float solveBezier(const std::array<float, 4>& p, float x)
{
    // Newton iteration converges quickly; bisection covers curves with a flat slope.
    float t = x;
    for (int i = 0; i < 6; ++i) {
        const float error = bezierAxis(p[0], p[2], t) - x;
        if (std::abs(error) < 1e-5f) return bezierAxis(p[1], p[3], t);
        const float slope = bezierSlope(p[0], p[2], t);
        if (std::abs(slope) < 1e-4f) break;
        t = clamp01(t - error / slope);
    }
    float lo = 0.0f;
    float hi = 1.0f;
    for (int i = 0; i < 24; ++i) {
        t = (lo + hi) * 0.5f;
        (bezierAxis(p[0], p[2], t) < x ? lo : hi) = t;
    }
    return bezierAxis(p[1], p[3], t);
}

float bounceOut(float t)
{
    constexpr float n = 7.5625f;
    constexpr float d = 2.75f;
    if (t < 1.0f / d) return n * t * t;
    if (t < 2.0f / d) { t -= 1.5f / d; return n * t * t + 0.75f; }
    if (t < 2.5f / d) { t -= 2.25f / d; return n * t * t + 0.9375f; }
    t -= 2.625f / d;
    return n * t * t + 0.984375f;
}

} // namespace

float Easing::evaluate(float t) const
{
    if (t <= 0.0f) return 0.0f;
    if (t >= 1.0f) return 1.0f;
    switch (type) {
    case Type::Linear: return t;
    case Type::Step: return 0.0f;
    case Type::EaseIn: return t * t * t;
    case Type::EaseOut: { const float u = 1.0f - t; return 1.0f - u * u * u; }
    case Type::EaseInOut: return t * t * (3.0f - 2.0f * t);
    case Type::CubicBezier: return solveBezier(parameters, t);
    case Type::Elastic: return std::exp2(-10.0f * t) * std::sin((t * 10.0f - 0.75f) * kTau / 3.0f) + 1.0f;
    case Type::Bounce: return bounceOut(t);
    case Type::Spring: {
        // Decaying cosine, blended so the curve lands exactly on 1.
        const float decay = std::exp(-parameters[0] * 10.0f * t);
        return 1.0f - decay * std::cos(parameters[1] * kTau * t) * (1.0f - t * t * t);
    }
    }
    return t;
}

std::optional<Easing> Easing::fromName(QStringView name)
{
    if (name == u"linear") return Easing{Type::Linear, {}};
    if (name == u"step") return Easing{Type::Step, {}};
    if (name == u"in") return Easing{Type::EaseIn, {}};
    if (name == u"out") return Easing{Type::EaseOut, {}};
    if (name == u"inOut") return Easing{Type::EaseInOut, {}};
    if (name == u"elastic") return Easing{Type::Elastic, {}};
    if (name == u"bounce") return Easing{Type::Bounce, {}};
    if (name == u"spring") return spring(0.45f, 2.0f);
    if (name == u"back") return bezier(0.34f, 1.56f, 0.64f, 1.0f);
    if (name == u"anticipate") return bezier(0.36f, 0.0f, 0.66f, -0.56f);
    return std::nullopt;
}

Easing Easing::bezier(float x1, float y1, float x2, float y2)
{
    return {Type::CubicBezier, {clamp01(x1), y1, clamp01(x2), y2}};
}

Easing Easing::spring(float damping, float oscillations) { return {Type::Spring, {damping, oscillations, 0, 0}}; }

} // namespace deskbud
