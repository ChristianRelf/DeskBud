#pragma once

#include "animation/Pose.h"
#include "core/Math.h"

#include <QHash>
#include <QString>

#include <optional>
#include <vector>

namespace deskbud {

// Cubic Bezier vertex. Handles are relative to the point.
struct PathPoint {
    Vec2 position;
    Vec2 handleIn;
    Vec2 handleOut;
};

// Same topology as the base path; weights are animated through the node's morph channels.
struct MorphTarget {
    QString name;
    std::vector<PathPoint> deltas;
};

struct GradientStop {
    float offset = 0.0f;
    Colour colour;
};

struct Fill {
    enum class Type { Solid, Linear, Radial };
    Type type = Type::Solid;
    std::vector<GradientStop> stops; // At least one.
    Vec2 from;                       // Linear start, or the focus of a radial fill.
    Vec2 to;                         // Linear end.

    [[nodiscard]] Colour at(float t) const;
};

struct Stroke {
    float width = 0.0f;
    Colour colour;
};

struct Shape {
    std::vector<PathPoint> points;
    std::vector<MorphTarget> morphs;
    std::vector<Fill> fills;
    Stroke stroke;
    bool closed = true;

    [[nodiscard]] bool isEmpty() const { return points.empty(); }
};

// Swings a node around its origin in response to movement, like a limb, ear or tail.
struct SpringBoneSettings {
    Vec2 direction{0.0f, 1.0f}; // Rest direction the node points in.
    float frequency = 3.0f;     // Hz
    float damping = 0.3f;       // Ratio, 1 = critically damped.
    float response = 1.0f;      // How strongly acceleration pushes the node.
    float limit = 60.0f;        // Degrees
};

struct RigNode {
    QString id;
    int parent = -1;
    Vec2 position;
    float rotation = 0.0f; // Degrees
    Vec2 scale{1.0f, 1.0f};
    float opacity = 1.0f;
    int order = 0;         // Draw order, low to high.
    Vec2 look;             // Offset applied when the character looks fully right / down.
    bool interactive = false;
    float groundFade = 0.0f; // Above 0 the node stays on the ground and fades out by this height.
    Shape shape;
    std::optional<SpringBoneSettings> spring;

    int firstChannel = 0;
    [[nodiscard]] int channel(Property p) const { return firstChannel + static_cast<int>(p); }
    [[nodiscard]] int morphChannel(int morph) const { return firstChannel + kPropertyCount + morph; }
};

// Adds `source * factor` to `target` after animation, e.g. hiding a highlight while an eye closes.
struct Driver {
    int source = 0;
    int target = 0;
    float factor = 1.0f;
};

struct Rig {
    float width = 100.0f;
    float height = 100.0f;
    float reach = 0.0f;          // Furthest resting artwork from the middle of the body.
    std::vector<RigNode> nodes;  // Parents always precede children.
    std::vector<int> drawOrder;
    std::vector<Driver> drivers;
    ChannelLayout channels;

    [[nodiscard]] int nodeIndex(const QString& id) const { return m_index.value(id, -1); }
    // Resolves "node.property" or "node.morph.name"; -1 when unknown.
    [[nodiscard]] int channelIndex(const QString& path) const;

    // Orders nodes and builds the channel layout. Returns an error message or an empty string.
    [[nodiscard]] QString finalise(const std::vector<QString>& parentIds);

private:
    QHash<QString, int> m_index;
};

} // namespace deskbud
