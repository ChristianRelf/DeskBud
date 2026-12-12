#include "CompanionItem.h"

#include <QSGGeometryNode>
#include <QSGTransformNode>
#include <QSGVertexColorMaterial>

#include <cstring>

namespace deskbud {

namespace {
// Rounding the buffer up avoids reallocating it whenever a curve gains or loses a segment.
constexpr int kVertexBlock = 1536;
}

CompanionItem::CompanionItem(QQuickItem* parent) : QQuickItem(parent) { setFlag(ItemHasContents); }

QSGNode* CompanionItem::updatePaintNode(QSGNode* node, UpdatePaintNodeData*)
{
    static_assert(sizeof(Vertex) == sizeof(QSGGeometry::ColoredPoint2D));
    auto* root = static_cast<QSGTransformNode*>(node);
    if (!root) {
        root = new QSGTransformNode;
        auto* geometryNode = new QSGGeometryNode;
        auto* geometry = new QSGGeometry(QSGGeometry::defaultAttributes_ColoredPoint2D(), 0);
        geometry->setDrawingMode(QSGGeometry::DrawTriangles);
        geometry->setVertexDataPattern(QSGGeometry::DynamicPattern);
        geometryNode->setGeometry(geometry);
        geometryNode->setFlag(QSGNode::OwnsGeometry);
        geometryNode->setMaterial(new QSGVertexColorMaterial);
        geometryNode->setFlag(QSGNode::OwnsMaterial);
        geometryNode->setFlag(QSGNode::OwnedByParent);
        root->appendChildNode(geometryNode);
    }
    if (const float scale = 1.0f / m_pixelRatio; root->matrix()(0, 0) != scale) {
        QMatrix4x4 matrix;
        matrix.scale(scale, scale);
        root->setMatrix(matrix);
    }
    auto* geometryNode = static_cast<QSGGeometryNode*>(root->firstChild());
    QSGGeometry* geometry = geometryNode->geometry();
    const int count = static_cast<int>(m_mesh.vertices.size());
    const int capacity = (count + kVertexBlock - 1) / kVertexBlock * kVertexBlock;
    if (capacity > geometry->vertexCount() || capacity + kVertexBlock < geometry->vertexCount()) geometry->allocate(capacity);

    auto* target = static_cast<Vertex*>(geometry->vertexData());
    std::memcpy(target, m_mesh.vertices.data(), m_mesh.vertices.size() * sizeof(Vertex));
    // Unused vertices collapse into invisible zero-area triangles.
    std::memset(target + count, 0, static_cast<std::size_t>(geometry->vertexCount() - count) * sizeof(Vertex));
    geometryNode->markDirty(QSGNode::DirtyGeometry);
    return root;
}

} // namespace deskbud
