#pragma once

#include "rendering/Mesh.h"

#include <QQuickItem>

namespace deskbud {

// Draws a triangle mesh in device pixels through the Qt Quick scene graph.
class CompanionItem : public QQuickItem {
    Q_OBJECT
public:
    explicit CompanionItem(QQuickItem* parent = nullptr);

    // Filled on the GUI thread, then copied while the render thread is synchronised.
    [[nodiscard]] Mesh& mesh() { return m_mesh; }
    [[nodiscard]] const Mesh& mesh() const { return m_mesh; }
    // Device pixels per item unit. The runtime works in device pixels throughout, so it keeps 1.
    void setPixelRatio(float ratio) { m_pixelRatio = ratio; }
    [[nodiscard]] float pixelRatio() const { return m_pixelRatio; }

protected:
    QSGNode* updatePaintNode(QSGNode* node, UpdatePaintNodeData* data) override;

private:
    Mesh m_mesh;
    float m_pixelRatio = 1.0f;
};

} // namespace deskbud
