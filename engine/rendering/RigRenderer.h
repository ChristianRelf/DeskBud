#pragma once

#include "rendering/Tessellator.h"

#include <span>
#include <vector>

namespace deskbud {

struct RigFrame {
    Affine root;              // Rig units to device pixels, including physics deformation.
    Vec2 look;                // -1..1 gaze direction.
    Vec2 ground;              // Device position directly below the character on the ground.
    float groundHeight = 0.0f; // Distance from feet to ground in rig units.
    float groundScale = 1.0f; // Pixels per unit for grounded nodes.
    bool shadows = true;      // Whether grounded nodes are drawn at all.
    std::span<const float> swing; // Extra rotation per node from spring bones, in radians.
};

// Turns an evaluated pose into triangles and tracks the silhouette used for pointer input.
class RigRenderer {
public:
    // Applies drivers to the pose, then appends the character to `mesh`.
    void build(const Rig& rig, Pose& pose, const RigFrame& frame, Mesh& mesh);

    struct OutlineRange { int first = 0; int count = 0; };
    // Simplified device-space polygons of the interactive nodes from the last build.
    [[nodiscard]] std::span<const Vec2> silhouettePoints() const { return m_silhouette; }
    [[nodiscard]] std::span<const OutlineRange> silhouettePolygons() const { return m_polygons; }
    [[nodiscard]] const Affine& nodeTransform(int node) const { return m_transforms[static_cast<std::size_t>(node)]; }

private:
    Tessellator m_tessellator;
    std::vector<Affine> m_transforms;
    std::vector<Colour> m_tints;
    std::vector<Vec2> m_silhouette;
    std::vector<OutlineRange> m_polygons;
};

} // namespace deskbud
