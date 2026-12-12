#pragma once

#include "rendering/Mesh.h"

#include <QQuickItem>

namespace deskbud {

// Draws a companion's triangle mesh through the Qt Quick scene graph.
class CompanionItem : public QQuickItem {
    Q_OBJECT
public:
    explicit CompanionItem(QQuickItem* parent = nullptr);

    // Filled on the GUI thread, then copied while the render thread is synchronised.
    [[nodiscard]] Mesh& mesh() { return m_mesh; }

protected:
    QSGNode* updatePaintNode(QSGNode* node, UpdatePaintNodeData* data) override;

private:
    Mesh m_mesh;
};

} // namespace deskbud
