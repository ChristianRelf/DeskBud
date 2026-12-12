#include "CompanionItem.h"

#include <QSGGeometryNode>
#include <QSGTransformNode>
#include <QSGVertexColorMaterial>

#include <algorithm>
#include <cstring>
#include <span>

namespace deskbud {

namespace {

// Rounding the buffer up avoids reallocating it whenever a curve gains or loses a segment.
constexpr int kVertexBlock = 1536;
// Qt draws at most 65535 vertices of one geometry, so larger meshes are spread over several.
constexpr int kMaxVertices = kVertexBlock * 42;

QSGGeometryNode* createPiece()
{
    auto* geometry = new QSGGeometry(QSGGeometry::defaultAttributes_ColoredPoint2D(), 0);
    geometry->setDrawingMode(QSGGeometry::DrawTriangles);
    geometry->setVertexDataPattern(QSGGeometry::DynamicPattern);
    auto* node = new QSGGeometryNode;
    node->setGeometry(geometry);
    node->setFlag(QSGNode::OwnsGeometry);
    node->setMaterial(new QSGVertexColorMaterial);
    node->setFlag(QSGNode::OwnsMaterial);
    node->setFlag(QSGNode::OwnedByParent);
    return node;
}

void fill(QSGGeometryNode* node, std::span<const Vertex> vertices)
{
    QSGGeometry* geometry = node->geometry();
    const int count = static_cast<int>(vertices.size());
    const int capacity = (count + kVertexBlock - 1) / kVertexBlock * kVertexBlock;
    if (capacity > geometry->vertexCount() || capacity + kVertexBlock < geometry->vertexCount()) geometry->allocate(capacity);

    auto* target = static_cast<Vertex*>(geometry->vertexData());
    if (count > 0) std::memcpy(target, vertices.data(), vertices.size_bytes());
    // Unused vertices collapse into invisible zero-area triangles.
    if (geometry->vertexCount() > count) std::memset(target + count, 0, static_cast<std::size_t>(geometry->vertexCount() - count) * sizeof(Vertex));
    node->markDirty(QSGNode::DirtyGeometry);
}

} // namespace

CompanionItem::CompanionItem(QQuickItem* parent) : QQuickItem(parent) { setFlag(ItemHasContents); }

QSGNode* CompanionItem::updatePaintNode(QSGNode* node, UpdatePaintNodeData*)
{
    static_assert(sizeof(Vertex) == sizeof(QSGGeometry::ColoredPoint2D));
    auto* root = static_cast<QSGTransformNode*>(node);
    if (!root) root = new QSGTransformNode;
    if (const float scale = 1.0f / m_pixelRatio; root->matrix()(0, 0) != scale) {
        QMatrix4x4 matrix;
        matrix.scale(scale, scale);
        root->setMatrix(matrix);
    }
    const std::span<const Vertex> vertices(m_mesh.vertices);
    QSGNode* piece = root->firstChild();
    for (std::size_t first = 0; first < vertices.size() || first == 0; first += kMaxVertices) {
        if (!piece) root->appendChildNode(piece = createPiece());
        fill(static_cast<QSGGeometryNode*>(piece), vertices.subspan(first, std::min<std::size_t>(kMaxVertices, vertices.size() - first)));
        piece = piece->nextSibling();
    }
    while (piece) {
        QSGNode* next = piece->nextSibling();
        root->removeChildNode(piece);
        delete piece;
        piece = next;
    }
    return root;
}

} // namespace deskbud
