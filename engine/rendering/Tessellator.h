#pragma once

#include "entities/Rig.h"
#include "rendering/Mesh.h"

#include <span>
#include <vector>

namespace deskbud {

// Converts vector shapes to antialiased triangles. Edges get a one pixel transparent fringe, which
// gives smooth silhouettes without multisampling.
class Tessellator {
public:
    struct Paint {
        Colour tint{1, 1, 1, 1}; // Multiplied with fill and stroke colours; alpha is the opacity.
    };

    // Samples the path with its morph weights applied into `local`, in shape coordinates.
    static void flatten(const Shape& shape, std::span<const float> morphWeights, float pixelsPerUnit, std::vector<Vec2>& local);

    void draw(const Shape& shape, std::span<const float> morphWeights, const Affine& transform, const Paint& paint, Mesh& mesh);

    // Draws a line through points already in device space, e.g. to mark a selection.
    void drawLine(std::span<const Vec2> points, bool closed, float width, const Colour& colour, Mesh& mesh) const { stroke(points, closed, width, colour, mesh); }

    // Device-space outline of the last shape drawn.
    [[nodiscard]] std::span<const Vec2> outline() const { return m_device; }

private:
    void fill(const Fill& fill, const Affine& transform, const Colour& tint, Mesh& mesh);
    void stroke(std::span<const Vec2> points, bool closed, float width, const Colour& colour, Mesh& mesh) const;
    bool computeNormals();

    std::vector<Vec2> m_local;
    std::vector<Vec2> m_device;
    std::vector<Vec2> m_normals;
    std::vector<int> m_ears;
};

} // namespace deskbud
